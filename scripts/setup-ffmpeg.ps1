# Baixa o FFmpeg LGPL compartilhado (Windows x64) usado pelo player nativo de filmes .PSS (Fase 1).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\setup-ffmpeg.ps1 [-Force]
# Destino: backend\third_party\ffmpeg\{bin,lib,include} (fora do controle de versao; veja backend\.gitignore).
# O build (build.ps1 / build-game.ps1 / setup-backend.ps1) chama este script quando o FFmpeg ainda nao esta presente.
# Variavel opcional FFMPEG_URL para apontar para outro zip com o mesmo layout (prefixo com bin/, lib/, include/).
param(
    [switch]$Force
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = Join-Path $root 'backend\third_party\ffmpeg'
$url = $env:FFMPEG_URL
if (-not $url) {
    $url = 'https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-lgpl-shared.zip'
}

function Test-FfmpegReady {
    param([string]$Dir)
    if (-not (Test-Path -LiteralPath (Join-Path $Dir 'include\libavcodec\avcodec.h'))) { return $false }
    if (-not (Test-Path -LiteralPath (Join-Path $Dir 'lib\libavcodec.dll.a'))) { return $false }
    foreach ($dll in @('avcodec-*.dll', 'avutil-*.dll', 'swscale-*.dll', 'swresample-*.dll')) {
        if (-not (Get-ChildItem -LiteralPath (Join-Path $Dir 'bin') -Filter $dll -ErrorAction SilentlyContinue | Select-Object -First 1)) { return $false }
    }
    return $true
}

if ((-not $Force) -and (Test-FfmpegReady -Dir $dest)) {
    Write-Host '[ffmpeg] ja presente em backend\third_party\ffmpeg'
    exit 0
}

$tmp = Join-Path ([System.IO.Path]::GetTempPath()) ('bullets-ffmpeg-' + [guid]::NewGuid().ToString('N'))
$zip = Join-Path $tmp 'ffmpeg.zip'
$extract = Join-Path $tmp 'x'
New-Item -ItemType Directory -Path $tmp -Force | Out-Null
try {
    Write-Host "[ffmpeg] baixando $url ..."
    try { [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12 } catch { }
    $prev = $ProgressPreference
    $ProgressPreference = 'SilentlyContinue'
    try {
        Invoke-WebRequest -Uri $url -OutFile $zip -UseBasicParsing
    }
    finally {
        $ProgressPreference = $prev
    }
    if (-not (Test-Path -LiteralPath $zip) -or ((Get-Item -LiteralPath $zip).Length -lt 1000000)) {
        throw "download do FFmpeg falhou ou veio incompleto ($zip)"
    }
    Write-Host '[ffmpeg] extraindo ...'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::ExtractToDirectory($zip, $extract)
    $prefix = $null
    $found = Get-ChildItem -LiteralPath $extract -Recurse -Filter 'avcodec.h' -File |
        Where-Object { $_.DirectoryName -match '\\include\\libavcodec$' } | Select-Object -First 1
    if ($found) { $prefix = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $found.FullName)) }
    if (-not $prefix -or -not (Test-Path -LiteralPath (Join-Path $prefix 'bin')) -or -not (Test-Path -LiteralPath (Join-Path $prefix 'lib'))) {
        throw 'o zip do FFmpeg nao tem o layout esperado (include/, lib/, bin/)'
    }
    if (Test-Path -LiteralPath $dest) { Remove-Item -LiteralPath $dest -Recurse -Force }
    $parent = Split-Path -Parent $dest
    if (-not (Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Path $parent -Force | Out-Null }
    Copy-Item -LiteralPath $prefix -Destination $dest -Recurse -Force
    if (-not (Test-FfmpegReady -Dir $dest)) { throw "FFmpeg copiado para $dest mas faltam arquivos" }
    Write-Host '[ffmpeg] instalado em backend\third_party\ffmpeg'
    exit 0
}
catch {
    Write-Host "[ffmpeg] ERRO: $($_.Exception.Message)"
    Write-Host '[ffmpeg] Verifique a internet e rode de novo, ou baixe o zip manualmente e copie o prefixo (bin/, lib/, include/) para backend\third_party\ffmpeg'
    exit 1
}
finally {
    if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
}
