# Build completo do BulletsRecomp: toolchain/backend -> jogo (ps2run.exe) -> launcher (BulletsRecomp.exe).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1 [-Iso <iso>] [-Name 10000bullets]
#        [-Setup] [-RebuildGame] [-RebuildLauncher] [-SkipGame] [-SkipLauncher] [-NoExplore] [-Widescreen] [-Frames 3600] [-Rounds 8]
param(
    [string]$Iso = '',
    [string]$Name = '',
    [switch]$Setup,
    [switch]$RebuildGame,
    [switch]$RebuildLauncher,
    [switch]$SkipGame,
    [switch]$SkipLauncher,
    [switch]$NoExplore,
    [switch]$Widescreen,
    [int]$Frames = 3600,
    [int]$Rounds = 8
)
$ErrorActionPreference = 'Stop'
# Caminho absoluto do PowerShell: o env.ps1 do backend (usado por build-game.ps1/setup-backend.ps1) deixa o PATH
# apenas com o toolchain portatil, entao chamar "powershell.exe" pelo nome pode falhar em janelas abertas pelo backend.
$psExe = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
if (-not (Test-Path -LiteralPath $psExe)) { $psExe = (Get-Process -Id $PID).Path }
$root = Split-Path -Parent $PSScriptRoot
$backend = Join-Path $root 'backend'
$exe = Join-Path $root 'BulletsRecomp.exe'
$ini = Join-Path $root 'launcher.ini'

function Read-IniValue {
    param([string]$Path, [string]$Section, [string]$Key)
    if (-not (Test-Path -LiteralPath $Path)) { return '' }
    $sec = ''
    $value = ''
    foreach ($line in Get-Content -LiteralPath $Path -ErrorAction SilentlyContinue) {
        $t = $line.Trim()
        if ($t -match '^\[(.+)\]$') { $sec = $matches[1].Trim().ToLower(); continue }
        if ($sec -eq $Section.ToLower() -and $t -match '^([^=;#]+)=(.*)$') {
            if ($matches[1].Trim().ToLower() -eq $Key.ToLower()) { $value = $matches[2].Trim().Trim('"') }
        }
    }
    return $value
}

if (-not $Name) { $Name = Read-IniValue -Path $ini -Section 'game' -Key 'name' }
if (-not $Name) { $Name = '10000bullets' }
if (-not $Iso) { $Iso = Read-IniValue -Path $ini -Section 'game' -Key 'iso' }
$runner = Join-Path $backend "build\native-$Name\ps2run.exe"

# 1. Backend e toolchain portatil
$portSh = Join-Path $backend 'scripts\port.sh'
$envSh = Join-Path $backend 'tools\portable\env.ps1'
if ($Setup -or -not (Test-Path -LiteralPath $portSh) -or -not (Test-Path -LiteralPath $envSh)) {
    Write-Host '[build] preparando backend e toolchain portatil...'
    & $psExe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'setup-backend.ps1')
    if ($LASTEXITCODE -ne 0) { throw "setup-backend.ps1 falhou (exit=$LASTEXITCODE)" }
} else {
    Write-Host '[build] backend e toolchain ja presentes (use -Setup para reconfigurar).'
}

# 1b. FFmpeg LGPL compartilhado (player nativo de filmes .PSS; baixa uma vez em backend\third_party\ffmpeg)
$ffmpegScript = Join-Path $PSScriptRoot 'setup-ffmpeg.ps1'
if (Test-Path -LiteralPath $ffmpegScript) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File $ffmpegScript
    if ($LASTEXITCODE -ne 0) { throw "setup-ffmpeg.ps1 falhou (exit $LASTEXITCODE)" }
}

# 2. Jogo (recompilacao + runner nativo)
if ($SkipGame) {
    Write-Host '[build] jogo: pulado (-SkipGame)'
} elseif ((Test-Path -LiteralPath $runner) -and -not $RebuildGame) {
    Write-Host "[build] jogo ja compilado: $runner (use -RebuildGame para refazer)"
} else {
    if (-not $Iso) { throw 'ISO do jogo nao informada. Use -Iso "caminho\10.000 BULLETS.iso" ou configure na aba Inicio do launcher.' }
    if (-not (Test-Path -LiteralPath $Iso)) { throw "ISO nao encontrada: $Iso" }
    $gameArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'build-game.ps1'),
                  '-Iso', $Iso, '-Name', $Name, '-Frames', "$Frames", '-Rounds', "$Rounds")
    if ($NoExplore) { $gameArgs += '-NoExplore' }
    if ($Widescreen) { $gameArgs += '-Widescreen' }
    Write-Host "[build] compilando o jogo '$Name' a partir de $Iso ..."
    & $psExe @gameArgs
    if ($LASTEXITCODE -ne 0) { throw "build-game.ps1 falhou (exit=$LASTEXITCODE)" }
}

# 3. Launcher nativo
if ($SkipLauncher) {
    Write-Host '[build] launcher: pulado (-SkipLauncher)'
} elseif ((Test-Path -LiteralPath $exe) -and -not $RebuildLauncher) {
    Write-Host "[build] launcher ja compilado: $exe (use -RebuildLauncher para refazer)"
} else {
    Write-Host '[build] compilando o launcher...'
    & $psExe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'build-launcher.ps1')
    if ($LASTEXITCODE -ne 0) { throw "build-launcher.ps1 falhou (exit=$LASTEXITCODE)" }
}

Write-Host ''
Write-Host '[build] concluido.'
if (Test-Path -LiteralPath $exe) { Write-Host "  Launcher : $exe" }
if (Test-Path -LiteralPath $runner) { Write-Host "  Runner   : $runner" }
Write-Host "  Jogar    : powershell -NoProfile -ExecutionPolicy Bypass -File `"$root\scripts\run.ps1`""
exit 0
