# Abre o BulletsRecomp.exe (compila o launcher antes se ele ainda nao existir).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\run.ps1 [-Wait]
param([switch]$Wait)
$ErrorActionPreference = 'Stop'
$psExe = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
if (-not (Test-Path -LiteralPath $psExe)) { $psExe = (Get-Process -Id $PID).Path }
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root 'BulletsRecomp.exe'
if (-not (Test-Path -LiteralPath $exe)) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'build-launcher.ps1')
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao compilar o launcher.' }
}
if ($Wait) {
    Start-Process -FilePath $exe -WorkingDirectory $root -Wait
} else {
    Start-Process -FilePath $exe -WorkingDirectory $root
}
exit 0
