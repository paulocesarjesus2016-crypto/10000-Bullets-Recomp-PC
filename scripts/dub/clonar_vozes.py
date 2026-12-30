# -*- coding: utf-8 -*-
"""Clona as vozes originais dos filmes de 10.000 Bullets e dubla tudo em pt-BR (XTTS-v2, local).

Fluxo:
  1. le a ISO do usuario (ISO9660) e extrai o audio SSbd dos filmes .PSS de cada bloco
     (ou usa WAVs ja extraidos em --film-audio);
  2. recorta a fala original em ingles (canal central) como referencia de cada fala; falas
     curtas (< --min-ref) ganham refs extras do mesmo locutor do bloco (ECAPA, cosine >= 0.50);
  3. sintetiza o texto pt-BR de falas_ptbr.json (ou o texto adaptado de falas_dub.json) com o
     XTTS-v2 clonando a voz de referencia: tenta velocidade natural (1.0) primeiro e so acelera
     (--speed-max) quando a fala passa do alvo;
  4. ajusta a duracao (WSOLA do importador, --max-fit) e grava
     pack\\vozes\\<bloco>\\<indice>.wav (PCM 16 bits mono 48 kHz, pico 0,85) + vozes.json.

O modelo, as referencias, os WAVs gerados e o pack ficam FORA do Git e do zip (pack\\vozes,
_work\\clonar). Uso pessoal/local: nao redistribua as vozes clonadas.

Exemplos (via atalho PowerShell em scripts\\dub\\clonar-vozes.ps1):
  python scripts\\dub\\clonar_vozes.py --iso "<ISO>" --only 1,2 --out _work\\clonar\\teste
  python scripts\\dub\\clonar_vozes.py --iso "<ISO>" --out pack\\vozes
  python scripts\\dub\\clonar_vozes.py --film-audio _work\\tts\\film_audio --prep-only
  python scripts\\dub\\clonar_vozes.py --status
"""
from __future__ import annotations

import argparse
import datetime
import json
import os
import re
import struct
import sys
import time
import wave
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / "scripts" / "tts" / "falas_ptbr.json").is_file())
DUB_DIR = ROOT / "scripts" / "dub"
if str(DUB_DIR) not in sys.path:
    sys.path.insert(0, str(DUB_DIR))
import importar_gravacoes as imp  # noqa: E402

DEFAULT_OUT = ROOT / "pack" / "vozes"
DEFAULT_WORK = ROOT / "_work" / "clonar"
SUBS_JSON = ROOT / "scripts" / "tts" / "falas_ptbr.json"
TEXT_OVERRIDES = DUB_DIR / "falas_dub.json"
XTTS_REPO = "coqui/XTTS-v2"
ENGINE = "xtts-v2"
XTTS_RATE = 24000
XTTS_FILES = ["config.json", "vocab.json", "dvae.pth", "mel_stats.pth", "speakers_xtts.pth", "model.pth",
              "hash.md5", "LICENSE.txt", "README.md"]
VERSION = "0.8.10"


# --------------------------------------------------------------------------- ISO9660 + PSS

class Iso:
    """Leitor minimo de ISO9660 (PVD no setor 16, diretorios com registros padrao)."""

    def __init__(self, path):
        self.path = str(path)
        self.f = open(self.path, "rb")
        self.f.seek(16 * 2048)
        pvd = self.f.read(2048)
        if pvd[1:6] != b"CD001":
            self.close()
            raise ValueError("ISO9660 nao encontrado (esperado CD001 no setor 16): %s" % path)
        r = self._rec(pvd, 156)
        if not r:
            self.close()
            raise ValueError("ISO sem registro de diretorio raiz")
        self.root = (r[0], r[1])

    @staticmethod
    def _rec(buf, off):
        ln = buf[off]
        if ln < 34:
            return None
        ext = struct.unpack_from("<I", buf, off + 2)[0]
        size = struct.unpack_from("<I", buf, off + 10)[0]
        flags = buf[off + 25]
        nl = buf[off + 32]
        name = buf[off + 33:off + 33 + nl]
        return ext, size, flags, name

    def _list(self, ext, size):
        self.f.seek(ext * 2048)
        data = self.f.read(size)
        out = []
        pos = 0
        while pos < len(data):
            ln = data[pos]
            if ln == 0:
                pos = (pos // 2048 + 1) * 2048
                continue
            r = self._rec(data, pos)
            if r and r[3] not in (b"\x00", b"\x01"):
                out.append((r[3].decode("latin1").split(";")[0].upper(), r[0], r[1], r[2]))
            pos += ln
        return out

    def find(self, path: str):
        ext, size = self.root
        for comp in path.replace("\\", "/").strip("/").split("/"):
            ents = {n: (e, s, fl) for n, e, s, fl in self._list(ext, size)}
            if comp.upper() not in ents:
                return None
            ext, size, fl = ents[comp.upper()]
        return ext, size

    def read(self, ext, size):
        self.f.seek(ext * 2048)
        return self.f.read(size)

    def close(self):
        try:
            self.f.close()
        except Exception:
            pass


def extract_pss_audio(data: bytes):
    """Demux do stream de audio PS (pacotes 0x1BD com sub-header 0xFFA00000) -> PCM s16le entrelacado."""
    PK = 16384
    npk = len(data) // PK
    stream = bytearray()
    for k in range(npk):
        pk = data[k * PK:(k + 1) * PK]
        if pk[:4] != b"\x00\x00\x01\xba":
            continue
        j = 14 + (pk[13] & 7)
        while j + 6 <= PK:
            if pk[j:j + 3] != b"\x00\x00\x01":
                break
            sid = pk[j + 3]
            if sid in (0xB9, 0xBA):
                break
            plen = (pk[j + 4] << 8) | pk[j + 5]
            end = j + 6 + plen if plen else PK
            if end > PK:
                end = PK
            if sid == 0xBD and j + 9 <= end:
                hl = pk[j + 8]
                pay = j + 9 + hl
                if pay <= end:
                    d = pk[pay:end]
                    if d[:4] == b"\xff\xa0\x00\x00":
                        stream += d[4:]
                    else:
                        stream += d
            if plen == 0:
                break
            j = end
    pos = 0
    rate = 48000
    chans = 2
    block = 512
    pcm = []
    blocks = 0
    total = 0
    while pos + 8 <= len(stream):
        tag = bytes(stream[pos:pos + 4])
        ln = struct.unpack_from("<I", stream, pos + 4)[0]
        pos += 8
        if tag == b"SShd":
            shd = bytes(stream[pos:pos + ln])
            pos += ln
            if len(shd) >= 16:
                rate, chans, block = struct.unpack_from("<III", shd, 4)
        elif tag == b"SSbd":
            d = bytes(stream[pos:pos + ln])
            pos += ln
            if not pcm:
                pcm = [bytearray(), bytearray()]
            for bo in range(0, len(d), block):
                pcm[blocks % max(1, chans)] += d[bo:bo + block]
                blocks += 1
            total += len(d)
        else:
            pos += ln
    if not pcm:
        return None
    n0 = len(pcm[0]) // 2
    n1 = (len(pcm[1]) // 2 if chans >= 2 else n0)
    frames = min(n0, n1)
    if frames <= 0:
        return None
    a = np.frombuffer(bytes(pcm[0]), dtype="<i2", count=frames)
    b = np.frombuffer(bytes(pcm[1]), dtype="<i2", count=frames) if chans >= 2 else a
    inter = np.empty(frames * 2, dtype="<i2")
    inter[0::2] = a
    inter[1::2] = b
    return rate, chans, block, inter, total, blocks


def write_stereo_wav(path: Path, inter: np.ndarray, rate: int):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(inter.astype("<i2").tobytes())


def movie_key(movie: str) -> str:
    return movie.replace("\\", "/").replace("/", "_")[:-4] + ".PSS.wav"


def block_movie(sub: int) -> str:
    return imp.MOVIE_PATHS[imp.MOVIE_SUB.index(int(sub))]


def default_iso() -> str:
    ini = ROOT / "launcher.ini"
    if ini.is_file():
        try:
            for line in ini.read_text(encoding="utf-8", errors="replace").splitlines():
                m = re.match(r"\s*iso\s*=\s*(.+?)\s*$", line)
                if m and m.group(1):
                    return m.group(1).strip('"')
        except Exception:
            pass
    return ""


def ensure_film_audio(sub: int, film_audio_dir: Path, iso: Iso | None):
    """Devolve o caminho do WAV 48 kHz estereo do filme do bloco; extrai da ISO se faltar."""
    movie = block_movie(sub)
    p = film_audio_dir / movie_key(movie)
    if p.is_file() and p.stat().st_size > 44:
        return p
    if iso is None:
        raise SystemExit("audio do filme nao encontrado: %s (passe --film-audio com os WAVs ou --iso <ISO>)" % p)
    ent = iso.find("MOVIE/" + movie)
    if not ent:
        raise SystemExit("filme nao encontrado na ISO: /MOVIE/%s" % movie)
    data = iso.read(ent[0], ent[1])
    r = extract_pss_audio(data)
    if r is None:
        raise SystemExit("filme sem stream de audio SSbd: %s" % movie)
    rate, chans, block, inter, total, blocks = r
    write_stereo_wav(p, inter, rate)
    return p


# --------------------------------------------------------------------------- referencias

def load_center(path: Path):
    data = path.read_bytes()
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("WAV invalido: %s" % path)
    pos = 12
    fmt = None
    raw = None
    while pos + 8 <= len(data):
        cid = data[pos:pos + 4]
        sz = struct.unpack_from("<I", data, pos + 4)[0]
        body = data[pos + 8:pos + 8 + sz]
        if cid == b"fmt " and fmt is None:
            fmt = body
        elif cid == b"data" and raw is None:
            raw = body
        pos += 8 + sz + (sz & 1)
    if fmt is None or raw is None:
        raise ValueError("WAV sem fmt/data: %s" % path)
    tag, ch, rate, _, align, bits = struct.unpack_from("<HHIIHH", fmt, 0)
    if tag == 0xFFFE and len(fmt) >= 40:
        tag = struct.unpack_from("<H", fmt, 24)[0]
    if tag != 1 or bits != 16:
        raise ValueError("esperado PCM 16 bits: %s" % path)
    a = np.frombuffer(raw, dtype="<i2").astype(np.float32) / 32768.0
    a = a.reshape(-1, ch)
    if ch >= 2:
        return (a[:, 0] + a[:, 1]) * 0.5, rate
    return a[:, 0], rate


def trim_ref(a: np.ndarray, sr: int, rel_db: float = -40.0, pad_s: float = 0.02):
    if len(a) == 0:
        return a
    peak = float(np.max(np.abs(a)))
    if peak <= 1e-7:
        return a[:0]
    thr = peak * 10.0 ** (rel_db / 20.0)
    hop = max(1, int(0.010 * sr))
    nfr = len(a) // hop
    if nfr < 1:
        return a[:0]
    fr = a[:nfr * hop].reshape(nfr, hop)
    rms = np.sqrt(np.mean(fr * fr, axis=1))
    idx = np.flatnonzero(rms > thr)
    if len(idx) == 0:
        return a[:0]
    st = max(0, idx[0] * hop - int(pad_s * sr))
    en = min(len(a), (idx[-1] + 1) * hop + int(pad_s * sr))
    seg = a[st:en].copy()
    nf = min(len(seg) // 2, int(0.005 * sr))
    if nf > 1:
        r = 0.5 - 0.5 * np.cos(np.pi * np.arange(nf, dtype=np.float64) / nf)
        seg[:nf] *= r
        seg[-nf:] *= r[::-1]
    return seg


def write_mono16(path: Path, a: np.ndarray, sr: int):
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = np.clip(np.rint(a * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())


def read_mono16(path: Path):
    w = wave.open(str(path), "rb")
    sr = w.getframerate()
    ch = w.getnchannels()
    a = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(np.float32) / 32768.0
    w.close()
    if ch > 1:
        a = a.reshape(-1, ch).mean(axis=1)
    return a, sr


def prepare_refs(subs: dict, film_audio_dir: Path, refs_dir: Path, iso: Iso | None, only: set[int],
                 pad: float = 0.10, min_ref: float = 1.6, cluster: bool = True, spk_model_dir: Path | None = None,
                 sim_thr: float = 0.50) -> dict:
    """Recorta a referencia de cada fala e grava refs/bXX/YY.wav; devolve {(sub, i): [paths...]}."""
    refs_dir.mkdir(parents=True, exist_ok=True)
    idx_path = refs_dir / "index.json"
    old_index: dict = {}
    if idx_path.is_file():
        try:
            old_index = json.loads(idx_path.read_text(encoding="utf-8")).get("subs", {})
        except Exception:
            old_index = {}
    refs: dict[tuple[int, int], dict] = {}
    selected_blocks: list[int] = []
    for b in sorted(subs, key=int):
        if only and int(b) not in only:
            continue
        lines = subs[b]
        selected_blocks.append(int(b))
        if not lines:
            continue
        path = ensure_film_audio(int(b), film_audio_dir, iso)
        x, sr = load_center(path)
        dur = len(x) / sr
        for i, e in enumerate(lines):
            a = e["start"] / 30.0
            z = e["end"] / 30.0
            pe = lines[i - 1]["end"] / 30.0 if i else -1e9
            ns = lines[i + 1]["start"] / 30.0 if i + 1 < len(lines) else 1e9
            lo = max(0.0, a - pad, (pe + a) * 0.5)
            hi = min(dur, z + pad, (z + ns) * 0.5)
            seg = x[int(lo * sr):int(hi * sr)]
            ref = trim_ref(seg, sr)
            if len(ref) < int(0.25 * sr):
                ref = seg.copy()
            pk = float(np.max(np.abs(ref))) if len(ref) else 0.0
            if pk > 0:
                ref = ref * (0.9 / pk)
            p = refs_dir / ("b%02d" % int(b)) / ("%02d.wav" % i)
            write_mono16(p, ref, sr)
            own_dur = len(ref) / float(sr)
            refs[(int(b), i)] = {
                "path": p, "own_dur": round(own_dur, 3), "ref_dur": round(own_dur, 3), "paths": [p],
                "target": (z - a), "movie": block_movie(int(b)), "group": None,
            }
        print("[refs] bloco %2d: %2d referencia(s) de %s" % (int(b), len(lines), block_movie(int(b))), flush=True)

    short = [k for k, r in refs.items() if r["own_dur"] < min_ref]
    if cluster and short:
        try:
            augment_short_refs(refs, min_ref=min_ref, sim_thr=sim_thr, spk_model_dir=spk_model_dir)
        except Exception as ex:
            print("[refs] agrupamento por locutor indisponivel (%s); usando so a propria fala" % ex, flush=True)
        for k, r in refs.items():
            tot = 0.0
            for p in r["paths"]:
                try:
                    tot += imp.wav_duration(p)
                except Exception:
                    pass
            r["ref_dur"] = round(tot, 3)

    new_index = {k: v for k, v in old_index.items() if int(k) not in set(selected_blocks)}
    for (b, i), r in refs.items():
        new_index.setdefault(str(b), []).append({
            "i": i, "target": round(r["target"], 3), "own_dur": r["own_dur"], "ref_dur": r["ref_dur"],
            "movie": r["movie"], "refs": [Path(x).relative_to(refs_dir).as_posix() for x in r["paths"]],
            "group": r["group"],
        })
    for b in selected_blocks:
        if str(b) in new_index:
            new_index[str(b)].sort(key=lambda z: z["i"])
    idx_path.write_text(json.dumps({
        "version": 2, "updated": datetime.datetime.now().isoformat(timespec="seconds"),
        "engine": ENGINE, "subs": new_index,
    }, ensure_ascii=False, indent=1), encoding="utf-8")
    return {k: r["paths"] for k, r in refs.items()}


def augment_short_refs(refs: dict, min_ref: float = 1.6, sim_thr: float = 0.50,
                       spk_model_dir: Path | None = None) -> None:
    """Falas curtas (< min_ref) ganham refs de outras falas do mesmo locutor do bloco (ECAPA)."""
    import torch
    from speechbrain.inference.speaker import EncoderClassifier
    dev = "cuda" if torch.cuda.is_available() else "cpu"
    savedir = str(spk_model_dir) if spk_model_dir else ""
    clf = EncoderClassifier.from_hparams(source="speechbrain/spkrec-ecapa-voxceleb", savedir=savedir,
                                         run_opts={"device": dev})
    print("[refs] ECAPA (%s): agrupando falas curtas (< %.2f s) por locutor" % (dev, min_ref), flush=True)

    def emb(path: Path) -> np.ndarray:
        a, sr = read_mono16(path)
        t = torch.from_numpy(a)[None, :]
        if sr != 16000:
            t = torch.nn.functional.interpolate(t[None, :], scale_factor=16000.0 / sr, mode="linear",
                                                align_corners=False)[0]
        with torch.no_grad():
            e = clf.encode_batch(t.to(dev)).squeeze().detach().cpu().numpy()
        return e / (np.linalg.norm(e) + 1e-9)

    embs: dict[tuple[int, int], np.ndarray] = {}
    for (b, i), r in refs.items():
        if r["own_dur"] < 0.25:
            continue
        try:
            embs[(b, i)] = emb(r["path"])
        except Exception:
            pass
    by_block: dict[int, list[int]] = {}
    for (b, i) in refs:
        by_block.setdefault(b, []).append(i)
    n_cluster = 0
    n_fallback = 0
    left = 0
    for b, ids in by_block.items():
        for i in ids:
            r = refs[(b, i)]
            if r["own_dur"] >= min_ref:
                continue
            if (b, i) not in embs:
                left += 1
                continue
            cands = []
            for j in ids:
                if j == i or (b, j) not in embs:
                    continue
                sim = float(np.dot(embs[(b, i)], embs[(b, j)]))
                if sim >= sim_thr:
                    cands.append((sim, refs[(b, j)]["own_dur"], j))
            cands.sort(key=lambda x: (x[0], x[1]), reverse=True)
            chosen = [r["path"]]
            total = r["own_dur"]
            for sim, d, j in cands:
                if len(chosen) >= 4 or total >= 6.5:
                    break
                chosen.append(refs[(b, j)]["path"])
                total += d
            if len(chosen) > 1:
                r["paths"] = chosen
                r["group"] = "ecapa:%d(sim %.2f)" % (len(chosen) - 1, cands[0][0])
                n_cluster += 1
            elif r["own_dur"] < 0.70:
                # sem par confiavel: usa a fala mais parecida do bloco (melhor que condicionar com 0,3 s)
                best = None
                for j in ids:
                    if j == i or (b, j) not in embs:
                        continue
                    sim = float(np.dot(embs[(b, i)], embs[(b, j)]))
                    if best is None or sim > best[0]:
                        best = (sim, j)
                if best is not None and best[0] >= 0.30:
                    r["paths"] = [r["path"], refs[(b, best[1])]["path"]]
                    r["group"] = "proxima(sim %.2f)" % best[0]
                    n_fallback += 1
                else:
                    left += 1
            else:
                left += 1
    print("[refs] curtas: %d completadas por locutor, %d pela mais parecida, %d ficaram so com a propria fala"
          % (n_cluster, n_fallback, left), flush=True)


# --------------------------------------------------------------------------- XTTS

def patch_tts_audio_loader() -> None:
    """Le WAVs com soundfile no lugar de torchaudio.load (evita exigir FFmpeg/torchcodec no Windows)."""
    try:
        import soundfile as sf
        import torch
        import torchaudio
        import TTS.tts.models.xtts as xm
    except Exception:
        return

    def load_audio_sf(audiopath, sampling_rate):
        data, lsr = sf.read(str(audiopath), dtype="float32", always_2d=True)
        audio = torch.from_numpy(data.T.copy())
        if audio.size(0) != 1:
            audio = torch.mean(audio, dim=0, keepdim=True)
        if lsr != sampling_rate:
            audio = torchaudio.functional.resample(audio, lsr, sampling_rate)
        return audio.clamp(-1, 1)

    xm.load_audio = load_audio_sf


class XttsEngine:
    def __init__(self, model_dir: Path, device: str = "auto", temperature: float = 0.72,
                 repetition_penalty: float = 8.0, top_k: int = 50, top_p: float = 0.85, seed: int = 1234):
        os.environ.setdefault("COQUI_TOS_AGREED", "1")
        import torch
        import torchaudio  # noqa: F401  (carrega antes do patch/uso)
        from TTS.tts.configs.xtts_config import XttsConfig
        from TTS.tts.models.xtts import Xtts
        patch_tts_audio_loader()
        if device == "auto":
            device = "cuda" if torch.cuda.is_available() else "cpu"
        self.device = device
        self.torch = torch
        self.seed = seed
        cfg = XttsConfig()
        cfg.load_json(str(model_dir / "config.json"))
        self.model = Xtts.init_from_config(cfg)
        self.model.load_checkpoint(cfg, checkpoint_dir=str(model_dir), eval=True)
        if device == "cuda":
            self.model.cuda()
        self.model.eval()
        self.temperature = temperature
        self.repetition_penalty = repetition_penalty
        self.top_k = top_k
        self.top_p = top_p
        self.cache = {}
        self.sr = int(getattr(cfg.audio, "output_sample_rate", XTTS_RATE))
        print("[xtts] modelo carregado de %s (%s, saida %d Hz)" % (model_dir, device, self.sr), flush=True)

    def cond(self, paths: list[Path]):
        key = tuple(str(p) for p in paths)
        if key not in self.cache:
            gpt, spk = self.model.get_conditioning_latents(audio_path=[str(p) for p in paths])
            self.cache[key] = (gpt, spk)
        return self.cache[key]

    def infer(self, text: str, latent, speed: float, seed: int) -> np.ndarray:
        self.torch.manual_seed(seed)
        gpt, spk = latent
        out = self.model.inference(
            text=text, language="pt", gpt_cond_latent=gpt, speaker_embedding=spk,
            temperature=self.temperature, length_penalty=1.0, repetition_penalty=self.repetition_penalty,
            top_k=self.top_k, top_p=self.top_p, speed=speed, enable_text_splitting=False)
        wav = out["wav"] if isinstance(out, dict) else out
        if hasattr(wav, "detach"):
            wav = wav.detach().cpu().numpy()
        return np.asarray(wav, dtype=np.float32).reshape(-1)


def trimmed_dur(a: np.ndarray, sr: int) -> float:
    return len(imp.trim_silence(a.astype(np.float64), sr)) / float(sr)


def spoken_text(text: str) -> str:
    """Texto que vai para o XTTS: sem aspas soltas, reticencias unificadas, espacos simples."""
    t = text.replace("\u2026", "...").replace("\u2019", "'").replace("\u2018", "'")
    t = t.replace("\u201c", "").replace("\u201d", "").replace('"', "")
    t = re.sub(r"\s+", " ", t).strip()
    return t


def synth_line(eng: XttsEngine, text: str, latent, target: float, raw_path: Path, seed_base: int,
               max_speed: float = 1.45, max_fit: float = 1.30, nat_tries: int = 3, speed_tries: int = 2,
               log: list | None = None) -> tuple[float, int, float, float]:
    """Gera candidatos e grava o melhor em raw_path.

    Fase natural (speed 1.0, ate nat_tries): para no primeiro candidato que couber no alvo
    (ratio <= OK_RATIO); se nenhum couber, pega o mais curto. Se o melhor natural ainda puder
    ser ajustado pelo WSOLA (ratio/0.98 <= max_fit), nem tenta acelerar. Senao, fase acelerada
    (speed <= max_speed, ate speed_tries): recalcula a speed pelo melhor candidato e para assim
    que couber ou quando o resto virar WSOLA. Devolve (speed, tentativas, duracao_xtts, ratio_xtts).
    """
    if log is None:
        log = []
    cands = []
    max_ok = target * 1.8 + 0.6
    min_ok = 0.10 if target <= 0.45 else max(0.12, target * 0.30)

    def gen(speed: float, k: int):
        wav = eng.infer(text, latent, speed, seed_base + k * 1009)
        d = trimmed_dur(wav, eng.sr)
        ratio = d / target if target > 0 else 0.0
        valid = min_ok <= d <= max_ok
        c = {"wav": wav, "speed": speed, "d": d, "ratio": ratio, "valid": valid, "k": k}
        cands.append(c)
        log.append("k=%d speed=%.2f -> %.2fs (%.2fx)%s" % (k, speed, d, ratio, "" if valid else " [descartado]"))
        return c

    k = 0
    for _ in range(max(1, nat_tries)):
        c = gen(1.0, k)
        k += 1
        if c["valid"] and c["ratio"] <= imp.OK_RATIO:
            break
    fit_nat = [c for c in cands if c["valid"] and c["ratio"] <= imp.OK_RATIO]
    if fit_nat:
        best = max(fit_nat, key=lambda c: c["ratio"])
    else:
        valid = [c for c in cands if c["valid"]] or cands
        best = min(valid, key=lambda c: c["ratio"])
        if target > 0 and best["ratio"] / 0.98 > max_fit:
            speed = 1.0
            for j in range(max(0, speed_tries)):
                if best["ratio"] <= imp.OK_RATIO or best["ratio"] / 0.98 <= max_fit:
                    break
                want = best["d"] / (target * 0.985)
                speed = min(max_speed, max(1.05 if j == 0 else speed * 1.03, want))
                c = gen(speed, k)
                k += 1
                if c["valid"] and c["ratio"] < best["ratio"]:
                    best = c
    write_mono16(raw_path, best["wav"], eng.sr)
    return best["speed"], k, best["d"], best["ratio"]


def ensure_model(model_dir: Path) -> None:
    if (model_dir / "config.json").is_file() and (model_dir / "model.pth").is_file() and (model_dir / "vocab.json").is_file():
        return
    try:
        from huggingface_hub import snapshot_download
    except Exception as ex:
        raise SystemExit("modelo XTTS-v2 ausente em %s e huggingface_hub nao instalado (%s)" % (model_dir, ex))
    print("[xtts] baixando %s para %s (aprox. 2 GB)..." % (XTTS_REPO, model_dir), flush=True)
    model_dir.mkdir(parents=True, exist_ok=True)
    snapshot_download(repo_id=XTTS_REPO, local_dir=str(model_dir), allow_patterns=XTTS_FILES)


# --------------------------------------------------------------------------- principal

def load_overrides(path: Path) -> dict[tuple[int, int], str]:
    if not path.is_file():
        return {}
    try:
        d = json.loads(path.read_text(encoding="utf-8"))
    except Exception as ex:
        raise SystemExit("JSON de textos invalido (%s): %s" % (path, ex))
    out = {}
    for k, v in (d.get("falas", d) if isinstance(d, dict) else {}).items():
        if not isinstance(v, str) or "/" not in k:
            continue
        a, b = k.split("/", 1)
        try:
            out[(int(a), int(b))] = v.strip()
        except ValueError:
            continue
    return out


def do_status(out_dir: Path, subs: dict) -> int:
    total = 0
    have = 0
    secs = 0.0
    per = []
    for b in sorted(subs, key=int):
        n = len(subs[b])
        total += n
        c = 0
        for i in range(n):
            p = out_dir / b / ("%d.wav" % i)
            if p.is_file():
                c += 1
                try:
                    secs += imp.wav_duration(p)
                except Exception:
                    pass
        have += c
        if n:
            per.append("  bloco %02d: %d/%d" % (int(b), c, n))
    mf = out_dir / "vozes.json"
    extra = ""
    if mf.is_file():
        try:
            m = json.loads(mf.read_text(encoding="utf-8"))
            st = {}
            ratios = []
            for arr in m.get("subs", {}).values():
                for e in arr:
                    st[e.get("status", "?")] = st.get(e.get("status", "?"), 0) + 1
                    ratios.append(float(e.get("ratio", 0.0)))
            extra = "; acima do alvo: %d (ok=%d, atencao=%d, acima=%d)" % (
                int(m.get("over_target", 0)), st.get("ok", 0), st.get("atencao", 0), st.get("acima", 0))
            if ratios:
                extra += "; ratio medio %.3f" % (sum(ratios) / len(ratios))
        except Exception:
            pass
    print("[clone] pacote: %s" % out_dir)
    print("[clone] cobertura: %d/%d falas; %.1f s de audio%s" % (have, total, secs, extra))
    for line in per:
        print(line)
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Clona as vozes originais dos filmes e dubla em pt-BR com XTTS-v2.")
    ap.add_argument("--iso", default="", help="ISO do jogo (padrao: [game] iso do launcher.ini)")
    ap.add_argument("--film-audio", default="", help="pasta com WAVs <movie>.PSS.wav (padrao: <work>/film_audio)")
    ap.add_argument("--out", default="", help="pasta de saida (padrao: pack/vozes)")
    ap.add_argument("--work", default="", help="pasta de trabalho (padrao: _work/clonar)")
    ap.add_argument("--model-dir", default="", help="pasta do modelo XTTS-v2 (padrao: BULLETS_XTTS_MODEL ou <work>/xtts_v2)")
    ap.add_argument("--spk-model", default="", help="pasta do modelo ECAPA (padrao: BULLETS_SPK_MODEL ou <work>/spkrec-ecapa-voxceleb)")
    ap.add_argument("--texto-json", default="", help="JSON com textos alternativos de dublagem (<bloco>/<indice>)")
    ap.add_argument("--only", default="", help="blocos separados por virgula (ex.: 1,2)")
    ap.add_argument("--falas", default="", help="falas especificas <bloco>/<indice zero-based> (ex.: 2/0,4/3) ")
    ap.add_argument("--force", action="store_true", help="refaz falas que ja existem no destino")
    ap.add_argument("--limit", type=int, default=0, help="limita a N falas nesta execucao (teste)")
    ap.add_argument("--prep-only", action="store_true", help="so extrai o audio dos filmes e as referencias")
    ap.add_argument("--status", action="store_true", help="mostra a cobertura do pacote e sai")
    ap.add_argument("--check", action="store_true", help="mostra ambiente (torch/CUDA/XTTS/modelo) e sai")
    ap.add_argument("--device", default="auto", choices=["auto", "cuda", "cpu"])
    ap.add_argument("--speed-max", type=float, default=1.45, help="velocidade maxima do XTTS (padrao 1.45)")
    ap.add_argument("--max-fit", type=float, default=1.30, help="compressao WSOLA maxima do importador (padrao 1.30)")
    ap.add_argument("--nat-tries", type=int, default=3, help="tentativas em velocidade natural (padrao 3)")
    ap.add_argument("--speed-tries", type=int, default=2, help="tentativas aceleradas (padrao 2)")
    ap.add_argument("--temperature", type=float, default=0.72)
    ap.add_argument("--repetition-penalty", type=float, default=8.0)
    ap.add_argument("--seed", type=int, default=1234)
    ap.add_argument("--seed-bump", type=int, default=0, help="desloca as sementes (para refazer falas com outra aleatoriedade)")
    ap.add_argument("--no-cluster", action="store_true", help="nao agrupa locutores (usa so a propria fala)")
    ap.add_argument("--min-ref", type=float, default=1.6, help="duracao minima da propria referencia (padrao 1.6 s)")
    ap.add_argument("--version", action="version", version="clonar_vozes %s (XTTS-v2)" % VERSION)
    args = ap.parse_args()

    subs = imp.load_texts(SUBS_JSON)
    out_dir = Path(args.out).resolve() if args.out else DEFAULT_OUT
    work_dir = Path(args.work).resolve() if args.work else DEFAULT_WORK
    film_dir = Path(args.film_audio).resolve() if args.film_audio else (work_dir / "film_audio")
    refs_dir = work_dir / "refs"
    raw_dir = work_dir / "raw"
    model_dir = (Path(args.model_dir).resolve() if args.model_dir else
                 Path(os.environ.get("BULLETS_XTTS_MODEL", str(work_dir / "xtts_v2"))).resolve())
    spk_dir = (Path(args.spk_model).resolve() if args.spk_model else
               Path(os.environ.get("BULLETS_SPK_MODEL", str(work_dir / "spkrec-ecapa-voxceleb"))).resolve())
    iso_path = args.iso.strip('"') if args.iso else default_iso()
    only = imp.parse_only(args.only, subs)
    only_keys: set[tuple[int, int]] = set()
    if args.falas.strip():
        for tok in args.falas.split(","):
            tok = tok.strip()
            if not tok:
                continue
            try:
                a, b = tok.split("/", 1)
                bi, ii = int(a), int(b)
            except ValueError:
                raise SystemExit("--falas invalido: %r (use <bloco>/<indice> zero-based, ex.: 2/0)" % tok)
            if str(bi) not in subs or not (0 <= ii < len(subs[str(bi)])):
                raise SystemExit("--falas: fala inexistente: %s" % tok)
            only_keys.add((bi, ii))
        only = {b for b, _ in only_keys}
    overrides = load_overrides(Path(args.texto_json).resolve() if args.texto_json else TEXT_OVERRIDES)

    if args.status:
        return do_status(out_dir, subs)

    if args.check:
        ok = True
        print("[check] python:", sys.version.split()[0], "|", sys.executable)
        try:
            import torch
            print("[check] torch:", torch.__version__, "| cuda:", torch.cuda.is_available(),
                  (torch.cuda.get_device_name(0) if torch.cuda.is_available() else ""))
        except Exception as ex:
            ok = False
            print("[check] torch AUSENTE/erro:", ex)
        for mod in ("soundfile", "TTS", "speechbrain", "faster_whisper"):
            try:
                m = __import__(mod)
                print("[check] %s: %s" % (mod, getattr(m, "__version__", "ok")))
            except Exception as ex:
                print("[check] %s: ausente/erro (%s)" % (mod, ex))
                if mod in ("soundfile", "TTS"):
                    ok = False
        print("[check] modelo XTTS:", model_dir, "presente" if (model_dir / "model.pth").is_file() else "ausente (sera baixado)")
        print("[check] modelo ECAPA:", spk_dir, "presente" if spk_dir.is_dir() and any(spk_dir.iterdir()) else "ausente (sera baixado)")
        print("[check] iso:", iso_path or "(nao configurada)", "ok" if iso_path and Path(iso_path).is_file() else "AUSENTE")
        return 0 if ok else 1

    # fila de falas (so blocos escolhidos)
    todo_keys: list[tuple[int, int]] = []
    for b in sorted(subs, key=int):
        if only and int(b) not in only:
            continue
        for i in range(len(subs[b])):
            if only_keys and (int(b), i) not in only_keys:
                continue
            dst = out_dir / b / ("%d.wav" % i)
            if dst.is_file() and not args.force:
                continue
            todo_keys.append((int(b), i))
            if args.limit and len(todo_keys) >= args.limit:
                break
        if args.limit and len(todo_keys) >= args.limit:
            break
    if not todo_keys:
        print("[clone] nada a fazer (todas as falas ja existem; use --force para refazer)")
        return 0

    need_films = False
    for b in sorted({b for b, _ in todo_keys}):
        if not (film_dir / movie_key(block_movie(b))).is_file():
            need_films = True
            break
    iso = None
    if need_films:
        if iso_path and Path(iso_path).is_file():
            iso = Iso(iso_path)
        else:
            raise SystemExit("audio dos filmes ausente em %s e ISO nao encontrada (%r); passe --iso ou --film-audio"
                             % (film_dir, iso_path))
    try:
        t0 = time.time()
        refs = prepare_refs(subs, film_dir, refs_dir, iso, only, min_ref=args.min_ref,
                            cluster=not args.no_cluster, spk_model_dir=spk_dir)
        print("[refs] %d referencia(s) em %.1fs -> %s" % (len(refs), time.time() - t0, refs_dir), flush=True)
    finally:
        if iso is not None:
            iso.close()
    if args.prep_only:
        return 0

    ensure_model(model_dir)
    eng = XttsEngine(model_dir, device=args.device, temperature=args.temperature,
                     repetition_penalty=args.repetition_penalty, seed=args.seed)
    ref_index = json.loads((refs_dir / "index.json").read_text(encoding="utf-8")).get("subs", {})
    ref_info = {}
    for b, arr in ref_index.items():
        for e in arr:
            ref_info[(int(b), int(e["i"]))] = e
    out_dir.mkdir(parents=True, exist_ok=True)
    new_meta: dict[tuple[int, int], dict] = {}
    n_done = 0
    stats = {"ok": 0, "atencao": 0, "acima": 0}
    t_start = time.time()
    for b, i in todo_keys:
        item = subs[str(b)][i]
        dst = out_dir / str(b) / ("%d.wav" % i)
        target = imp.target_seconds(item)
        sub_text = item["text"]
        audio_text = overrides.get((b, i), sub_text)
        paths = refs[(b, i)]
        latent = eng.cond(paths)
        raw_path = raw_dir / str(b) / ("%d.wav" % i)
        log: list[str] = []
        t1 = time.time()
        seed_base = args.seed + args.seed_bump * 7919 + b * 1000 + i * 37
        speed, gens, gen_dur, gen_ratio = synth_line(
            eng, spoken_text(audio_text), latent, target, raw_path, seed_base,
            max_speed=args.speed_max, max_fit=args.max_fit, nat_tries=args.nat_tries,
            speed_tries=args.speed_tries, log=log)
        pcm, meta = imp.process_recording(raw_path, target, fit=True, max_fit=args.max_fit)
        imp.write_pcm16(dst, pcm)
        meta["src"] = "clone-%s:%s#%d" % (ENGINE, block_movie(b), i)
        meta["engine"] = ENGINE
        meta["speed"] = round(speed, 3)
        meta["attempts"] = gens
        meta["gen_dur"] = round(gen_dur, 3)
        meta["gen_ratio"] = round(gen_ratio, 3)
        ri = ref_info.get((b, i), {})
        meta["refs"] = [Path(p).relative_to(refs_dir).as_posix() for p in paths]
        meta["ref_dur"] = round(float(ri.get("ref_dur", 0.0)), 3)
        if ri.get("group"):
            meta["group"] = ri["group"]
        if audio_text != sub_text:
            meta["text"] = audio_text
        new_meta[(b, i)] = meta
        n_done += 1
        stats[meta["status"]] = stats.get(meta["status"], 0) + 1
        print("[clone] B%02d/F%02d dur %.2fs/alvo %.2fs ratio %.2f %-7s | speed %.2f, %dx, %.1fs | %s" % (
            b, i + 1, meta["dur"], target, meta["ratio"], meta["status"].upper(),
            speed, gens, time.time() - t1, audio_text[:58]), flush=True)
        if gens > 1 or meta["status"] != "ok":
            print("        " + "; ".join(log), flush=True)
        if n_done % 10 == 0:
            imp.update_manifest(out_dir, subs, new_meta)
    if new_meta:
        m = imp.update_manifest(out_dir, subs, new_meta)
        print("[clone] pronto: %d fala(s) nesta execucao (%s), %d no pacote, %.1fs de audio, acima do alvo: %d (%.1fs)" % (
            n_done, ", ".join("%s=%d" % (k, v) for k, v in sorted(stats.items())),
            m.get("files", 0), m.get("seconds", 0), m.get("over_target", 0), time.time() - t_start), flush=True)
        print("[clone] pacote: %s" % out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
