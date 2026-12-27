# Gera launcher\app.ico (alvo de mira: quadrado escuro, anel vermelho e ponto branco).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\make-icon.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'launcher\app.ico'

$size = 64
$bmp = New-Object System.Drawing.Bitmap($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.Clear([System.Drawing.Color]::Transparent)

function New-RoundedRectPath([single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}

$bg = New-RoundedRectPath 2 2 60 60 12
$bgBrush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 17, 24, 39))
$g.FillPath($bgBrush, $bg)
$borderPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 185, 28, 28), 2.5)
$g.DrawPath($borderPen, $bg)

$red = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 220, 38, 38))
$white = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::White)
$ringPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 239, 68, 68), 3.5)
$tickPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 248, 250, 252), 3.0)
$tickPen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
$tickPen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round

$g.DrawEllipse($ringPen, 17, 17, 30, 30)
$g.FillEllipse($red, 27, 27, 10, 10)
$g.DrawLine($tickPen, 32, 7, 32, 15)
$g.DrawLine($tickPen, 32, 49, 32, 57)
$g.DrawLine($tickPen, 7, 32, 15, 32)
$g.DrawLine($tickPen, 49, 32, 57, 32)

$g.Dispose()
$hicon = $bmp.GetHicon()
$icon = [System.Drawing.Icon]::FromHandle($hicon)
$fs = [System.IO.File]::Create($out)
try { $icon.Save($fs) } finally { $fs.Dispose() }
$icon.Dispose()
$bmp.Dispose()
Write-Host "[icon] gerado: $out ($((Get-Item -LiteralPath $out).Length) bytes)"
