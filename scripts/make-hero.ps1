# Gera a arte do painel "herói" do launcher (launcher\art\hero.png, 1080x1268 = 2x de 540x634)
# a partir da arte fornecida pelo autor em launcher\art\hero_source.jpg:
#   - a arte original inteira (293x633, 1:1 lógico) CENTRALIZADA horizontalmente no quadro;
#   - margens laterais escuras e lisas (sem espelho/cópia desfocada da arte e sem texto);
#   - base com gradiente escuro para o bloco de status/ISO/botões sobreposto pelo launcher.
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\make-hero.ps1
param(
    [string]$Source = '',
    [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
if (-not $Source) { $Source = Join-Path $root 'launcher\art\hero_source.jpg' }
if (-not $Out) { $Out = Join-Path $root 'launcher\art\hero.png' }
if (-not (Test-Path -LiteralPath $Source)) { throw "Arte de origem nao encontrada: $Source" }
$outDir = Split-Path -Parent $Out
if (-not (Test-Path -LiteralPath $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }

$W = 1080; $H = 1268            # 2x do painel lógico 540x634
$PosterW = 586; $PosterH = 1268 # 293x633 em 1:1 lógico
$PosterX = 247                  # (1080 - 586) / 2 = 247 (centralizado: 247 px de cada lado)

function New-Canvas([int]$w, [int]$h) {
    $b = New-Object System.Drawing.Bitmap($w, $h, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    return $b
}
function Set-HQ([System.Drawing.Graphics]$g) {
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
}
function Fill-VGrad([System.Drawing.Graphics]$g, [single]$x, [single]$y, [single]$w, [single]$h, $stops) {
    # $stops: lista de pares (posicao 0..1, System.Drawing.Color)
    $rect = New-Object System.Drawing.RectangleF($x, $y, $w, $h)
    $brush = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::Black, [System.Drawing.Color]::Black, [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend($stops.Count)
    $blend.Positions = [single[]]@($stops | ForEach-Object { [single]$_[0] })
    $blend.Colors = [System.Drawing.Color[]]@($stops | ForEach-Object { $_[1] })
    $brush.InterpolationColors = $blend
    $g.FillRectangle($brush, $rect)
    $brush.Dispose()
}
function Fill-HGrad([System.Drawing.Graphics]$g, [single]$x, [single]$y, [single]$w, [single]$h, $stops) {
    $rect = New-Object System.Drawing.RectangleF($x, $y, $w, $h)
    $brush = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::Black, [System.Drawing.Color]::Black, [System.Drawing.Drawing2D.LinearGradientMode]::Horizontal)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend($stops.Count)
    $blend.Positions = [single[]]@($stops | ForEach-Object { [single]$_[0] })
    $blend.Colors = [System.Drawing.Color[]]@($stops | ForEach-Object { $_[1] })
    $brush.InterpolationColors = $blend
    $g.FillRectangle($brush, $rect)
    $brush.Dispose()
}
function C([int]$a, [int]$r, [int]$gr, [int]$b) { return [System.Drawing.Color]::FromArgb($a, $r, $gr, $b) }

$src = [System.Drawing.Image]::FromFile((Resolve-Path -LiteralPath $Source).Path)
$canvas = $null; $g = $null
try {
    $sw = $src.Width; $sh = $src.Height
    $canvas = New-Canvas $W $H
    $g = [System.Drawing.Graphics]::FromImage($canvas)
    Set-HQ $g

    # 1) Fundo das margens: gradiente escuro liso no tom do fundo do launcher (sem espelho da arte).
    Fill-VGrad $g 0 0 $W $H @(@(0.0, (C 255 16 20 27)), @(0.50, (C 255 11 14 19)), @(1.0, (C 255 7 9 13)))
    Fill-HGrad $g 0 0 $PosterX $H @(@(0.0, (C 40 0 0 0)), @(1.0, (C 0 0 0 0)))
    Fill-HGrad $g ($PosterX + $PosterW) 0 $PosterX $H @(@(0.0, (C 0 0 0 0)), @(1.0, (C 40 0 0 0)))

    # 2) Sombras suaves dos dois lados da arte e a arte original centralizada (1:1 lógico).
    Fill-HGrad $g ($PosterX - 48) 0 48 $H @(@(0.0, (C 0 0 0 0)), @(1.0, (C 200 0 0 0)))
    Fill-HGrad $g ($PosterX + $PosterW) 0 48 $H @(@(0.0, (C 200 0 0 0)), @(1.0, (C 0 0 0 0)))
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    $attr.SetWrapMode([System.Drawing.Drawing2D.WrapMode]::TileFlipXY)
    $g.DrawImage($src, (New-Object System.Drawing.Rectangle($PosterX, 0, $PosterW, $PosterH)), 0, 0, $sw, $sh, [System.Drawing.GraphicsUnit]::Pixel, $attr)
    $attr.Dispose()
    # Filetes escuros separando a arte das margens.
    $sep = New-Object System.Drawing.SolidBrush((C 235 4 6 9))
    $g.FillRectangle($sep, ($PosterX - 3), 0, 3, $H)
    $g.FillRectangle($sep, ($PosterX + $PosterW), 0, 3, $H)
    $sep.Dispose()

    # 3) Base escura em degradê (sobre toda a largura): começa suave para preservar o rosto da arte
    #    e escurece de vez a partir de y≈532 lógico, onde fica o bloco de status/ISO/botões.
    Fill-VGrad $g 0 900 $W ($H - 900) @(
        @(0.000, (C 0 5 7 11)),
        @(0.380, (C 75 5 7 11)),
        @(0.451, (C 222 5 7 11)),
        @(0.516, (C 244 5 7 11)),
        @(1.000, (C 254 5 7 11))
    )
    $g.Flush()

    $canvas.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
    Write-Host ("[hero] {0} ({1}x{2}, {3} bytes)" -f $Out, $W, $H, (Get-Item -LiteralPath $Out).Length)
}
finally {
    if ($g) { $g.Dispose() }
    if ($canvas) { $canvas.Dispose() }
    if ($src) { $src.Dispose() }
}
