# -*- coding: utf-8 -*-
"""QA do pack de vozes (clonadas ou gravadas): ASR (texto) + similaridade de locutor + duracao.

Uso:
  python scripts\\dub\\qa_vozes.py --pack pack\\vozes --refs _work\\clonar\\refs \\
      [--model large-v3-turbo] [--whisper-dir <pasta>] [--json qa.json] [--only 1,2] [--worst 25] [--list]

Le o WAV final <pack>/<bloco>/<indice>.wav (48 kHz), transcreve com faster-whisper (pt-BR) e
compara com o texto falado (falas_ptbr.json ou o override de falas_dub.json).
Similaridade: 1 - distancia de edicao de palavras / max(palavras); normaliza caixa,
pontuacao e numeros pequenos.
--refs aponta para a pasta de referencias (bXX/YY.wav) e compara a voz gerada com a
referencia original da mesma fala usando ECAPA (speechbrain, cosine).
Requer: faster-whisper, speechbrain, numpy, scipy e torch (requirements-clonagem.txt).
"""
from __future__ import annotations

import argparse
import json
import os
import re
import time
import unicodedata
import wave
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / "scripts" / "tts" / "falas_ptbr.json").is_file())
SUBS_JSON = ROOT / "scripts" / "tts" / "falas_ptbr.json"
OVERRIDES_JSON = ROOT / "scripts" / "dub" / "falas_dub.json"

NUM = {"0": "zero", "1": "um", "2": "dois", "3": "tres", "4": "quatro", "5": "cinco", "6": "seis",
       "7": "sete", "8": "oito", "9": "nove", "10": "dez", "20": "vinte"}


def read_wav(path: Path):
    w = wave.open(str(path), "rb")
    sr, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
    a = np.frombuffer(w.readframes(n), "<i2").astype(np.float32) / 32768.0
    w.close()
    if ch > 1:
        a = a.reshape(-1, ch).mean(axis=1)
    return a, sr


def resample16(a: np.ndarray, sr: int) -> np.ndarray:
    if sr == 16000:
        return a.astype(np.float32)
    from math import gcd
    from scipy.signal import resample_poly
    g = gcd(16000, sr)
    return resample_poly(a, 16000 // g, sr // g).astype(np.float32)


def load_overrides(path: Path):
    if not path.is_file():
        return {}
    d = json.loads(path.read_text(encoding="utf-8"))
    out = {}
    for k, v in (d.get("falas", d) if isinstance(d, dict) else {}).items():
        if isinstance(v, str) and "/" in k:
            a, b = k.split("/", 1)
            try:
                out[(int(a), int(b))] = v.strip()
            except ValueError:
                pass
    return out


def norm_words(text: str) -> list[str]:
    t = text.lower().replace("\u2019", "'").replace("\u201c", '"').replace("\u201d", '"')
    t = t.replace("3d", "tres d").replace("3 d", "tres d")
    t = re.sub(r"\b(\d+)\b", lambda m: NUM.get(m.group(1), m.group(1)), t)
    t = unicodedata.normalize("NFKD", t)
    t = "".join(c for c in t if not unicodedata.combining(c))
    t = re.sub(r"[^a-z0-9']+", " ", t)
    return [w for w in t.split() if w]


def word_sim(ref: str, hyp: str) -> float:
    a = norm_words(ref)
    b = norm_words(hyp)
    if not a and not b:
        return 1.0
    if not a or not b:
        return 0.0
    # Levenshtein nas palavras
    prev = list(range(len(b) + 1))
    for i, wa in enumerate(a, 1):
        cur = [i] + [0] * len(b)
        for j, wb in enumerate(b, 1):
            cur[j] = min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (0 if wa == wb else 1))
        prev = cur
    return 1.0 - prev[-1] / float(max(len(a), len(b)))


def main() -> int:
    ap = argparse.ArgumentParser(description="QA do pack de vozes (ASR + locutor + duracao).")
    ap.add_argument("--pack", required=True, help="pasta do pack (ex.: pack/vozes)")
    ap.add_argument("--refs", default="", help="pasta refs (com bXX/YY.wav) para similaridade de locutor")
    ap.add_argument("--model", default="large-v3-turbo", help="modelo faster-whisper (padrao large-v3-turbo)")
    ap.add_argument("--whisper-dir", default="", help="pasta local do modelo whisper (padrao: cache do HF)")
    ap.add_argument("--json", default="", help="grava os resultados por fala neste JSON")
    ap.add_argument("--only", default="", help="blocos separados por virgula (ex.: 1,2)")
    ap.add_argument("--list", action="store_true", help="so lista o que ha no pack (sem ASR)")
    ap.add_argument("--worst", type=int, default=25, help="quantas falas piores mostrar (padrao 25)")
    args = ap.parse_args()

    pack = Path(args.pack).resolve()
    subs = json.loads(SUBS_JSON.read_text(encoding="utf-8"))["subs"]
    overrides = load_overrides(OVERRIDES_JSON)
    only = {int(x) for x in args.only.split(",") if x.strip()} if args.only else set()
    items = []
    for b in sorted(subs, key=int):
        if only and int(b) not in only:
            continue
        for i, e in enumerate(subs[b]):
            p = pack / b / ("%d.wav" % i)
            if not p.is_file():
                continue
            tgt = (float(e["end"]) - float(e["start"])) / 30.0
            items.append((b, i, p, e["text"], overrides.get((int(b), i), e["text"]), tgt))
    if not items:
        print("nenhum WAV encontrado em", pack)
        return 1
    print("itens:", len(items))
    if args.list:
        for b, i, p, text, spoken, tgt in items:
            a, sr = read_wav(p)
            print("B%02d/F%02d dur %.2f/alvo %.2f ratio %.2f | %s" % (int(b), i + 1, len(a) / sr, tgt, len(a) / sr / tgt, spoken))
        return 0

    # ASR
    from faster_whisper import WhisperModel
    wdir = args.whisper_dir
    if not wdir and os.environ.get("BULLETS_WHISPER_DIR"):
        wdir = os.environ["BULLETS_WHISPER_DIR"]
    t0 = time.time()
    try:
        wm = WhisperModel(args.model, device="cuda", compute_type="float16", download_root=wdir or None)
        dev = "cuda"
    except Exception as ex:
        print("cuda falhou (%s); usando cpu int8" % ex)
        wm = WhisperModel(args.model, device="cpu", compute_type="int8", download_root=wdir or None)
        dev = "cpu"
    print("whisper %s (%s) carregado em %.1fs" % (args.model, dev, time.time() - t0), flush=True)

    # ECAPA
    clf = None
    if args.refs:
        import torch
        from speechbrain.inference.speaker import EncoderClassifier
        spk_dir = os.environ.get("BULLETS_SPK_MODEL", "")
        kw = {"source": "speechbrain/spkrec-ecapa-voxceleb",
              "run_opts": {"device": "cuda" if torch.cuda.is_available() else "cpu"}}
        if spk_dir:
            kw["savedir"] = spk_dir
        clf = EncoderClassifier.from_hparams(**kw)

        def emb(a16):
            t = torch.from_numpy(a16.astype(np.float32))[None, :]
            with torch.no_grad():
                e = clf.encode_batch(t.cuda() if torch.cuda.is_available() else t).squeeze().detach().cpu().numpy()
            return e / (np.linalg.norm(e) + 1e-9)

    refs_dir = Path(args.refs).resolve() if args.refs else None
    out = []
    t1 = time.time()
    for n, (b, i, p, sub_text, spoken, tgt) in enumerate(items):
        a, sr = read_wav(p)
        a16 = resample16(a, sr)
        segs, info = wm.transcribe(a16, language="pt", beam_size=1, vad_filter=False)
        hyp = " ".join(s.text.strip() for s in segs).strip()
        sim = word_sim(spoken, hyp)
        sim_sub = word_sim(sub_text, hyp)
        dur = len(a) / float(sr)
        spk = None
        if clf is not None:
            e_out = emb(a16)
            best = -1.0
            rp = refs_dir / ("b%02d" % int(b)) / ("%02d.wav" % i)
            if rp.is_file():
                ra, rsr = read_wav(rp)
                best = float(np.dot(e_out, emb(resample16(ra, rsr))))
            spk = round(best, 3)
        rec = {"b": int(b), "i": i, "dur": round(dur, 3), "target": round(tgt, 3), "ratio": round(dur / tgt, 3),
               "sim": round(sim, 3), "sim_sub": round(sim_sub, 3), "spk": spk,
               "spoken": spoken, "hyp": hyp}
        out.append(rec)
        if (n + 1) % 10 == 0:
            print("  %d/%d (%.1fs)" % (n + 1, len(items), time.time() - t1), flush=True)
    sims = np.array([r["sim"] for r in out])
    simss = np.array([r["sim_sub"] for r in out])
    ratios = np.array([r["ratio"] for r in out])
    print("ASR: sim falado med %.3f (min %.3f) | sim legenda med %.3f | <0.85: %d | <0.70: %d" % (
        float(np.median(sims)), float(sims.min()), float(np.median(simss)),
        int((sims < 0.85).sum()), int((sims < 0.70).sum())))
    print("DUR: ratio med %.3f | >1.005: %d | >1.10: %d | <0.80: %d" % (
        float(np.median(ratios)), int((ratios > 1.005).sum()), int((ratios > 1.10).sum()), int((ratios < 0.80).sum())))
    if clf is not None:
        spks = np.array([r["spk"] for r in out if r["spk"] is not None])
        if len(spks):
            print("LOCUTOR: cosine com a ref med %.3f (min %.3f, p10 %.3f)" % (
                float(np.median(spks)), float(spks.min()), float(np.percentile(spks, 10))))
    order = sorted(out, key=lambda r: r["sim"])
    print("== piores ASR:")
    for r in order[:args.worst]:
        print("  B%02d/F%02d sim %.2f spk %s ratio %.2f | %s | ASR: %s" % (
            r["b"], r["i"] + 1, r["sim"], r["spk"], r["ratio"], r["spoken"][:62], r["hyp"][:62]))
    if args.json:
        Path(args.json).write_text(json.dumps(out, ensure_ascii=False, indent=1), encoding="utf-8")
        print("json ->", args.json)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
