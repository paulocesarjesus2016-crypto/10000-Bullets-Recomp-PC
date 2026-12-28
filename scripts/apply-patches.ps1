# Aplica os patches do BulletsRecomp no backend (ps2-native-recomp) de forma idempotente.
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\apply-patches.ps1 [-Backend <pasta>] [-Check]
# Cada patch em patches\*.patch e testado com "git apply --reverse --check": se ja esta aplicado, pula;
# se ainda nao esta aplicado, aplica com "git apply".
# Se algum patch nao encaixa nem como aplicado nem como novo (backend de uma versao anterior, com os
# mesmos arquivos ja modificados por um patch antigo do BulletsRecomp), os arquivos tocados pelos
# patches voltam ao commit do backend (git checkout --) e todos os patches sao aplicados de novo.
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

$list = @(Get-ChildItem -LiteralPath $patches -Filter '*.patch' | Sort-Object Name)
if ($list.Count -eq 0) { Write-Host '[patches] nenhum patch em patches\.'; exit 0 }

# arquivos tocados pelos patches (linhas "+++ b/caminho")
$allFiles = @{}
$state = @{}   # FullName -> 'applied' | 'new' | 'conflict'
$hasConflict = $false
foreach ($file in $list) {
    foreach ($line in (Get-Content -LiteralPath $file.FullName -Encoding ASCII)) {
        if ($line -match '^\+\+\+ b/(.+)$') {
            $rel = $Matches[1].Trim()
            if ($rel -ne '/dev/null') { $allFiles[$rel] = $true }
        }
    }
    if ((Invoke-GitQuiet @('-C', $Backend, 'apply', '--reverse', '--check', $file.FullName)) -eq 0) {
        $state[$file.FullName] = 'applied'
    }
    elseif ((Invoke-GitQuiet @('-C', $Backend, 'apply', '--check', $file.FullName)) -eq 0) {
        $state[$file.FullName] = 'new'
    }
    else {
        $state[$file.FullName] = 'conflict'
        $hasConflict = $true
    }
}

if ($hasConflict) {
    if ($Check) {
        foreach ($file in $list) {
            switch ($state[$file.FullName]) {
                'applied'  { Write-Host "[patches] ja aplicado: $($file.Name)" }
                'new'      { Write-Host "[patches] aplicavel (nao aplicado): $($file.Name)" }
                'conflict' { Write-Host "[patches] CONFLITO: $($file.Name) (backend de versao anterior?)" }
            }
        }
        exit 1
    }
    Write-Host '[patches] backend com patches de uma versao anterior; restaurando os arquivos dos patches e aplicando tudo de novo.'
    $filesSorted = @($allFiles.Keys | Sort-Object)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    & git -C $Backend checkout -- @filesSorted *> $null
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
    if ($code -ne 0) { throw 'git checkout dos arquivos dos patches falhou' }
    $applied = 0
    foreach ($file in $list) {
        if ((Invoke-GitQuiet @('-C', $Backend, 'apply', $file.FullName)) -ne 0) {
            throw "Falha ao aplicar $($file.Name) depois de restaurar o backend"
        }
        Write-Host "[patches] aplicado: $($file.Name)"
        $applied++
    }
    Write-Host "[patches] $applied patch(es) aplicado(s) agora."
    exit 0
}

$applied = 0
foreach ($file in $list) {
    if ($state[$file.FullName] -eq 'applied') {
        Write-Host "[patches] ja aplicado: $($file.Name)"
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
exit 0
