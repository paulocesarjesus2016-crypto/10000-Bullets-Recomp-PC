# Aplica os patches do BulletsRecomp no backend (ps2-native-recomp) de forma idempotente.
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\apply-patches.ps1 [-Backend <pasta>] [-Check]
# Cada patch em patches\*.patch e testado com "git apply --reverse --check": se ja esta aplicado, pula;
# senao aplica com "git apply". Assim rodar de novo nao duplica nem quebra o backend.
# Com -Check, so confere (nao altera nada) e sai com codigo 1 se algum patch nao encaixar.
param(
    [string]$Backend = '',
    [switch]$Check
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Backend) { $Backend = Join-Path $root 'backend' }
$patches = Join-Path $root 'patches'
if (-not (Test-Path -LiteralPath $Backend)) { throw "Backend ausente: $Backend" }
if (-not (Test-Path -LiteralPath $patches)) { Write-Host '[patches] pasta patches\ ausente; nada a aplicar.'; exit 0 }

function Invoke-GitQuiet {
    param([string[]]$GitArgs)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & git @GitArgs *> $null
        $code = $LASTEXITCODE
    }
    finally { $ErrorActionPreference = $prev }
    return $code
}

$applied = 0
$missing = 0
foreach ($file in (Get-ChildItem -LiteralPath $patches -Filter '*.patch' | Sort-Object Name)) {
    $already = (Invoke-GitQuiet @('-C', $Backend, 'apply', '--reverse', '--check', $file.FullName)) -eq 0
    if ($already) {
        Write-Host "[patches] ja aplicado: $($file.Name)"
        continue
    }
    $can = (Invoke-GitQuiet @('-C', $Backend, 'apply', '--check', $file.FullName)) -eq 0
    if (-not $can) {
        Write-Host "[patches] AVISO: $($file.Name) nao encaixa neste backend (commit diferente?); pulando."
        $missing++
        continue
    }
    if ($Check) {
        Write-Host "[patches] aplicavel (nao aplicado): $($file.Name)"
        continue
    }
    if ((Invoke-GitQuiet @('-C', $Backend, 'apply', $file.FullName)) -ne 0) {
        throw "Falha ao aplicar $($file.Name)"
    }
    Write-Host "[patches] aplicado: $($file.Name)"
    $applied++
}
Write-Host "[patches] $applied patch(es) aplicado(s) agora."
if ($Check -and $missing -gt 0) { exit 1 }
exit 0
