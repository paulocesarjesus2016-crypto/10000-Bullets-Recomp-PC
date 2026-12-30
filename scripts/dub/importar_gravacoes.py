# -*- coding: utf-8 -*-
"""Prepara gravacoes de dubladores (vozes reais) para os filmes de 10.000 Bullets.

As gravacoes ficam em gravacoes\\ com o nome B<bloco>_F<fala>.wav (ex.: B01_F01.wav =
bloco 1, fala 1; os numeros comecam em 1, como no roteiro). Este script converte cada
arquivo para PCM 16 bits mono 48 kHz, corta o silencio das pontas, normaliza o pico,
confere a duracao contra a janela da legenda e grava em pack\\vozes\\<bloco>\\<indice>.wav
(indice comeca em 0, o mesmo formato do pack TTS).

O launcher exporta PS2_VOICE_PACK (pack\\vozes) e PS2_TTS_PACK (pack\\tts); o runtime
usa a gravacao do dublador com prioridade sobre o TTS, fala a fala. Onde ainda nao ha
gravacao, entra o TTS; sem nenhum dos dois o filme segue com o audio original.

Modos:
  (padrao)          importa as gravacoes de --in (gravacoes\\) para --out (pack\\vozes)
  --status          mostra a cobertura (falas gravadas por bloco)
  --roteiro [html]  gera o roteiro de gravacao (padrao gravacoes\\ROTEIRO.html)
  --csv [csv]       gera o roteiro em CSV (padrao gravacoes\\ROTEIRO.csv)
  --estudio [html]  gera o estudio de gravacao no navegador (padrao gravacoes\\ESTUDIO.html):
                    grava pelo microfone e salva B01_F01.wav direto em gravacoes\\

Exemplos:
  python scripts\\dub\\importar_gravacoes.py
  python scripts\\dub\\importar_gravacoes.py --fit
  python scripts\\dub\\importar_gravacoes.py --status
  python scripts\\dub\\importar_gravacoes.py --roteiro
  python scripts\\dub\\importar_gravacoes.py --estudio
  python scripts\\dub\\importar_gravacoes.py --in gravacoes --out pack\\vozes --only 1,2 --force
"""
from __future__ import annotations

import argparse
import csv
import datetime
import html
import json
import math
import os
import re
import struct
import sys
import wave
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
TEXT_JSON = ROOT / "scripts" / "tts" / "falas_ptbr.json"
DEFAULT_IN = ROOT / "gravacoes"
DEFAULT_OUT = ROOT / "pack" / "vozes"
DEFAULT_ROTEIRO = DEFAULT_IN / "ROTEIRO.html"
DEFAULT_CSV = DEFAULT_IN / "ROTEIRO.csv"
DEFAULT_ESTUDIO = DEFAULT_IN / "ESTUDIO.html"
ESTUDIO_TEMPLATE = HERE / "estudio.html"

TARGET_RATE = 48000
PEAK = 0.85                    # mesmo pico do pack TTS (~-1,4 dBFS)
SILENCE_REL_DB = -45.0         # limiar para cortar silencio, relativo ao pico
HEAD_PAD_S = 0.015
TAIL_PAD_S = 0.060
FADE_S = 0.005
OK_RATIO = 1.005               # ate 0,5% acima do alvo ainda conta como "ok"
OVER_RATIO = 1.10              # acima de 110% do alvo = "acima"

# Nomes dos filmes e bloco de legenda de cada um (espelho de film.cpp / film_subs.cpp).
MOVIE_PATHS = [
    "OP_0.PSS", "OP_1.PSS", "LG_0.PSS", "ENDING1.PSS", "ENDING2.PSS",
    r"EV1_4\1_01.PSS", r"EV1_4\1_03.PSS", r"EV1_4\1_09.PSS", r"EV1_4\1_10.PSS", r"EV1_4\1_11.PSS",
    r"EV1_4\1_14.PSS", r"EV1_4\1_15.PSS", r"EV1_4\2_02.PSS", r"EV1_4\2_03.PSS", r"EV1_4\2_08.PSS",
    r"EV1_4\2_09.PSS", r"EV1_4\3_03.PSS", r"EV1_4\3_04.PSS", r"EV1_4\3_05.PSS", r"EV1_4\3_06.PSS",
    r"EV1_4\3_08.PSS", r"EV1_4\3_09.PSS", r"EV1_4\4_03.PSS", r"EV1_4\4_05.PSS", r"EV1_4\4_08.PSS",
    r"EV5_8\5_01.PSS", r"EV5_8\5_03.PSS", r"EV5_8\5_04.PSS", r"EV5_8\5_06.PSS", r"EV5_8\5_07.PSS",
    r"EV5_8\6_02.PSS", r"EV5_8\6_07.PSS", r"EV5_8\7_01.PSS", r"EV5_8\7_02.PSS", r"EV5_8\7_06A.PSS",
    r"EV5_8\7_06B.PSS", r"EV5_8\7_07.PSS", r"EV5_8\7_08.PSS", r"EV5_8\7_09.PSS", r"EV5_8\7_10.PSS",
    r"EV5_8\7_11_01.PSS", r"EV5_8\7_11_02.PSS", r"EV5_8\7_11_02V.PSS", r"EV5_8\8_02.PSS",
    r"EV5_8\8_03.PSS", r"EV5_8\8_08.PSS",
]
MOVIE_SUB = [
    0, 0, 0, 40, 41, 1, 2, 3, 4, 5,
    6, 7, 8, 9, 10, 11, 12, 0, 13, 0,
    14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39,
]
assert len(MOVIE_PATHS) == len(MOVIE_SUB) == 46

# B01_F01, b1_f1, bloco01_fala01, B01-F01, "Bloco 01 - Fala 01"
RE_REC = re.compile(r"^b(?:loco)?[\s._-]*0*(\d+)[\s._-]*f(?:ala)?[\s._-]*0*(\d+)$", re.IGNORECASE)


# --------------------------------------------------------------------------- audio

def read_wav(path: Path) -> tuple[np.ndarray, int, str]:
    """Le WAV PCM (8/16/24/32 bits) ou float (32/64 bits), mono ou multicanal -> mono float64 em -1..1."""
    data = path.read_bytes()
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("nao e um WAV RIFF")
    pos = 12
    fmt = None
    raw = None
    while pos + 8 <= len(data):
        cid = data[pos:pos + 4]
        sz = struct.unpack_from("<I", data, pos + 4)[0]
        body = data[pos + 8:pos + 8 + sz]
        if len(body) < sz:
            raise ValueError("WAV truncado")
        if cid == b"fmt " and fmt is None:
            fmt = body
        elif cid == b"data" and raw is None:
            raw = body
        pos += 8 + sz + (sz & 1)
        if fmt is not None and raw is not None:
            break
    if fmt is None or raw is None or len(fmt) < 16:
        raise ValueError("WAV sem chunk fmt/data")
    tag, ch, rate, _, align, bits = struct.unpack_from("<HHIIHH", fmt, 0)
    if tag == 0xFFFE and len(fmt) >= 40:
        tag = struct.unpack_from("<H", fmt, 24)[0]
    if ch < 1 or ch > 16:
        raise ValueError("WAV com %d canais (maximo 16)" % ch)
    if rate < 8000 or rate > 192000:
        raise ValueError("taxa de amostragem nao suportada: %d Hz" % rate)
    if tag == 1:  # PCM inteiro
        if bits == 8:
            a = (np.frombuffer(raw, dtype=np.uint8).astype(np.float64) - 128.0) / 128.0
        elif bits == 16:
            n = len(raw) // 2
            a = np.frombuffer(raw[:n * 2], dtype="<i2").astype(np.float64) / 32768.0
        elif bits == 24:
            n = len(raw) // 3
            b = np.frombuffer(raw[:n * 3], dtype=np.uint8).reshape(-1, 3).astype(np.int32)
            v = b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16)
            v = np.where(v >= 0x800000, v - 0x1000000, v)
            a = v.astype(np.float64) / 8388608.0
        elif bits == 32:
            n = len(raw) // 4
            a = np.frombuffer(raw[:n * 4], dtype="<i4").astype(np.float64) / 2147483648.0
        else:
            raise ValueError("PCM de %d bits nao suportado (use 8, 16, 24 ou 32)" % bits)
        kind = "PCM"
    elif tag == 3:  # IEEE float
        if bits == 32:
            n = len(raw) // 4
            a = np.frombuffer(raw[:n * 4], dtype="<f4").astype(np.float64)
        elif bits == 64:
            n = len(raw) // 8
            a = np.frombuffer(raw[:n * 8], dtype="<f8").astype(np.float64)
        else:
            raise ValueError("float de %d bits nao suportado (use 32 ou 64)" % bits)
        a = np.nan_to_num(a, nan=0.0, posinf=0.0, neginf=0.0)
        kind = "float"
    else:
        raise ValueError("formato WAV nao suportado (tag=%d; use PCM ou float, sem compressao)" % tag)
    frames = len(a) // ch
    if frames == 0:
        raise ValueError("WAV sem amostras")
    a = a[:frames * ch].reshape(frames, ch)
    mono = a.mean(axis=1) if ch > 1 else a[:, 0]
    desc = "%s %d bits, %d canal(is), %d Hz" % (kind, bits, ch, rate)
    return mono, rate, desc


def resample_fft(a: np.ndarray, sr: int, target: int = TARGET_RATE) -> np.ndarray:
    """Reamostra por FFT (preserva o conteudo abaixo do novo Nyquist; bom para voz)."""
    if sr == target or len(a) == 0:
        return a
    n_in = len(a)
    n_out = max(1, int(round(n_in * target / float(sr))))
    if n_out == n_in:
        return a.copy()
    spec = np.fft.rfft(a)
    y = np.zeros(n_out // 2 + 1, dtype=np.complex128)
    m = min(len(spec), len(y))
    y[:m] = spec[:m]
    return np.fft.irfft(y, n_out) * (n_out / float(n_in))


def trim_silence(a: np.ndarray, sr: int) -> np.ndarray:
    if len(a) == 0:
        return a
    peak = float(np.max(np.abs(a)))
    if peak <= 1e-9:
        return a[:0]
    thr = peak * (10.0 ** (SILENCE_REL_DB / 20.0))
    idx = np.flatnonzero(np.abs(a) > thr)
    if len(idx) == 0:
        return a[:0]
    start = max(0, int(idx[0]) - int(HEAD_PAD_S * sr))
    end = min(len(a), int(idx[-1]) + 1 + int(TAIL_PAD_S * sr))
    return a[start:end].copy()


def fade_edges(a: np.ndarray, sr: int) -> np.ndarray:
    n = min(len(a) // 2, int(FADE_S * sr))
    if n > 1:
        r = 0.5 - 0.5 * np.cos(np.pi * np.arange(n, dtype=np.float64) / n)
        a[:n] *= r
        a[-n:] *= r[::-1]
    return a


def normalize_peak(a: np.ndarray, peak: float = PEAK) -> np.ndarray:
    p = float(np.max(np.abs(a))) if len(a) else 0.0
    if p > 0:
        a = a * (peak / p)
    return a


def _fft_correlate_valid(x: np.ndarray, h: np.ndarray) -> np.ndarray:
    """Correlacao cruzada valida: c[k] = sum_n x[k+n]*h[n], k = 0..len(x)-len(h)."""
    nout = len(x) - len(h) + 1
    if nout <= 0:
        return np.zeros(0, dtype=np.float64)
    nfft = 1 << (len(x) + len(h) - 2).bit_length()
    c = np.fft.irfft(np.fft.rfft(x, nfft) * np.conj(np.fft.rfft(h, nfft)), nfft)
    return c[:nout]


def wsola_compress(a: np.ndarray, sr: int, speed: float) -> np.ndarray:
    """Acelera a fala sem mudar o tom (WSOLA, 50% de sobreposicao, busca de fase 10 ms)."""
    if speed <= 1.001 or len(a) < int(0.08 * sr):
        return a
    n_frame = (int(0.032 * sr) // 2) * 2
    hop_s = n_frame // 2
    hop_a = max(1, int(round(hop_s * speed)))
    search = max(16, int(0.010 * sr))
    overlap = n_frame - hop_s
    win = 0.5 - 0.5 * np.cos(2.0 * np.pi * np.arange(n_frame, dtype=np.float64) / n_frame)
    out_len = max(1, int(round(len(a) / speed)))
    out = np.zeros(out_len + 2 * n_frame, dtype=np.float64)
    pos_a = 0
    pos_s = 0
    prev_a = 0
    first = True
    while pos_s < out_len:
        if first:
            a_pos = 0
            first = False
        else:
            base = pos_a
            ref = a[prev_a + hop_s:prev_a + hop_s + overlap]
            lo = max(0, base - search)
            hi = min(len(a), base + search + overlap)
            region = a[lo:hi]
            cc = _fft_correlate_valid(region, ref)
            j_lo = max(0, (base - search) - lo)
            j_hi = min(len(cc), (base + search) - lo + 1)
            if j_hi > j_lo:
                a_pos = lo + j_lo + int(np.argmax(cc[j_lo:j_hi]))
            else:
                a_pos = base
        if a_pos + n_frame > len(a):
            a_pos = max(0, len(a) - n_frame)
        if a_pos < 0:
            a_pos = 0
        frame = a[a_pos:a_pos + n_frame]
        end = min(len(out), pos_s + n_frame)
        out[pos_s:end] += frame[:end - pos_s] * win[:end - pos_s]
        prev_a = a_pos
        pos_a += hop_a
        pos_s += hop_s
    return out[:out_len]


def process_recording(path: Path, target_s: float, fit: bool, max_fit: float):
    """Devolve (pcm int16 mono 48 kHz, meta dict). Levanta ValueError em arquivo invalido."""
    a, sr, desc = read_wav(path)
    # corta o silencio das pontas antes de remover o DC (assim o silencio digital zeros continua zero)
    a = trim_silence(a, sr)
    if len(a) == 0:
        raise ValueError("arquivo em silencio")
    a = a - float(np.mean(a))
    a = resample_fft(a, sr, TARGET_RATE)
    a = trim_silence(a, TARGET_RATE)
    if len(a) == 0:
        raise ValueError("arquivo em silencio")
    raw_dur = len(a) / float(TARGET_RATE)
    applied = 1.0
    if fit and raw_dur > target_s * OK_RATIO and target_s > 0.0:
        need = raw_dur / (target_s * 0.98)
        applied = min(need, max(1.0, max_fit))
        if applied > 1.005:
            a = wsola_compress(a, TARGET_RATE, applied)
            a = trim_silence(a, TARGET_RATE)
    a = fade_edges(a, TARGET_RATE)
    a = normalize_peak(a, PEAK)
    pcm = np.clip(np.rint(a * 32767.0), -32768, 32767).astype("<i2")
    dur = len(pcm) / float(TARGET_RATE)
    ratio = dur / target_s if target_s > 0 else 0.0
    status = "ok" if ratio <= OK_RATIO else ("atencao" if ratio <= OVER_RATIO else "acima")
    meta = {
        "dur": round(dur, 3),
        "target": round(target_s, 3),
        "ratio": round(ratio, 3),
        "status": status,
        "fit": round(applied, 3),
        "raw_dur": round(raw_dur, 3),
        "src_fmt": desc,
        "peak": PEAK,
    }
    return pcm, meta


def write_pcm16(path: Path, pcm: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(TARGET_RATE)
        w.writeframes(pcm.tobytes())


def wav_duration(path: Path) -> float:
    with wave.open(str(path), "rb") as w:
        return w.getnframes() / float(w.getframerate())


# --------------------------------------------------------------------------- textos

def load_texts(path: Path) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    subs = data.get("subs")
    if not isinstance(subs, dict) or not subs:
        raise SystemExit("falas_ptbr.json sem 'subs': %s" % path)
    return subs


def target_seconds(item: dict) -> float:
    return (float(item["end"]) - float(item["start"])) / 30.0


def movie_labels_for_block(sub: int) -> list[str]:
    return [MOVIE_PATHS[i].replace("\\", "/") for i, b in enumerate(MOVIE_SUB) if b == sub]


def recording_name(sub: int, i0: int) -> str:
    return "B%02d_F%02d.wav" % (sub, i0 + 1)


def parse_only(only: str, subs: dict) -> set[int]:
    if not only.strip():
        return set()
    res = set()
    for tok in only.split(","):
        tok = tok.strip()
        if not tok:
            continue
        try:
            v = int(tok)
        except ValueError:
            raise SystemExit("--only invalido: %r" % tok)
        if str(v) not in subs:
            raise SystemExit("--only: bloco inexistente: %d (use 1..41)" % v)
        res.add(v)
    return res


# --------------------------------------------------------------------------- importacao

def scan_inputs(in_dir: Path, subs: dict, only: set[int]):
    """Varre in_dir por B<bloco>_F<fala>.wav. Devolve dict {(sub, i0): [paths]}."""
    if not in_dir.is_dir():
        raise SystemExit(
            "pasta de gravacoes nao encontrada: %s\n"
            "  crie a pasta e coloque os WAVs com nome B01_F01.wav (ou rode --roteiro para ver o roteiro)." % in_dir
        )
    found: dict[tuple[int, int], list[Path]] = {}
    bad: list[str] = []
    ignored = 0
    for p in sorted(in_dir.rglob("*")):
        if not p.is_file() or p.suffix.lower() != ".wav":
            continue
        m = RE_REC.match(p.stem)
        if not m:
            if ignored < 10:
                print("[aviso] ignorado (nome esperado B01_F01.wav): %s" % p.relative_to(in_dir))
            ignored += 1
            continue
        sub = int(m.group(1))
        line1 = int(m.group(2))
        if only and sub not in only:
            continue
        if str(sub) not in subs:
            bad.append("  %s: bloco %d inexistente (blocos: 1..%d)" % (p.relative_to(in_dir), sub, len(subs)))
            continue
        if line1 < 1 or line1 > len(subs[str(sub)]):
            bad.append("  %s: bloco %d nao tem fala %d (tem %d fala(s))" % (
                p.relative_to(in_dir), sub, line1, len(subs[str(sub)])))
            continue
        found.setdefault((sub, line1 - 1), []).append(p)
    if ignored > 10:
        print("[aviso] ... e mais %d arquivo(s) WAV com nome fora do padrao" % (ignored - 10))
    if bad:
        raise SystemExit("arquivo(s) com bloco/fala invalidos (nada foi importado):\n" + "\n".join(bad))
    dups = {k: v for k, v in found.items() if len(v) > 1}
    if dups:
        lines = []
        for (sub, i0), paths in sorted(dups.items()):
            lines.append("  bloco %d fala %d: %s" % (sub, i0 + 1, ", ".join(str(x.relative_to(in_dir)) for x in paths)))
        raise SystemExit("mais de um arquivo para a mesma fala (renomeie ou remova o duplicado):\n" + "\n".join(lines))
    return {k: v[0] for k, v in found.items()}


def update_manifest(out_dir: Path, subs: dict, new_meta: dict[tuple[int, int], dict]) -> dict:
    mf = out_dir / "vozes.json"
    old_map: dict[tuple[int, int], dict] = {}
    if mf.exists():
        try:
            old = json.loads(mf.read_text(encoding="utf-8"))
            for sub, arr in old.get("subs", {}).items():
                for e in arr:
                    old_map[(int(sub), int(e.get("i", -1)))] = e
        except Exception:
            old_map = {}
    out_subs: dict[str, list] = {}
    total_sec = 0.0
    files = 0
    over_target = 0
    over_10 = 0
    for sub in sorted(subs.keys(), key=int):
        items = subs[sub]
        arr = []
        for i0, item in enumerate(items):
            p = out_dir / sub / ("%d.wav" % i0)
            if not p.is_file():
                continue
            target = target_seconds(item)
            if (int(sub), i0) in new_meta:
                e = dict(new_meta[(int(sub), i0)])
            else:
                try:
                    dur = wav_duration(p)
                except Exception:
                    continue
                ratio = dur / target if target > 0 else 0.0
                e = dict(old_map.get((int(sub), i0), {}))
                e["dur"] = round(dur, 3)
                e["target"] = round(target, 3)
                e["ratio"] = round(ratio, 3)
                e["status"] = "ok" if ratio <= OK_RATIO else ("atencao" if ratio <= OVER_RATIO else "acima")
                e["src"] = e.get("src", "(?)")
            e["i"] = i0
            arr.append(e)
            files += 1
            total_sec += float(e.get("dur", 0.0))
            if e.get("status") != "ok":
                over_target += 1
            if float(e.get("ratio", 0.0)) > OVER_RATIO:
                over_10 += 1
        if arr:
            out_subs[sub] = arr
    manifest = {
        "version": 1,
        "updated": datetime.datetime.now().isoformat(timespec="seconds"),
        "files": files,
        "seconds": round(total_sec, 1),
        "over_target": over_target,
        "over_10pct": over_10,
        "subs": out_subs,
    }
    mf.parent.mkdir(parents=True, exist_ok=True)
    mf.write_text(json.dumps(manifest, ensure_ascii=False, indent=1), encoding="utf-8")
    return manifest


def do_import(args, subs: dict) -> int:
    in_dir = Path(args.in_dir).resolve() if args.in_dir else DEFAULT_IN
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    if in_dir == out_dir:
        raise SystemExit("--in e --out nao podem ser a mesma pasta")
    only = parse_only(args.only, subs)
    found = scan_inputs(in_dir, subs, only)
    if not found:
        print("[vozes] nenhuma gravacao encontrada em %s" % in_dir)
        print("[vozes] nomes esperados: B01_F01.wav (bloco 1, fala 1) ... B41_F11.wav")
        print("[vozes] rode com --roteiro para gerar a lista completa de arquivos e textos.")
        return 0
    out_dir.mkdir(parents=True, exist_ok=True)
    print("[vozes] %d gravacao(oes) em %s -> %s" % (len(found), in_dir, out_dir))
    imported = skipped = errors = 0
    over_target = over_10 = fit_count = 0
    total_sec = 0.0
    new_meta: dict[tuple[int, int], dict] = {}
    for (sub, i0), src in sorted(found.items()):
        item = subs[str(sub)][i0]
        target = target_seconds(item)
        dst = out_dir / str(sub) / ("%d.wav" % i0)
        src_rel = str(src.relative_to(in_dir))
        if dst.exists() and not args.force:
            print("[vozes] %-14s -> %d/%d.wav ja existe (use --force para substituir)" % (src_rel, sub, i0))
            skipped += 1
            continue
        try:
            pcm, meta = process_recording(src, target, args.fit, args.max_fit)
        except Exception as e:
            print("[erro] %s: %s" % (src_rel, e))
            errors += 1
            continue
        write_pcm16(dst, pcm)
        dur = meta["dur"]
        total_sec += dur
        ratio_pct = (meta["ratio"] - 1.0) * 100.0
        flag = "ok"
        if meta["status"] == "atencao":
            flag = "ATENCAO +%.0f%%" % ratio_pct
        elif meta["status"] == "acima":
            flag = "ACIMA +%.0f%%" % ratio_pct
        if meta["status"] != "ok":
            over_target += 1
        if meta["ratio"] > OVER_RATIO:
            over_10 += 1
        if meta["fit"] > 1.005:
            fit_count += 1
        extra = ""
        if meta["fit"] > 1.005:
            extra = ", acelerada %.2fx (WSOLA)" % meta["fit"]
        print("[vozes] %-14s -> %d/%d.wav  %5.2fs / alvo %5.2fs  [%s%s]  <%s>" % (
            src_rel, sub, i0, dur, target, flag, extra, meta["src_fmt"]))
        if meta["status"] == "acima" and target > 0 and meta["ratio"] > OVER_RATIO:
            needed = meta["raw_dur"] / (target * 0.98)
            hint = "regrave mais curto"
            if args.fit:
                hint = "mesmo com --max-fit %.2f precisaria de %.2fx" % (args.max_fit, needed)
            print("          dica: alvo de %.2fs; %s (limite confortavel: 110%% = %.2fs)" % (
                target, hint, target * OVER_RATIO))
        meta["src"] = src_rel
        new_meta[(sub, i0)] = meta
        imported += 1

    manifest = update_manifest(out_dir, subs, new_meta)
    print("[vozes] pronto: %d importada(s), %d ja existia(m), %d erro(s); %.1f s no total" % (
        imported, skipped, errors, total_sec))
    if imported:
        print("[vozes] acima do alvo: %d (mais de 10%%: %d)%s" % (
            over_target, over_10, ("; aceleradas: %d" % fit_count) if fit_count else ""))
    print("[vozes] pack agora com %d fala(s) gravada(s) em %d bloco(s)" % (manifest["files"], len(manifest["subs"])))
    if manifest["files"] < sum(len(v) for v in subs.values()):
        print("[vozes] o restante continua com o TTS de pack\\tts (ou audio original se nao houver TTS).")
    return 1 if errors else 0


# --------------------------------------------------------------------------- status

def collect_recorded(out_dir: Path, subs: dict) -> dict[int, list[tuple[int, float]]]:
    res: dict[int, list[tuple[int, float]]] = {}
    for sub in sorted(subs.keys(), key=int):
        for i0 in range(len(subs[sub])):
            p = out_dir / sub / ("%d.wav" % i0)
            if p.is_file():
                try:
                    dur = wav_duration(p)
                except Exception:
                    continue
                res.setdefault(int(sub), []).append((i0, dur))
    return res


def do_status(args, subs: dict) -> int:
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    rec = collect_recorded(out_dir, subs)
    total = sum(len(v) for v in subs.values())
    n_rec = sum(len(v) for v in rec.values())
    complete = 0
    over = []
    print("[vozes] pacote: %s" % out_dir)
    if not out_dir.is_dir():
        print("[vozes] pasta ainda nao existe (nenhuma fala gravada)")
    for sub in sorted(subs.keys(), key=int):
        items = subs[sub]
        got = rec.get(int(sub), [])
        got_map = dict(got)
        marks = []
        for i0, item in enumerate(items):
            if i0 in got_map:
                target = target_seconds(item)
                dur = got_map[i0]
                if target > 0 and dur / target > OVER_RATIO:
                    over.append((int(sub), i0 + 1, dur, target))
        if items and len(got) == len(items):
            complete += 1
        if not items:
            tail = "sem falas (bloco sem legenda)"
        else:
            missing = [str(i0 + 1) for i0 in range(len(items)) if i0 not in got_map]
            tail = "completo" if not missing else "faltam: " + ", ".join(missing)
        print("  bloco %02d: %d/%d  (%s)" % (int(sub), len(got), len(items), tail))
    print("[vozes] gravadas: %d de %d falas (%d bloco(s) com gravacao, %d completo(s))" % (
        n_rec, total, len(rec), complete))
    if over:
        print("[vozes] acima de 110% do alvo (a fala pode invadir a proxima):")
        for sub, line1, dur, target in over:
            print("  bloco %02d fala %02d: %.2fs > %.2fs" % (sub, line1, dur, target))
    return 0


# --------------------------------------------------------------------------- roteiro

def build_rows(subs: dict, out_dir: Path):
    rec = collect_recorded(out_dir, subs)
    rows = []
    for sub in sorted(subs.keys(), key=int):
        got = {i0: dur for i0, dur in rec.get(int(sub), [])}
        for i0, item in enumerate(subs[sub]):
            target = target_seconds(item)
            rows.append({
                "sub": int(sub),
                "i0": i0,
                "line1": i0 + 1,
                "file": recording_name(int(sub), i0),
                "start": float(item["start"]) / 30.0,
                "end": float(item["end"]) / 30.0,
                "target": target,
                "text": item["text"],
                "movies": movie_labels_for_block(int(sub)),
                "recorded": i0 in got,
                "dur": got.get(i0),
                "slot": "%d/%d.wav" % (int(sub), i0),
            })
    return rows


def do_roteiro(args, subs: dict, path: Path) -> int:
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    rows = build_rows(subs, out_dir)
    n_rec = sum(1 for r in rows if r["recorded"])
    blocks = []
    for sub in sorted(subs.keys(), key=int):
        brows = [r for r in rows if r["sub"] == int(sub)]
        blocks.append((int(sub), brows))

    css = """
:root{color-scheme:light}
*{box-sizing:border-box}
body{font-family:'Segoe UI',Arial,sans-serif;margin:0;background:#f4f6f8;color:#1d2733;line-height:1.4}
main{max-width:1120px;margin:0 auto;padding:28px 24px 60px}
h1{font-size:26px;margin:0 0 6px}
h2{font-size:19px;margin:30px 0 8px;padding:6px 10px;background:#1d2733;color:#fff;border-radius:6px}
h2 small{font-weight:400;opacity:.85;font-size:13px}
p.sub{color:#52606d;margin:0 0 18px}
.box{background:#fff;border:1px solid #d7dee6;border-radius:8px;padding:14px 18px;margin:0 0 16px}
.box ol{margin:6px 0 0 20px;padding:0}.box li{margin:3px 0}
code{background:#eef1f4;border:1px solid #d7dee6;border-radius:4px;padding:1px 5px;font-size:13px}
.summary{font-size:15px;margin:10px 0 0}
table{width:100%;border-collapse:collapse;background:#fff;border:1px solid #cfd7e0;border-radius:8px;overflow:hidden;font-size:14px}
th,td{padding:7px 9px;border-bottom:1px solid #e3e8ee;vertical-align:top;text-align:left}
th{background:#e9eef4;font-size:12px;text-transform:uppercase;letter-spacing:.03em;color:#40505f}
tr:last-child td{border-bottom:0}
td.arq{white-space:nowrap;font-family:Consolas,monospace;font-size:13px}
td.num{white-space:nowrap;font-variant-numeric:tabular-nums;text-align:right}
td.texto{min-width:280px}
td.st{white-space:nowrap;text-align:center}
.ok{color:#0b6b33;font-weight:600}
.no{color:#8a97a6}
tr.rec{background:#f0faf3}
.toolbar{margin:12px 0 0}
.copy{background:#eef1f4;border:1px solid #d7dee6;border-radius:6px;padding:10px 12px;font-family:Consolas,monospace;font-size:13px;white-space:pre-wrap}
@media print{body{background:#fff}main{max-width:none;padding:0}.box{page-break-inside:avoid}h2{page-break-after:avoid}tr{page-break-inside:avoid}table{border:1px solid #999}th{background:#eee}}
"""
    parts = []
    parts.append("<!DOCTYPE html>\n<html lang=\"pt-BR\"><head><meta charset=\"utf-8\">")
    parts.append("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">")
    parts.append("<title>10.000 Bullets - Roteiro de gravação (dublagem pt-BR)</title>")
    parts.append("<style>%s</style></head><body><main>" % css)
    parts.append("<h1>10.000 Bullets &mdash; Roteiro de gravação da dublagem pt-BR</h1>")
    parts.append("<p class=\"sub\">41 blocos, %d falas dos filmes (&copy; Taito 2005; tradução pt-BR própria do projeto). "
                 "Este arquivo é gerado por <code>scripts\\dub\\importar_gravacoes.py --roteiro</code>.</p>" % len(rows))
    parts.append("<div class=\"box\"><b>Como gravar e entregar</b><ol>")
    parts.append("<li>Grave <b>uma fala por arquivo WAV</b>, sem música nem efeitos, com o nome da coluna <b>Arquivo</b> "
                 "(ex.: <code>B01_F01.wav</code> = bloco 1, fala 1). WAV PCM 16/24/32 bits ou float 32/64 bits, mono ou estéreo, 44,1 ou 48 kHz.</li>")
    parts.append("<li>Comece cada fala no tempo <b>Início</b> da tabela e tente terminar até <b>Fim</b> (a coluna <b>Alvo</b> é a duração máxima; "
                 "até 10% a mais é tolerado, acima disso pode invadir a próxima fala). Fale com naturalidade; o script corta o silêncio das pontas.</li>")
    parts.append("<li>Salve os WAVs em <code>gravacoes\\</code> (pode ter subpastas; o nome do arquivo é que importa). "
                 "No Windows, rode uma vez na pasta do jogo:</li></ol>")
    parts.append("<div class=\"copy\">powershell -NoProfile -ExecutionPolicy Bypass -File scripts\\dub\\importar-gravacoes.ps1 -Fit</div>")
    parts.append("<p style=\"margin:8px 0 0\">O importador converte para 48 kHz mono, normaliza, confere a duração e grava em "
                 "<code>pack\\vozes\\&lt;bloco&gt;\\&lt;índice&gt;.wav</code>. O launcher exporta <code>PS2_VOICE_PACK</code> e o runtime usa "
                 "essas gravações no lugar do TTS, fala a fala; o que ainda não estiver gravado continua com o TTS de <code>pack\\tts</code> "
                 "(ou o áudio original, se o TTS não existir).</p></div>")
    parts.append("<p class=\"summary\"><b>Progresso:</b> %d de %d falas gravadas em <code>pack\\vozes</code>.</p>" % (n_rec, len(rows)))
    for sub, brows in blocks:
        n_ok = sum(1 for r in brows if r["recorded"])
        movies = ", ".join(brows[0]["movies"]) if brows and brows[0]["movies"] else "(sem filme mapeado)"
        parts.append("<h2>Bloco %02d &nbsp;<small>%s &nbsp;&middot;&nbsp; %d fala(s) &nbsp;&middot;&nbsp; %d gravada(s)</small></h2>" % (
            sub, html.escape(movies), len(brows), n_ok))
        if not brows:
            parts.append("<p class=\"sub\">Este bloco não tem falas (sem legenda no filme).</p>")
            continue
        parts.append("<table><thead><tr><th>Arquivo</th><th>Início (s)</th><th>Fim (s)</th><th>Alvo (s)</th>"
                     "<th>Texto (pt-BR)</th><th>Status</th></tr></thead><tbody>")
        for r in brows:
            cls = " class=\"rec\"" if r["recorded"] else ""
            st = "<span class=\"ok\">gravado</span>" if r["recorded"] else "<span class=\"no\">&mdash;</span>"
            parts.append(
                "<tr%s><td class=\"arq\">%s</td><td class=\"num\">%.2f</td><td class=\"num\">%.2f</td>"
                "<td class=\"num\">%.2f</td><td class=\"texto\">%s</td><td class=\"st\">%s</td></tr>" % (
                    cls, r["file"], r["start"], r["end"], r["target"], html.escape(r["text"]), st))
        parts.append("</tbody></table>")
    parts.append("</main></body></html>\n")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join(parts), encoding="utf-8", newline="\n")
    print("[vozes] roteiro gravado em %s (%d falas, %d gravadas; %d blocos)" % (path, len(rows), n_rec, len(blocks)))
    return 0


def do_csv(args, subs: dict, path: Path) -> int:
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    rows = build_rows(subs, out_dir)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f, delimiter=";")
        w.writerow(["arquivo", "bloco", "fala", "filme(s)", "inicio_s", "fim_s", "duracao_alvo_s", "texto", "status"])
        for r in rows:
            w.writerow([
                r["file"], r["sub"], r["line1"], ", ".join(r["movies"]),
                ("%.2f" % r["start"]).replace(".", ","),
                ("%.2f" % r["end"]).replace(".", ","),
                ("%.2f" % r["target"]).replace(".", ","),
                r["text"],
                "gravado" if r["recorded"] else "",
            ])
    n_rec = sum(1 for r in rows if r["recorded"])
    print("[vozes] CSV gravado em %s (%d falas, %d gravadas)" % (path, len(rows), n_rec))
    return 0


def do_estudio(args, subs: dict, path: Path) -> int:
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    rows = build_rows(subs, out_dir)
    data_rows = [{
        "sub": r["sub"], "i0": r["i0"], "line1": r["line1"], "file": r["file"],
        "start": round(r["start"], 4), "end": round(r["end"], 4), "target": round(r["target"], 4),
        "text": r["text"], "movies": r["movies"],
    } for r in rows]
    blocks = sorted(int(k) for k in subs.keys())
    data = json.dumps({"rows": data_rows, "blocks": blocks}, ensure_ascii=False, separators=(",", ":"))
    data = data.replace("<", "\\u003c").replace(">", "\\u003e").replace("&", "\\u0026")
    if not ESTUDIO_TEMPLATE.is_file():
        raise SystemExit("template do estudio nao encontrado: %s" % ESTUDIO_TEMPLATE)
    template = ESTUDIO_TEMPLATE.read_text(encoding="utf-8")
    if "__DATA_JSON__" not in template or "__TTS_PREFIX__" not in template:
        raise SystemExit("template do estudio invalido: %s" % ESTUDIO_TEMPLATE)
    try:
        rel = os.path.relpath((ROOT / "pack" / "tts").resolve(), path.resolve().parent).replace("\\", "/")
    except ValueError:
        rel = "../pack/tts"
    out_html = (template.replace("__DATA_JSON__", data)
                .replace("__TTS_PREFIX__", html.escape(rel, quote=True)))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(out_html, encoding="utf-8", newline="\n")
    n_rec = sum(1 for r in rows if r["recorded"])
    print("[vozes] estudio gravado em %s (%d falas, %d blocos; %d ja em pack\\vozes)" % (
        path, len(rows), len(blocks), n_rec))
    return 0


# --------------------------------------------------------------------------- main

def main() -> int:
    ap = argparse.ArgumentParser(
        description="Prepara gravacoes de dubladores (vozes reais) para os filmes de 10.000 Bullets.",
        epilog="Sem nenhuma opcao, importa gravacoes\\B01_F01.wav ... para pack\\vozes.",
    )
    ap.add_argument("--in", dest="in_dir", default=None, help="pasta das gravacoes cruas (padrao: gravacoes\\)")
    ap.add_argument("--out", default=None, help="pasta do pack de vozes (padrao: pack\\vozes)")
    ap.add_argument("--only", default="", help="blocos separados por virgula (ex.: 1,2); vazio = todos")
    ap.add_argument("--force", action="store_true", help="substitui gravacoes ja importadas")
    ap.add_argument("--fit", action="store_true", help="acelera sem mudar o tom (WSOLA) falas acima do alvo")
    ap.add_argument("--max-fit", type=float, default=1.30, help="aceleracao maxima com --fit (padrao: 1.30)")
    ap.add_argument("--status", action="store_true", help="mostra a cobertura do pack de vozes")
    ap.add_argument("--roteiro", nargs="?", const=str(DEFAULT_ROTEIRO), default=None, metavar="HTML",
                    help="gera o roteiro de gravacao em HTML (padrao: gravacoes\\ROTEIRO.html)")
    ap.add_argument("--csv", nargs="?", const=str(DEFAULT_CSV), default=None, metavar="CSV",
                    help="gera o roteiro em CSV (padrao: gravacoes\\ROTEIRO.csv)")
    ap.add_argument("--estudio", nargs="?", const=str(DEFAULT_ESTUDIO), default=None, metavar="HTML",
                    help="gera o estudio de gravacao em HTML (padrao: gravacoes\\ESTUDIO.html)")
    args = ap.parse_args()
    if args.max_fit < 1.0 or args.max_fit > 2.0:
        raise SystemExit("--max-fit deve ficar entre 1.0 e 2.0")
    subs = load_texts(TEXT_JSON)
    if args.roteiro is not None or args.csv is not None or args.estudio is not None or args.status:
        if args.roteiro is not None:
            do_roteiro(args, subs, Path(args.roteiro))
        if args.csv is not None:
            do_csv(args, subs, Path(args.csv))
        if args.estudio is not None:
            do_estudio(args, subs, Path(args.estudio))
        if args.status:
            do_status(args, subs)
        return 0
    return do_import(args, subs)


if __name__ == "__main__":
    sys.exit(main())
