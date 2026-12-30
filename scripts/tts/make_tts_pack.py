# -*- coding: utf-8 -*-
"""Gera o pack local de dublagem pt-BR (TTS) dos filmes de 10.000 Bullets.

O pack fica FORA do repositorio e do zip (pack\\tts, ignorado pelo git): sao arquivos
de voz gerados na maquina do usuario com as vozes pt-BR instaladas no Windows.
O runtime carrega o pack quando o launcher exporta PS2_TTS_PACK.

Formato do pack:
    pack/tts/<sub>/<indice>.wav   (PCM 16 bits mono, 48 kHz)
<sub> e o bloco de legenda 1..41 (o mesmo de film_subs.cpp) e <indice> e a ordem da
entrada dentro do bloco. O texto/tempos vem de falas_ptbr.json (ao lado deste script).

Vozes:
  - engine "winrt" (padrao quando o pacote winrt-* esta instalado): vozes OneCore
    do Windows, ex. "Microsoft Daniel" (masculina) / "Microsoft Maria" (feminina).
    Instale com:
      pip install winrt-runtime winrt-Windows.Media.SpeechSynthesis ^
                  winrt-Windows.Storage.Streams winrt-Windows.Media.Core ^
                  winrt-Windows.Foundation winrt-Windows.Foundation.Collections
  - engine "sapi": System.Speech (vozes SAPI Desktop, ex. "Microsoft Maria Desktop").
    Funciona sem nenhum pacote extra do Python (usa o PowerShell do Windows).
"""
from __future__ import annotations

import argparse
import asyncio
import datetime
import io
import json
import os
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
DEFAULT_TEXT = HERE / "falas_ptbr.json"
DEFAULT_OUT = ROOT / "pack" / "tts"
SAPI_PS1 = HERE / "sapi_synth.ps1"

TARGET_RATE = 48000
PEAK = 0.85
MAX_WINRT_RATE = 2.2
MAX_SAPI_RATE = 8


def read_wav_bytes(data: bytes) -> tuple[np.ndarray, int]:
    """PCM 16 bits (mono ou estereo) -> float64 mono, taxa."""
    w = wave.open(io.BytesIO(data), "rb")
    try:
        ch = w.getnchannels()
        sw = w.getsampwidth()
        sr = w.getframerate()
        raw = w.readframes(w.getnframes())
    finally:
        w.close()
    if sw != 2:
        raise ValueError("WAV nao-PCM16 nao suportado (sampwidth=%d)" % sw)
    a = np.frombuffer(raw, dtype="<i2").astype(np.float64)
    if ch > 1:
        a = a.reshape(-1, ch).mean(axis=1)
    return a, sr


def trim_silence(a: np.ndarray, sr: int, thresh: float = 256.0) -> np.ndarray:
    if len(a) == 0:
        return a
    nz = np.flatnonzero(np.abs(a) > thresh)
    if len(nz) == 0:
        return a
    start = max(0, int(nz[0]) - int(0.010 * sr))
    end = min(len(a), int(nz[-1]) + int(0.050 * sr))
    return a[start:end]


def resample(a: np.ndarray, sr: int, target: int = TARGET_RATE) -> np.ndarray:
    if sr == target or len(a) == 0:
        return a
    n_out = max(1, int(round(len(a) * target / sr)))
    x_old = np.arange(len(a), dtype=np.float64) / sr
    x_new = np.arange(n_out, dtype=np.float64) / target
    return np.interp(x_new, x_old, a)


def finish_pcm(a: np.ndarray, sr: int) -> np.ndarray:
    """Corta silencio, reamostra para 48 kHz, normaliza e devolve int16 mono."""
    a = trim_silence(a, sr)
    a = resample(a, sr, TARGET_RATE)
    peak = float(np.max(np.abs(a))) if len(a) else 0.0
    if peak > 0:
        gain = min(3.0, PEAK * 32767.0 / peak)
        a = np.clip(a * gain, -32768, 32767)
    return a.astype("<i2")


def normalize_text(text: str) -> str:
    """Texto falado: reticencias viram ponto final (o sintetizador le melhor) e espacos extras somem."""
    t = text.replace("\u2026", ".").replace("\u2019", "'").replace("\u2018", "'")
    t = t.replace("\u201c", '"').replace("\u201d", '"')
    return " ".join(t.split())


# ------------------------------- OneCore (WinRT) -------------------------------

class WinRtEngine:
    name = "winrt"

    def __init__(self, voice: str):
        from winrt.windows.media.speechsynthesis import SpeechSynthesizer

        self._cls = SpeechSynthesizer
        self.voices = [v.display_name for v in SpeechSynthesizer.all_voices]
        if voice not in self.voices:
            if voice.lower().startswith("microsoft "):
                short = voice.split(" ", 1)[1]
                match = [v for v in self.voices if v.lower() == short.lower()]
                if match:
                    voice = match[0]
            if voice not in self.voices:
                raise SystemExit(
                    "voz WinRT nao encontrada: %r (disponiveis: %s)" % (voice, ", ".join(self.voices))
                )
        self.voice = voice
        self._loop = asyncio.new_event_loop()

    async def _synth(self, text: str, rate: float) -> bytes:
        from winrt.windows.storage.streams import DataReader

        s = self._cls()
        for v in self._cls.all_voices:
            if v.display_name == self.voice:
                s.voice = v
                break
        s.options.speaking_rate = float(rate)
        stream = await s.synthesize_text_to_stream_async(text)
        size = int(stream.size)
        reader = DataReader(stream.get_input_stream_at(0))
        await reader.load_async(size)
        buf = bytearray(size)
        reader.read_bytes(buf)
        return bytes(buf)

    def synthesize(self, text: str, rate: float) -> bytes:
        # Um unico event loop para todo o pack: bem mais rapido que asyncio.run por fala.
        return self._loop.run_until_complete(self._synth(text, rate))

    def max_rate(self) -> float:
        return MAX_WINRT_RATE


# --------------------------------- SAPI (Desktop) ---------------------------------

class SapiEngine:
    name = "sapi"

    def __init__(self, voice: str):
        self.voice = voice
        # confere as vozes instaladas via PowerShell (uma vez)
        ps = (
            "Add-Type -AssemblyName System.Speech; "
            "$s=New-Object System.Speech.Synthesis.SpeechSynthesizer; "
            "$s.GetInstalledVoices() | ForEach-Object { $_.VoiceInfo.Name }; $s.Dispose()"
        )
        p = subprocess.run(
            ["powershell", "-NoProfile", "-Command", ps],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        self.voices = [v.strip() for v in (p.stdout or "").splitlines() if v.strip()]
        if voice not in self.voices:
            raise SystemExit(
                "voz SAPI nao encontrada: %r (disponiveis: %s)" % (voice, ", ".join(self.voices))
            )

    def synthesize(self, text: str, rate: float) -> bytes:
        # rate 1.0 = normal; no SAPI a escala util e -10..10 (0 = normal)
        sapi_rate = int(round((rate - 1.0) * 6.0))
        sapi_rate = max(-10, min(10, sapi_rate))
        with tempfile.TemporaryDirectory(prefix="btts") as td:
            tf = os.path.join(td, "text.txt")
            wf = os.path.join(td, "out.wav")
            with open(tf, "w", encoding="utf-8", newline="") as f:
                f.write(text)
            cmd = [
                "powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(SAPI_PS1),
                "-TextFile", tf, "-Out", wf, "-Voice", self.voice, "-Rate", str(sapi_rate),
            ]
            p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
            if p.returncode != 0 or not os.path.exists(wf):
                raise RuntimeError("sapi_synth.ps1 falhou: %s %s" % (p.stdout, p.stderr))
            with open(wf, "rb") as f:
                return f.read()

    def max_rate(self) -> float:
        return 1.0 + MAX_SAPI_RATE / 6.0


def make_engine(engine: str, voice: str | None):
    if engine in ("auto", "winrt"):
        try:
            return WinRtEngine(voice or "Microsoft Daniel")
        except SystemExit:
            if engine == "winrt":
                raise
        except Exception as e:  # winrt ausente
            if engine == "winrt":
                raise SystemExit("WinRT indisponivel: %s" % e)
    return SapiEngine(voice or "Microsoft Maria Desktop")


def process_clip(eng, text: str, target_s: float, force_rate: float | None = None) -> tuple[np.ndarray, float, float]:
    rate = float(force_rate or 1.0)
    pcm = None
    sr = TARGET_RATE
    dur = 0.0
    spoken = normalize_text(text)
    for attempt in range(5):
        raw = eng.synthesize(spoken, rate)
        a, sr = read_wav_bytes(raw)
        a_trim = trim_silence(a, sr)
        dur = len(a_trim) / float(sr)
        if force_rate is not None or target_s <= 0.0 or dur <= target_s * 0.985 or rate >= eng.max_rate():
            break
        want = dur / (target_s * 0.97)
        rate = min(eng.max_rate(), max(rate * 1.04, rate * min(1.5, want)))
    pcm = finish_pcm(a, sr)
    return pcm, rate, len(pcm) / float(TARGET_RATE)


def main() -> int:
    ap = argparse.ArgumentParser(description="Gera o pack local de dublagem TTS pt-BR dos filmes.")
    ap.add_argument("--texts", default=str(DEFAULT_TEXT))
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    ap.add_argument("--engine", choices=["auto", "winrt", "sapi"], default="auto")
    ap.add_argument("--voice", default=None)
    ap.add_argument("--only", default="", help="subs separados por virgula (ex.: 1,2,5) ou vazio = todos")
    ap.add_argument("--force", action="store_true", help="regenera WAVs ja existentes")
    ap.add_argument("--rate", type=float, default=None, help="taxa fixa (1.0 = normal); padrao ajusta para caber na legenda")
    ap.add_argument("--list-voices", action="store_true")
    args = ap.parse_args()

    if args.list_voices:
        eng = make_engine(args.engine, None) if args.engine != "winrt" else WinRtEngine(args.voice or "Microsoft Daniel")
        print("engine:", eng.name)
        for v in eng.voices:
            print(" ", v)
        return 0

    eng = make_engine(args.engine, args.voice)
    data = json.loads(Path(args.texts).read_text(encoding="utf-8"))
    subs = data["subs"]
    only = {s.strip() for s in args.only.split(",") if s.strip()}
    if only:
        missing = sorted(only - set(subs.keys()), key=int)
        if missing:
            raise SystemExit("subs inexistentes: %s" % ", ".join(missing))

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    print("[tts] engine=%s voz=%s -> %s" % (eng.name, getattr(eng, "voice", "?"), out_dir))
    done = 0
    skipped = 0
    total_sec = 0.0
    over = 0
    manifest = {"version": 1, "engine": eng.name, "voice": getattr(eng, "voice", ""), "subs": {}}

    for sub in sorted(subs.keys(), key=int):
        if only and sub not in only:
            continue
        d = out_dir / sub
        d.mkdir(parents=True, exist_ok=True)
        files = []
        for i, item in enumerate(subs[sub]):
            wav_path = d / ("%d.wav" % i)
            target = (float(item["end"]) - float(item["start"])) / 30.0
            if wav_path.exists() and not args.force:
                with wave.open(str(wav_path), "rb") as w:
                    dur = w.getnframes() / float(w.getframerate())
                files.append({"i": i, "dur": round(dur, 3), "target": round(target, 3)})
                total_sec += dur
                skipped += 1
                continue
            try:
                pcm, rate, dur = process_clip(eng, item["text"], target, args.rate)
            except Exception as e:
                print("[erro] sub %s #%d: %s" % (sub, i, e), file=sys.stderr)
                raise
            with wave.open(str(wav_path), "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(TARGET_RATE)
                w.writeframes(pcm.tobytes())
            files.append({"i": i, "dur": round(dur, 3), "target": round(target, 3), "rate": round(rate, 2)})
            total_sec += dur
            done += 1
            if dur > target * 1.10:
                over += 1
            if done % 20 == 0 or sub == "1":
                print("[tts] sub %s #%d %.2fs (alvo %.2fs, taxa %.2f): %s" % (
                    sub, i, dur, target, rate, item["text"][:52]), flush=True)
        manifest["subs"][sub] = files

    manifest["files"] = sum(len(v) for v in manifest["subs"].values())
    manifest["seconds"] = round(total_sec, 1)
    manifest["over_10pct"] = over
    manifest["generated"] = datetime.datetime.now().isoformat(timespec="seconds")
    # preserva subs nao regenerados no manifesto, se houver
    mf = out_dir / "tts.json"
    if mf.exists():
        try:
            old = json.loads(mf.read_text(encoding="utf-8"))
            for k, v in old.get("subs", {}).items():
                manifest["subs"].setdefault(k, v)
        except Exception:
            pass
    mf.write_text(json.dumps(manifest, ensure_ascii=False, indent=1), encoding="utf-8")
    print("[tts] pronto: %d gerados, %d ja existiam, %.1f s de audio, %d passam 10%% do alvo" % (
        done, skipped, total_sec, over))
    return 0


if __name__ == "__main__":
    sys.exit(main())
