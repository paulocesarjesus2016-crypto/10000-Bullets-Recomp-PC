# Gera o pack de botoes Xbox do launcher (pack\xbox): arte ORIGINAL desenhada aqui
# (nada e copiado do jogo) que substitui as barras de prompts PS2 (Select/Confirm/Return/Exit)
# e as molduras de janela com o aviso "Cancel" usando os nomes de substituicao de textura do renderizador.
#   - fcaf3eade846e5fd-62b24b5e301ef8b-00001693.png (1024x32): menu do mapa (d-pad Select / A Confirm / Y Return)
#   - 3b924883f4a07781-b13d5882407f0703-00001a93.png (1024x64): BATTLE PREPARATION
#   - d00740ffb787cabb-9793d609d3a94aca-00001e53.png (512x128): janela de dialogo com "Y Cancel" (triangulo na PS2)
#   - f2f58ac52812ef61-c4cbd3889b4a09ee-00001e53.png (512x128): janela de dialogo com "A Cancel" (xis na PS2)
# As texturas originais da PS2 ficam de cabeca para baixo no formato do dump/renderizador,
# entao o desenho e feito "em pe" e gravado invertido na vertical (igual ao dump).
# Uso: powershell -NoProfile -ExecutionPolicy Bypass -File scripts\make-xbox-pack.ps1 [-OutDir <dir>] [-Preview <png>]
param(
    [string]$OutDir = '',
    [string]$Preview = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
if (-not $OutDir) { $OutDir = Join-Path $root 'pack\xbox' }
if (-not (Test-Path -LiteralPath $OutDir)) { New-Item -ItemType Directory -Path $OutDir -Force | Out-Null }

$family = New-Object System.Drawing.FontFamily('Segoe UI')
$style = [System.Drawing.FontStyle]::Bold -bor [System.Drawing.FontStyle]::Italic
$fmt = [System.Drawing.StringFormat]::GenericTypographic.Clone()
$fmt.FormatFlags = $fmt.FormatFlags -bor [System.Drawing.StringFormatFlags]::NoWrap

function Color([int]$a, [int]$r, [int]$gr, [int]$b) { return [System.Drawing.Color]::FromArgb($a, $r, $gr, $b) }

function New-Canvas([int]$w, [int]$h) {
    $script:W = $w; $script:H = $h
    $script:bmp = New-Object System.Drawing.Bitmap($w, $h, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $script:g = [System.Drawing.Graphics]::FromImage($script:bmp)
    $script:g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $script:g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $script:g.Clear([System.Drawing.Color]::FromArgb(0, 0, 0, 0))
}

function Draw-TextPath([System.Drawing.Drawing2D.GraphicsPath]$path, [single]$x, [single]$y, [single]$w, [single]$h, [System.Drawing.Color]$fill, [System.Drawing.Color]$shadow) {
    $b = $path.GetBounds()
    if ($b.Width -le 0 -or $b.Height -le 0) { return }
    $m = New-Object System.Drawing.Drawing2D.Matrix
    $m.Translate(-$b.X, -$b.Y)
    $m.Scale([single]($w / $b.Width), [single]($h / $b.Height), [System.Drawing.Drawing2D.MatrixOrder]::Append)
    $m.Translate($x, $y, [System.Drawing.Drawing2D.MatrixOrder]::Append)
    $path.Transform($m)
    $off = [single][Math]::Max(0.8, $h * 0.09)
    $sh = $path.Clone()
    $sm = New-Object System.Drawing.Drawing2D.Matrix
    $sm.Translate($off, $off)
    $sh.Transform($sm)
    $sb = New-Object System.Drawing.SolidBrush($shadow)
    $script:g.FillPath($sb, $sh); $sb.Dispose(); $sh.Dispose(); $sm.Dispose()
    $wb = New-Object System.Drawing.SolidBrush($fill)
    $script:g.FillPath($wb, $path); $wb.Dispose(); $path.Dispose(); $m.Dispose()
}

function Draw-Label([string]$text, [single]$x, [single]$y, [single]$w, [single]$h) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddString($text, $family, [int]$style, [single]20, (New-Object System.Drawing.PointF(0, 0)), $fmt)
    Draw-TextPath $p $x $y $w $h (Color 255 246 247 250) (Color 215 0 0 0)
}

function Draw-Bumper([string]$label, [single]$cx, [single]$cy, [single]$w, [single]$h) {
    $x = $cx - $w / 2; $y = $cy - $h / 2
    $r = [single]($h * 0.42)
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($x, $y, $r * 2, $r * 2, 180, 90); $p.AddArc($x + $w - $r * 2, $y, $r * 2, $r * 2, 270, 90)
    $p.AddArc($x + $w - $r * 2, $y + $h - $r * 2, $r * 2, $r * 2, 0, 90); $p.AddArc($x, $y + $h - $r * 2, $r * 2, $r * 2, 90, 90)
    $p.CloseFigure()
    $fb = New-Object System.Drawing.SolidBrush((Color 255 52 57 66))
    $script:g.FillPath($fb, $p); $fb.Dispose()
    $pen = New-Object System.Drawing.Pen((Color 255 138 146 160), [single]1.05)
    $script:g.DrawPath($pen, $p); $pen.Dispose(); $p.Dispose()
    $tp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $tp.AddString($label, $family, [int][System.Drawing.FontStyle]::Bold, [single]20, (New-Object System.Drawing.PointF(0, 0)), $fmt)
    Draw-TextPath $tp ($x + $w * 0.16) ($y + $h * 0.2) ($w * 0.68) ($h * 0.6) (Color 255 244 246 250) (Color 190 0 0 0)
}

function Draw-Dpad([single]$cx, [single]$cy, [single]$r) {
    $t = [single]($r * 0.32); $a = [single]($r * 0.94)
    $pts = @(
        (New-Object System.Drawing.PointF(($cx - $t), ($cy - $a))), (New-Object System.Drawing.PointF(($cx + $t), ($cy - $a))),
        (New-Object System.Drawing.PointF(($cx + $t), ($cy - $t))), (New-Object System.Drawing.PointF(($cx + $a), ($cy - $t))),
        (New-Object System.Drawing.PointF(($cx + $a), ($cy + $t))), (New-Object System.Drawing.PointF(($cx + $t), ($cy + $t))),
        (New-Object System.Drawing.PointF(($cx + $t), ($cy + $a))), (New-Object System.Drawing.PointF(($cx - $t), ($cy + $a))),
        (New-Object System.Drawing.PointF(($cx - $t), ($cy + $t))), (New-Object System.Drawing.PointF(($cx - $a), ($cy + $t))),
        (New-Object System.Drawing.PointF(($cx - $a), ($cy - $t))), (New-Object System.Drawing.PointF(($cx - $t), ($cy - $t)))
    )
    $b = New-Object System.Drawing.SolidBrush((Color 255 70 75 86))
    $script:g.FillPolygon($b, $pts); $b.Dispose()
    $pen = New-Object System.Drawing.Pen((Color 255 150 157 170), [single][Math]::Max(1.0, $r * 0.12))
    $pen.LineJoin = [System.Drawing.Drawing2D.LineJoin]::Round
    $script:g.DrawPolygon($pen, $pts); $pen.Dispose()
    $cb = New-Object System.Drawing.SolidBrush((Color 255 34 37 43))
    $cr = [single]($r * 0.3)
    $script:g.FillEllipse($cb, ($cx - $cr), ($cy - $cr), ($cr * 2), ($cr * 2)); $cb.Dispose()
}

function Draw-XboxButton([single]$cx, [single]$cy, [string]$letter, [System.Drawing.Color]$fill, [single]$r) {
    $ring = New-Object System.Drawing.SolidBrush((Color 255 10 12 16))
    $script:g.FillEllipse($ring, ($cx - $r), ($cy - $r), ($r * 2), ($r * 2)); $ring.Dispose()
    $fr = [single]($r * 0.82)
    $fb = New-Object System.Drawing.SolidBrush($fill)
    $script:g.FillEllipse($fb, ($cx - $fr), ($cy - $fr), ($fr * 2), ($fr * 2)); $fb.Dispose()
    $hl = New-Object System.Drawing.SolidBrush((Color 46 255 255 255))
    $script:g.FillEllipse($hl, ($cx - $fr * 0.72), ($cy - $fr * 0.86), ($fr * 1.44), ($fr * 0.68)); $hl.Dispose()
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddString($letter, $family, [int][System.Drawing.FontStyle]::Bold, [single]20, (New-Object System.Drawing.PointF(0, 0)), $fmt)
    $tw = [single]($r * 0.72); $th = [single]($r * 0.98)
    Draw-TextPath $p ($cx - $tw / 2) ($cy - $th / 2 - 0.2) $tw $th (Color 255 255 255 255) (Color 170 0 0 0)
}

# linha dourada + acabamento azul escuro no canto direito (desenhados "em pe": topo da textura)
function Draw-GoldBar([int]$y0) {
    $goldRect = New-Object System.Drawing.RectangleF(4, ($y0 + 0.5), 648, 4.6)
    $gold = New-Object System.Drawing.Drawing2D.LinearGradientBrush($goldRect, (Color 255 150 108 36), (Color 255 130 92 26), [single]0)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend(4)
    $blend.Colors = @((Color 255 100 70 20), (Color 255 210 176 98), (Color 255 218 186 110), (Color 255 150 110 38))
    $blend.Positions = @([single]0.0, [single]0.28, [single]0.62, [single]1.0)
    $gold.InterpolationColors = $blend
    $script:g.FillRectangle($gold, $goldRect); $gold.Dispose()
    $topLine = New-Object System.Drawing.Pen((Color 230 248 222 150), [single]1.0)
    $script:g.DrawLine($topLine, [single]4, [single]($y0 + 0.5), [single]652, [single]($y0 + 0.5)); $topLine.Dispose()
    $tip = @((New-Object System.Drawing.PointF(651, ($y0 + 0.5))), (New-Object System.Drawing.PointF(661, ($y0 + 5.1))), (New-Object System.Drawing.PointF(651, ($y0 + 5.1))))
    $tb = New-Object System.Drawing.SolidBrush((Color 255 150 110 38)); $script:g.FillPolygon($tb, $tip); $tb.Dispose()
    $capH = if ($script:H -ge 64) { 32 } else { $script:H }
    $cap = New-Object System.Drawing.SolidBrush((Color 255 8 22 42))
    $script:g.FillRectangle($cap, 656, $y0, 32, $capH); $cap.Dispose()
    $capEdge = New-Object System.Drawing.SolidBrush((Color 255 22 44 74))
    $script:g.FillRectangle($capEdge, 656, $y0, 2, $capH); $capEdge.Dispose()
}

$greenA = Color 255 54 168 68
$redB = Color 255 210 54 50
$yellowY = Color 255 242 192 42

function Save-Flipped([string]$name) {
    $out = New-Object System.Drawing.Bitmap($script:W, $script:H, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($y = 0; $y -lt $script:H; $y++) {
        $sy = $script:H - 1 - $y
        for ($x = 0; $x -lt $script:W; $x++) {
            $p = $script:bmp.GetPixel($x, $sy)
            if ($p.A -eq 0) { $out.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(0, 0, 0, 0)); continue }
            $a = [int](($p.A * 128 + 127) / 255)
            if ($a -gt 128) { $a = 128 }
            if ($a -le 0) { $out.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(0, 0, 0, 0)) }
            else { $out.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($a, $p.R, $p.G, $p.B)) }
        }
    }
    $path = Join-Path $OutDir $name
    $out.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $out.Dispose()
    Write-Host "[xbox-pack] $path"
}

# =====================================================================================
# Textura 1 (1024x64): BATTLE PREPARATION
# =====================================================================================
New-Canvas 1024 64
Draw-GoldBar 0
# linha 1, y centro 18
Draw-Bumper 'LB' 69 18 18 12
Draw-Bumper 'RB' 90 18 18 12
Draw-Label 'Trocar personagem' 102 12 80 12.5
Draw-Dpad 192 18 9
Draw-Label 'Escolha' 203 12.5 33 12
Draw-XboxButton 244.5 18 'A' $greenA 8.2
Draw-Label 'Confirmar' 255 12.5 45 12
Draw-Bumper 'LB' 818 18 18 12
Draw-Bumper 'RB' 839 18 18 12
Draw-Label 'Trocar personagem' 851 12 80 12.5
Draw-XboxButton 941 18 'Y' $yellowY 8.2
Draw-Label 'Sair' 952 12.5 20 12
# linha 2, y centro 43
Draw-Bumper 'LB' 10 43 18 12
Draw-Bumper 'RB' 32 43 18 12
Draw-Label 'Trocar personagem' 45 38 88 11.5
Draw-Dpad 144 43 9
Draw-Label 'Escolha' 155 38 35 11.5
Draw-XboxButton 200 43 'A' $greenA 8.2
Draw-Label 'Confirmar' 210 38 41 11.5
Draw-XboxButton 261.5 43 'B' $redB 8.2
Draw-Label 'Sair' 272 38 20 11.5

Draw-Dpad 372 43 9
Draw-Label 'Escolha' 382 38 36 11.5
Draw-XboxButton 427 43 'A' $greenA 8.2
Draw-Label 'Confirmar' 437 38 45 11.5

Draw-XboxButton 601 43 'B' $redB 8.2
Draw-Label 'Sair' 611 38 20 11.5

Draw-Dpad 833 43 9
Draw-Label 'Escolha' 843 38 36 11.5
Draw-XboxButton 888 43 'A' $greenA 8.2
Draw-Label 'Confirmar' 898 38 41 11.5
Draw-XboxButton 949 43 'B' $redB 8.2
Draw-Label 'Sair' 959 38 20 11.5

if ($Preview) {
    $pvPath = $Preview
    $pv = New-Object System.Drawing.Bitmap(($script:W * 2), ($script:H * 2 + 24))
    $pg = [System.Drawing.Graphics]::FromImage($pv)
    $pg.Clear([System.Drawing.Color]::FromArgb(255, 16, 26, 44))
    $pg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $pg.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $pg.DrawImage($script:bmp, (New-Object System.Drawing.Rectangle(0, 10, ($script:W * 2), ($script:H * 2))), 0, 0, $script:W, $script:H, [System.Drawing.GraphicsUnit]::Pixel)
    $pg.Dispose(); $pv.Save($pvPath, [System.Drawing.Imaging.ImageFormat]::Png); $pv.Dispose()
}
Save-Flipped '3b924883f4a07781-b13d5882407f0703-00001a93.png'
$script:g.Dispose(); $script:bmp.Dispose()

# =====================================================================================
# Textura 2 (1024x32): menus / mapa
# =====================================================================================
New-Canvas 1024 32
Draw-GoldBar 0
# grupos: [9..179]  [198..364]  [452..574], y centro 19
Draw-Dpad 18 19 9
Draw-Label 'Escolha' 30 12.5 35 13
Draw-XboxButton 74 19 'A' $greenA 8.2
Draw-Label 'Confirmar' 85 12.5 44 13
Draw-XboxButton 138 19 'Y' $yellowY 8.2
Draw-Label 'Voltar' 148 12.5 30 13

Draw-Dpad 207 19 9
Draw-Label 'Escolha' 219 12.5 35 13
Draw-XboxButton 263 19 'A' $greenA 8.2
Draw-Label 'Confirmar' 274 12.5 44 13
Draw-XboxButton 327 19 'Y' $yellowY 8.2
Draw-Label 'Sair' 337 12.5 21 13

Draw-Dpad 461 19 9
Draw-Label 'Escolha' 473 12.5 35 13
Draw-XboxButton 517 19 'A' $greenA 8.2
Draw-Label 'Confirmar' 528 12.5 46 13

if ($Preview) {
    $pv = New-Object System.Drawing.Bitmap(($script:W * 2), ($script:H * 2 + 16))
    $pg = [System.Drawing.Graphics]::FromImage($pv)
    $pg.Clear([System.Drawing.Color]::FromArgb(255, 16, 26, 44))
    $pg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $pg.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $pg.DrawImage($script:bmp, (New-Object System.Drawing.Rectangle(0, 8, ($script:W * 2), ($script:H * 2))), 0, 0, $script:W, $script:H, [System.Drawing.GraphicsUnit]::Pixel)
    $pg.Dispose(); $pv2 = Join-Path (Split-Path -Parent $Preview) ((Split-Path -Leaf $Preview) -replace '\.png$', '_32.png'); $pv.Save($pv2, [System.Drawing.Imaging.ImageFormat]::Png); $pv.Dispose()
}
Save-Flipped 'fcaf3eade846e5fd-62b24b5e301ef8b-00001693.png'
$script:g.Dispose(); $script:bmp.Dispose()

# =====================================================================================
# Texturas 3 e 4 (512x128): molduras de janela dos dialogos com o aviso "Cancel"
# (a mesma textura traz a moldura, a barra de selecao azul e o aviso Cancel no rodape)
# =====================================================================================
function Draw-GoldBand([single]$y, [single]$h) {
    $rect = New-Object System.Drawing.RectangleF(0, $y, 496, $h)
    $br = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, (Color 255 140 100 32), (Color 255 122 86 24), [single]0)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend(5)
    $blend.Colors = @((Color 255 96 66 18), (Color 255 214 180 100), (Color 255 246 214 150), (Color 255 220 186 108), (Color 255 140 102 34))
    $blend.Positions = @([single]0.0, [single]0.16, [single]0.5, [single]0.84, [single]1.0)
    $br.InterpolationColors = $blend
    $script:g.FillRectangle($br, $rect); $br.Dispose()
    $hi = New-Object System.Drawing.Pen((Color 235 252 232 176), [single]1.0)
    $script:g.DrawLine($hi, [single]0, [single]($y + 0.5), [single]496, [single]($y + 0.5)); $hi.Dispose()
    $lo = New-Object System.Drawing.Pen((Color 255 104 42 14), [single]1.0)
    $script:g.DrawLine($lo, [single]0, [single]($y + $h - 0.5), [single]496, [single]($y + $h - 0.5)); $lo.Dispose()
}

function Draw-SelectionBar([single]$x, [single]$y, [single]$w, [single]$h) {
    $rect = New-Object System.Drawing.RectangleF($x, $y, $w, $h)
    $br = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, (Color 0 56 140 248), (Color 0 56 140 248), [single]0)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend(9)
    $blend.Colors = @((Color 0 56 140 248), (Color 70 56 140 248), (Color 150 56 140 248), (Color 226 56 140 248), (Color 250 96 168 252), (Color 226 56 140 248), (Color 150 56 140 248), (Color 70 56 140 248), (Color 0 56 140 248))
    $blend.Positions = @([single]0.0, [single]0.09, [single]0.2, [single]0.34, [single]0.5, [single]0.66, [single]0.8, [single]0.91, [single]1.0)
    $br.InterpolationColors = $blend
    $script:g.FillRectangle($br, $rect); $br.Dispose()
    $top = New-Object System.Drawing.RectangleF($x, $y, $w, 3)
    $tb = New-Object System.Drawing.Drawing2D.LinearGradientBrush($top, (Color 0 255 255 255), (Color 0 255 255 255), [single]0)
    $tbl = New-Object System.Drawing.Drawing2D.ColorBlend(5)
    $tbl.Colors = @((Color 0 255 255 255), (Color 40 255 255 255), (Color 96 255 255 255), (Color 40 255 255 255), (Color 0 255 255 255))
    $tbl.Positions = @([single]0.0, [single]0.2, [single]0.5, [single]0.8, [single]1.0)
    $tb.InterpolationColors = $tbl
    $script:g.FillRectangle($tb, $top); $tb.Dispose()
}

function Draw-WindowAtlas([string]$letter, [System.Drawing.Color]$buttonColor) {
    New-Canvas 512 128
    # fundo azul-escuro translucido da janela (mesma area da textura original)
    $inner = New-Object System.Drawing.RectangleF(4, 8, 487, 80)
    $ib = New-Object System.Drawing.Drawing2D.LinearGradientBrush($inner, (Color 192 20 32 58), (Color 192 8 15 32), [single]90)
    $script:g.FillRectangle($ib, $inner); $ib.Dispose()
    # faixas douradas duplas (topo em y=0..7, base em y=88..95)
    Draw-GoldBand 0 4
    Draw-GoldBand 5 3
    Draw-GoldBand 88 3
    Draw-GoldBand 92 4
    # laterais da moldura
    $lrect = New-Object System.Drawing.RectangleF(0, 8, 5, 80)
    $lb = New-Object System.Drawing.Drawing2D.LinearGradientBrush($lrect, (Color 254 58 64 76), (Color 254 12 20 34), [single]0)
    $script:g.FillRectangle($lb, $lrect); $lb.Dispose()
    $rb = New-Object System.Drawing.SolidBrush((Color 254 6 9 16)); $script:g.FillRectangle($rb, [single]491, [single]8, [single]4, [single]80); $rb.Dispose()
    $blk = New-Object System.Drawing.SolidBrush((Color 254 0 0 0)); $script:g.FillRectangle($blk, [single]495, [single]0, [single]1, [single]96); $blk.Dispose()
    # barra de selecao azul (x=12..211, y=100..123)
    Draw-SelectionBar 12 100 200 24
    # aviso "Cancel" com o botao Xbox correspondente (Y = triangulo; A = xis)
    Draw-XboxButton 239.5 112 $letter $buttonColor 10.4
    Draw-Label 'Cancelar' 258 104.4 56 15
}

# Textura 3 (512x128): janela com Cancel do triangulo (PS2) -> botao Y
Draw-WindowAtlas 'Y' $yellowY
if ($Preview) {
    $pv = New-Object System.Drawing.Bitmap(($script:W * 2), ($script:H * 2 + 16))
    $pg = [System.Drawing.Graphics]::FromImage($pv)
    $pg.Clear([System.Drawing.Color]::FromArgb(255, 16, 26, 44))
    $pg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $pg.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $pg.DrawImage($script:bmp, (New-Object System.Drawing.Rectangle(0, 8, ($script:W * 2), ($script:H * 2))), 0, 0, $script:W, $script:H, [System.Drawing.GraphicsUnit]::Pixel)
    $pg.Dispose(); $pv3 = Join-Path (Split-Path -Parent $Preview) ((Split-Path -Leaf $Preview) -replace '\.png$', '_winY.png'); $pv.Save($pv3, [System.Drawing.Imaging.ImageFormat]::Png); $pv.Dispose()
}
Save-Flipped 'd00740ffb787cabb-9793d609d3a94aca-00001e53.png'
$script:g.Dispose(); $script:bmp.Dispose()

# Textura 4 (512x128): janela com Cancel do xis (PS2) -> botao A
Draw-WindowAtlas 'A' $greenA
Save-Flipped 'f2f58ac52812ef61-c4cbd3889b4a09ee-00001e53.png'
$script:g.Dispose(); $script:bmp.Dispose()
