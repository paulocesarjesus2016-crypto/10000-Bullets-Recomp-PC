# Importa gravacoes de dubladores (vozes reais) para os filmes de 10.000 Bullets.
#
# Coloque os WAVs em gravacoes\ com o nome B<bloco>_F<fala>.wav (ex.: B01_F01.wav = bloco 1,
# fala 1; use os numeros do roteiro gerado por -Roteiro). O script converte cada gravacao para
# PCM 16 bits mono 48 kHz, corta o silencio, normaliza o pico, confere a duracao-alvo e grava
# em pack\vozes\<bloco>\<indice>.wav. O launcher exporta PS2_VOICE_PACK e o runtime prioriza
# essas gravacoes sobre o TTS de pack\tts, fala a fala.
#
# Uso:
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Fit
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Status
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Roteiro
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Estudio
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -In "D:\gravacoes" -Only "1,2" -Force
param(
    [string]$In = '',
    [string]$Out = '',
    [string]$Only = '',
    [switch]$Force,
    [switch]$Fit,
    [double]$MaxFit = 1.30,
    [switch]$Status,
    [switch]$Roteiro,
    [switch]$Csv,
    [switch]$Estudio,
    [string]$RoteiroHtml = '',
    [string]$CsvArquivo = '',
    [string]$EstudioHtml = ''
)
$ErrorActionPreference = 'Stop'
$script = Join-Path $PSScriptRoot 'importar_gravacoes.py'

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
$a += @('-X', 'utf8', $script)
if ($In) { $a += @('--in', $In) }
if ($Out) { $a += @('--out', $Out) }
if ($Only) { $a += @('--only', $Only) }
if ($Force) { $a += '--force' }
if ($Fit) { $a += '--fit' }
if ($MaxFit -ne 1.30) { $a += @('--max-fit', [string]$MaxFit) }
if ($Status) { $a += '--status' }
if ($Roteiro -or $RoteiroHtml) {
    if ($RoteiroHtml) { $a += @('--roteiro', $RoteiroHtml) } else { $a += '--roteiro' }
}
if ($Csv -or $CsvArquivo) {
    if ($CsvArquivo) { $a += @('--csv', $CsvArquivo) } else { $a += '--csv' }
}
if ($Estudio -or $EstudioHtml) {
    if ($EstudioHtml) { $a += @('--estudio', $EstudioHtml) } else { $a += '--estudio' }
}
& $py @a
exit $LASTEXITCODE
