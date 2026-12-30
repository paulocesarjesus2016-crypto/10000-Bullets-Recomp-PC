# Sintetiza uma frase em pt-BR com as vozes SAPI Desktop (System.Speech) em WAV PCM
# 16 bits mono 48 kHz. Usado por make_tts_pack.py como alternativa (engine sapi)
# quando as vozes OneCore (WinRT) nao estao disponiveis.
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File sapi_synth.ps1 -TextFile a.txt -Out b.wav [-Voice "Microsoft Maria Desktop"] [-Rate 0]
param(
    [Parameter(Mandatory = $true)][string]$TextFile,
    [Parameter(Mandatory = $true)][string]$Out,
    [string]$Voice = 'Microsoft Maria Desktop',
    [int]$Rate = 0,
    [int]$SampleRate = 48000
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$text = [System.IO.File]::ReadAllText($TextFile, [System.Text.Encoding]::UTF8)
$s = New-Object System.Speech.Synthesis.SpeechSynthesizer
try {
    $s.SelectVoice($Voice)
    $s.Rate = [Math]::Max(-10, [Math]::Min(10, $Rate))
    $fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(
        $SampleRate,
        [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,
        [System.Speech.AudioFormat.AudioChannel]::Mono)
    $s.SetOutputToWaveFile($Out, $fmt)
    $s.Speak($text)
    $s.SetOutputToNull()
}
finally {
    $s.Dispose()
}
