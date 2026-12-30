# Clona as vozes originais dos filmes de 10.000 Bullets e dubla tudo em pt-BR (XTTS-v2 local).
#
# Le o audio dos filmes da sua ISO (ou os WAVs ja extraidos em -FilmAudio), recorta a fala
# original em ingles como referencia de cada fala, sintetiza o texto pt-BR com o XTTS-v2
# clonando o locutor e grava em pack\vozes\<bloco>\<indice>.wav (PCM 16 bits mono 48 kHz)
# + vozes.json. O launcher exporta PS2_VOICE_PACK e o runtime prioriza essas vozes sobre o
# TTS de pack\tts, fala a fala.
#
# O modelo, as referencias, os WAVs gerados e o pack ficam FORA do Git e do zip (pack\vozes,
# _work\clonar). Uso pessoal/local: nao redistribua as vozes clonadas.
#
# Requisitos: Python 3.12 com os pacotes de scripts\dub\requirements-clonagem.txt (de
# preferencia num venv; veja o README, secao "Dublagem por clonagem de voz"), a ISO do jogo
# configurada em launcher.ini (ou -Iso) e, para GPU, driver NVIDIA com CUDA.
#
# Uso:
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1 -Check
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1 -Only "1,2" -Out _work\clonar\teste
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1 -Falas "2/0,4/0" -Force
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1 -Status
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\clonar-vozes.ps1 -Python "D:\venv\Scripts\python.exe"
param(
    [string]$Iso = '',
    [string]$FilmAudio = '',
    [string]$Out = '',
    [string]$Work = '',
    [string]$ModelDir = '',
    [string]$SpkModel = '',
    [string]$TextoJson = '',
    [string]$Only = '',
    [string]$Falas = '',
    [switch]$Force,
    [int]$Limit = 0,
    [switch]$PrepOnly,
    [switch]$Status,
    [switch]$Check,
    [ValidateSet('auto', 'cuda', 'cpu')][string]$Device = 'auto',
    [double]$SpeedMax = 0,
    [double]$MaxFit = 0,
    [int]$NatTries = 0,
    [int]$SpeedTries = 0,
    [int]$Seed = 0,
    [int]$SeedBump = 0,
    [switch]$NoCluster,
    [double]$MinRef = 0,
    [string]$Python = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$script = Join-Path $PSScriptRoot 'clonar_vozes.py'

# Interpretador: -Python, BULLETS_XTTS_PYTHON, venv local/da maquina (E:\vozes_ia\venv) ou python do PATH.
$py = $Python
if (-not $py) { $py = $env:BULLETS_XTTS_PYTHON }
if (-not $py) {
    foreach ($cand in @(
        (Join-Path $root 'vozes_ia\venv\Scripts\python.exe'),
        'E:\vozes_ia\venv\Scripts\python.exe')) {
        if (Test-Path -LiteralPath $cand) { $py = $cand; break }
    }
}
if (-not $py) {
    $cmd = Get-Command 'python.exe' -ErrorAction SilentlyContinue
    if ($cmd) { $py = $cmd.Source }
}
if (-not $py) {
    throw 'Python da clonagem nao encontrado. Passe -Python <python.exe> ou defina BULLETS_XTTS_PYTHON (veja scripts\dub\requirements-clonagem.txt).'
}
if (-not (Test-Path -LiteralPath $py)) { throw "Python nao encontrado: $py" }

# Modelos: -Modelo/-SpkModel, variaveis BULLETS_XTTS_MODEL/BULLETS_SPK_MODEL ou o cache local conhecido.
if (-not $ModelDir -and -not $env:BULLETS_XTTS_MODEL) {
    foreach ($cand in @((Join-Path $root '_work\clonar\xtts_v2'), 'E:\vozes_ia\models\xtts_v2')) {
        if (Test-Path -LiteralPath (Join-Path $cand 'model.pth')) { $ModelDir = $cand; break }
    }
}
if (-not $SpkModel -and -not $env:BULLETS_SPK_MODEL) {
    foreach ($cand in @((Join-Path $root '_work\clonar\spkrec-ecapa-voxceleb'), 'E:\vozes_ia\models\spkrec-ecapa-voxceleb')) {
        if (Test-Path -LiteralPath $cand) { $SpkModel = $cand; break }
    }
}
if (-not $env:COQUI_TOS_AGREED) { $env:COQUI_TOS_AGREED = '1' }

$a = @('-X', 'utf8', $script, '--device', $Device)
if ($Iso) { $a += @('--iso', $Iso) }
if ($FilmAudio) { $a += @('--film-audio', $FilmAudio) }
if ($Out) { $a += @('--out', $Out) }
if ($Work) { $a += @('--work', $Work) }
if ($ModelDir) { $a += @('--model-dir', $ModelDir) }
if ($SpkModel) { $a += @('--spk-model', $SpkModel) }
if ($TextoJson) { $a += @('--texto-json', $TextoJson) }
if ($Only) { $a += @('--only', $Only) }
if ($Falas) { $a += @('--falas', $Falas) }
if ($Force) { $a += '--force' }
if ($Limit -gt 0) { $a += @('--limit', [string]$Limit) }
if ($PrepOnly) { $a += '--prep-only' }
if ($Status) { $a += '--status' }
if ($Check) { $a += '--check' }
if ($SpeedMax -gt 0) { $a += @('--speed-max', [string]$SpeedMax) }
if ($MaxFit -gt 0) { $a += @('--max-fit', [string]$MaxFit) }
if ($NatTries -gt 0) { $a += @('--nat-tries', [string]$NatTries) }
if ($SpeedTries -gt 0) { $a += @('--speed-tries', [string]$SpeedTries) }
if ($Seed -gt 0) { $a += @('--seed', [string]$Seed) }
if ($SeedBump -ne 0) { $a += @('--seed-bump', [string]$SeedBump) }
if ($NoCluster) { $a += '--no-cluster' }
if ($MinRef -gt 0) { $a += @('--min-ref', [string]$MinRef) }
& $py @a
exit $LASTEXITCODE
