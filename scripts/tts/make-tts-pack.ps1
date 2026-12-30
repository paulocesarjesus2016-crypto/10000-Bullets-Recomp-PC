# Gera o pack local de dublagem pt-BR (TTS) dos filmes em pack\tts.
# O pack fica FORA do repositorio e do zip (pack\tts no .gitignore); e gerado nesta
# maquina com as vozes pt-BR instaladas no Windows.
#
# Uso:
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1 -Voice "Microsoft Maria"
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1 -Only "1,2" -Force
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1 -ListVoices
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1 -Engine sapi -Voice "Microsoft Maria Desktop"
param(
    [string]$Voice = '',
    [ValidateSet('auto', 'winrt', 'sapi')][string]$Engine = 'auto',
    [string]$Only = '',
    [string]$Out = '',
    [switch]$Force,
    [switch]$ListVoices
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$script = Join-Path $PSScriptRoot 'make_tts_pack.py'

$py = ''
$cmd = Get-Command 'python.exe' -ErrorAction SilentlyContinue
if ($cmd) { $py = $cmd.Source }
if (-not $py) {
    $cmd = Get-Command 'py.exe' -ErrorAction SilentlyContinue
    if ($cmd) { $py = $cmd.Source; $usePy = $true }
}
if (-not $py) {
    foreach ($cand in @(
        (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python312\python.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python311\python.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python313\python.exe'))) {
        if (Test-Path -LiteralPath $cand) { $py = $cand; break }
    }
}
if (-not $py) { throw 'Python 3 nao encontrado. Instale o Python 3 e rode de novo.' }

$a = @()
if ($usePy) { $a += '-3' }
$a += @('-X', 'utf8', $script, '--engine', $Engine)
if ($Voice) { $a += @('--voice', $Voice) }
if ($Only) { $a += @('--only', $Only) }
if ($Out) { $a += @('--out', $Out) } else { $a += @('--out', (Join-Path $root 'pack\tts')) }
if ($Force) { $a += '--force' }
if ($ListVoices) { $a += '--list-voices' }
& $py @a
exit $LASTEXITCODE
