# Prepara o backend (ps2-native-recomp), o toolchain portatil e compila as ferramentas (eerecomp, vurecomp, runtime).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\setup-backend.ps1
# Requisito: Git para Windows no PATH (para baixar o backend na primeira vez). O resto o proprio backend baixa.
param(
    [string]$Repo = 'https://github.com/exoteric33/ps2-native-recomp.git',
    [string]$Commit = '8e7b63b14a41a3b0996bb54e551362510e2cef4e'
)
$ErrorActionPreference = 'Stop'
# Caminho absoluto do PowerShell: depois do env.ps1 do backend o PATH nao tem mais a pasta WindowsPowerShell.
$psExe = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
if (-not (Test-Path -LiteralPath $psExe)) { $psExe = (Get-Process -Id $PID).Path }
$root = Split-Path -Parent $PSScriptRoot
$backend = Join-Path $root 'backend'
$log = Join-Path $root 'setup.log'

# Roda o git sem deixar o PowerShell 5.1 transformar o stderr (progresso do clone) em excecao.
function Invoke-Git {
    param([string[]]$GitArgs)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & git @GitArgs 2>&1 | ForEach-Object { Write-Host "  $_" }
        $code = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $prev
    }
    return $code
}

if (-not (Test-Path -LiteralPath (Join-Path $backend 'scripts\portable.ps1'))) {
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        throw "Backend ausente em $backend e o Git nao foi encontrado no PATH. Instale o Git para Windows e rode de novo."
    }
    if (Test-Path -LiteralPath $backend) {
        if (Get-ChildItem -LiteralPath $backend -Force | Select-Object -First 1) {
            throw "A pasta $backend existe mas nao contem o ps2-native-recomp. Remova-a ou mova-a antes de continuar."
        }
    }
    Write-Host "[setup] baixando o backend (ps2-native-recomp, commit $Commit) em $backend ..."
    $null = New-Item -ItemType Directory -Path $backend -Force
    if ((Invoke-Git @('-C', $backend, 'init', '-q')) -ne 0) { throw 'git init falhou.' }
    if ((Invoke-Git @('-C', $backend, 'remote', 'add', 'origin', $Repo)) -ne 0) { throw 'git remote add falhou.' }
    # Baixa o commit exato que foi testado com este port (raso). Se o GitHub recusar o SHA, usa a branch padrao.
    if ((Invoke-Git @('-C', $backend, 'fetch', '--depth', '1', 'origin', $Commit)) -ne 0) {
        Write-Host '[setup] fetch do commit fixado falhou; baixando a branch padrao do backend.'
        if ((Invoke-Git @('-C', $backend, 'fetch', '--depth', '1', 'origin', 'HEAD')) -ne 0) {
            throw 'Nao foi possivel baixar o backend (git fetch falhou). Verifique a internet e rode de novo.'
        }
    }
    if ((Invoke-Git @('-C', $backend, 'checkout', '-q', 'FETCH_HEAD')) -ne 0) { throw 'Nao foi possivel ativar o backend (git checkout falhou).' }
    Write-Host '[setup] backend baixado.'
}

# Patches do BulletsRecomp (mempatch PC + pontos de habilidade, carregamento rapido, titulo limpo, dump e pack de texturas).
$applyScript = Join-Path $PSScriptRoot 'apply-patches.ps1'
if (Test-Path -LiteralPath $applyScript) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File $applyScript -Backend $backend
    if ($LASTEXITCODE -ne 0) { throw "apply-patches.ps1 falhou (exit $LASTEXITCODE)" }
}

# FFmpeg LGPL compartilhado (libavcodec/libavutil/libswscale): player nativo de filmes .PSS (Fase 1).
$ffmpegScript = Join-Path $PSScriptRoot 'setup-ffmpeg.ps1'
if (Test-Path -LiteralPath $ffmpegScript) {
    & $psExe -NoProfile -ExecutionPolicy Bypass -File $ffmpegScript
    if ($LASTEXITCODE -ne 0) { throw "setup-ffmpeg.ps1 falhou (exit $LASTEXITCODE)" }
}

$portable = Join-Path $backend 'tools\portable'
if (-not (Test-Path (Join-Path $portable 'llvm-mingw\bin\clang++.exe'))) {
    Write-Host '[setup] baixando toolchain portatil (llvm-mingw, cmake, ninja, python, mingit, busybox)...'
    & $psExe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $backend 'scripts\portable.ps1')
    if ($LASTEXITCODE -ne 0) { throw "portable.ps1 falhou (exit $LASTEXITCODE)" }
}

# O env.ps1 do proprio backend deixa no PATH apenas o toolchain portatil e o Windows.
. (Join-Path $portable 'env.ps1') -Quiet
Set-Location -LiteralPath $backend

Write-Host '[setup] compilando tradutor e runtime (setup.sh --native-only)...'
# PS 5.1 transforma cada linha de stderr do bash/curl em ErrorRecord; com Stop isso aborta na primeira.
$ErrorActionPreference = 'Continue'
& bash scripts/setup.sh --native-only *> $log
$code = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
Write-Host "[setup] setup.sh exit=$code (log: $log)"
Get-Content -LiteralPath $log -Tail 20
exit $code
