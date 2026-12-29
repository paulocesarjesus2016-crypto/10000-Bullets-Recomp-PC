# Gera o C++ recompilado e compila o runner nativo do 10.000 Bullets a partir da ISO.
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build-game.ps1 [-Iso <caminho>] [-Name 10000bullets]
#                                                       [-Frames N] [-Rounds N] [-NoExplore] [-Widescreen] [-LogFile <arquivo>]
param(
    [string]$Iso = '',
    [string]$Name = '10000bullets',
    [int]$Frames = 3600,
    [int]$Rounds = 8,
    [switch]$NoExplore,
    [switch]$Widescreen,
    [string]$LogFile = ''
)
$ErrorActionPreference = 'Stop'
# Caminho absoluto do PowerShell: o env.ps1 do backend (dot-sourced mais abaixo) reescreve o PATH
# sem a pasta WindowsPowerShell, entao chamar "powershell.exe" pelo nome deixa de funcionar.
$psExe = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
if (-not (Test-Path -LiteralPath $psExe)) { $psExe = (Get-Process -Id $PID).Path }
$root = Split-Path -Parent $PSScriptRoot
$backend = Join-Path $root 'backend'
if (-not $LogFile) { $LogFile = Join-Path $root 'build-game.log' }

if (-not $Iso) {
    throw 'ISO nao informada. Use -Iso "caminho\10.000 BULLETS.iso" (PAL, SLES-53481) ou selecione a ISO na aba Inicio do launcher.'
}
if (-not (Test-Path -LiteralPath $Iso)) { throw "ISO nao encontrada: $Iso" }
$isoWin = (Resolve-Path -LiteralPath $Iso).Path
$isoBash = '/' + $isoWin.Substring(0, 1).ToLower() + $isoWin.Substring(2).Replace('\', '/')

# O env.ps1 do backend limpa o PATH e varias variaveis; roda dentro de uma funcao para as variaveis dele
# (inclusive nomes comuns como $Name) nao sobrescreverem as deste script.
function Enable-PortableTools {
    param([string]$BackendDir)
    . (Join-Path $BackendDir 'tools\portable\env.ps1') -Quiet
}
if (-not (Test-Path (Join-Path $backend 'tools\portable\env.ps1')) -or -not (Test-Path (Join-Path $backend 'scripts\port.sh'))) {
    # Primeira vez (ou clone novo): baixa o backend + toolchain portatil e compila as ferramentas dele.
    Write-Host '[build-game] backend/toolchain ausente; executando setup-backend.ps1 (o primeiro download tem ~1 GB)...'
    $ErrorActionPreference = 'Continue'
    & $psExe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'setup-backend.ps1')
    $setupCode = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($setupCode -ne 0) { throw "setup-backend.ps1 falhou (exit=$setupCode)" }
}
Enable-PortableTools -BackendDir $backend

# Backend ja existente pode ter vindo de um clone antigo: reaplica os patches do BulletsRecomp (idempotente).
$applyScript = Join-Path $PSScriptRoot 'apply-patches.ps1'
if (Test-Path -LiteralPath $applyScript) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File $applyScript -Backend $backend
    if ($LASTEXITCODE -ne 0) { throw "apply-patches.ps1 falhou (exit $LASTEXITCODE)" }
}

# FFmpeg LGPL compartilhado (player nativo de filmes .PSS): baixa uma vez em backend\third_party\ffmpeg.
$ffmpegScript = Join-Path $PSScriptRoot 'setup-ffmpeg.ps1'
if (Test-Path -LiteralPath $ffmpegScript) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File $ffmpegScript
    if ($LASTEXITCODE -ne 0) { throw "setup-ffmpeg.ps1 falhou (exit $LASTEXITCODE)" }
}

$logWin = [System.IO.Path]::GetFullPath($LogFile)
$logParent = Split-Path -Parent $logWin
if ($logParent -and -not (Test-Path -LiteralPath $logParent)) { New-Item -ItemType Directory -Path $logParent -Force | Out-Null }
$logBash = $logWin -replace '\\', '/'
$runPortBash = ($root -replace '\\', '/') + '/scripts/run-port.sh'

$portArgs = @('scripts/port.sh', $Name, $isoBash, '--native-only', '--frames', "$Frames", '--rounds', "$Rounds")
if ($NoExplore) { $portArgs += '--no-explore' }
if ($Widescreen) { $portArgs += '--widescreen' }
# Patches de codigo do jogo (formato PCSX2 .pnach em patches\): o port.sh aplica no ELF antes de traduzir.
$pnachDir = Join-Path $PSScriptRoot '..\patches'
if (Test-Path -LiteralPath $pnachDir) {
    foreach ($p in (Get-ChildItem -LiteralPath $pnachDir -Filter '*.pnach' | Sort-Object Name)) {
        $pWin = $p.FullName
        $pBash = '/' + $pWin.Substring(0, 1).ToLower() + $pWin.Substring(2).Replace('\', '/')
        $portArgs += @('--pnach', $pBash)
        Write-Host "[build-game] patch de codigo: $($p.Name)"
    }
}

Write-Host "[build-game] port.sh $Name <- $isoWin"
Write-Host "[build-game] log: $logWin"

Push-Location -LiteralPath $backend
try {
    $ErrorActionPreference = 'Continue'
    & bash $runPortBash $logBash @portArgs
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
}
finally {
    Pop-Location
}

Write-Host "[build-game] port.sh exit=$code"
# Traducao pt-BR dos dialogos (patch de bytes BRDPATCH aplicado pelo runtime via PS2_DISC_PATCH).
$ptbrDisc = Join-Path $PSScriptRoot '..\patches\bullets-ptbr-disc.bin'
if ($code -eq 0 -and (Test-Path -LiteralPath $ptbrDisc)) {
    $gameDir = Join-Path $backend ('games\' + $Name)
    if (Test-Path -LiteralPath $gameDir) {
        Copy-Item -LiteralPath $ptbrDisc -Destination (Join-Path $gameDir 'bullets-ptbr-disc.bin') -Force
        Write-Host '[build-game] traducao pt-BR: bullets-ptbr-disc.bin copiada para a pasta do jogo'
    }
}
if (Test-Path -LiteralPath $logWin) { Get-Content -LiteralPath $logWin -Tail 30 }
exit $code
