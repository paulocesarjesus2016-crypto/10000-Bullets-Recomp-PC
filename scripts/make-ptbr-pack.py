#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera o pack de traducao pt-BR do BulletsRecomp (pack/ptbr).

Toda a arte e ORIGINAL, desenhada aqui (nada e copiado do jogo): banners de
tutorial, atlas do HUD, menus do hub, rotulos de capitulo/destino, prompts e
avisos.  Os PNGs usam os mesmos nomes dos dumps de textura do renderizador
(PS2_TEX_PACK) e o mesmo tamanho/orientacao (os dumps de UI saem de cabeca
para baixo, entao o desenho e salvo invertido na vertical).

Uso:  python scripts/make-ptbr-pack.py [-OutDir <pasta>] [-Preview <pasta>]
Requer Pillow e as fontes do Windows (Segoe UI, Times New Roman, Palatino,
Constantia, Georgia).
"""
import argparse
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT_DIR = os.path.join(os.environ.get('WINDIR', r'C:\Windows'), 'Fonts')

# ---------------------------------------------------------------------------
# utilitarios
# ---------------------------------------------------------------------------
def font_path(name):
    p = os.path.join(FONT_DIR, name)
    if not os.path.exists(p):
        raise SystemExit('fonte ausente: ' + p)
    return p


def rgba(r, g, b, a=127):
    return (r, g, b, a)


GOLD3 = [(225, 198, 162, 127), (109, 91, 55, 127), (78, 57, 28, 127)]
GOLD_ACCENT = (205, 173, 98, 127)
DARK_OUTLINE = (28, 24, 20, 127)
BANNER_BG = (17, 19, 26, 107)
BANNER_CLEAR = (22, 26, 34, 0)
WHITE_TXT = (246, 246, 240, 127)


def blank(w, h, fill=(22, 26, 34, 0)):
    return Image.new('RGBA', (w, h), fill)


def paste(dst, src, x, y):
    """alpha-composite src no dst (ambos RGBA) na posicao (x, y) (aceita negativos)."""
    x = int(round(x))
    y = int(round(y))
    region = dst.crop((x, y, x + src.width, y + src.height))
    # fora dos limites: recorta
    sx0 = max(0, -x)
    sy0 = max(0, -y)
    sx1 = min(src.width, dst.width - x)
    sy1 = min(src.height, dst.height - y)
    if sx1 <= sx0 or sy1 <= sy0:
        return
    s = src.crop((sx0, sy0, sx1, sy1))
    d = dst.crop((x + sx0, y + sy0, x + sx1, y + sy1))
    dst.paste(Image.alpha_composite(d, s), (x + sx0, y + sy0))


def make_text(text, font_name, size, fill=(255, 255, 255, 255), stroke=0.0,
              stroke_fill=(0, 0, 0, 255), grad=None, shadow=None, ss=4):
    """Renderiza texto RGBA (fundo transparente) recortado no conteudo.

    grad=(cor_topo, cor_base) preenche com gradiente vertical (RGB ou RGBA).
    shadow=(dx, dy, blur, cor) desenha sombra/brilho atras (em px finais).
    """
    f = ImageFont.truetype(font_path(font_name), max(2, int(round(size * ss))))
    sw = int(round(stroke * ss))
    pad = 18 * ss
    tmp = ImageDraw.Draw(Image.new('RGBA', (4, 4)))
    bb = tmp.textbbox((0, 0), text, font=f, stroke_width=sw)
    W = bb[2] - bb[0] + pad * 2 + sw * 2
    H = bb[3] - bb[1] + pad * 2 + sw * 2
    ox = pad + sw - bb[0]
    oy = pad + sw - bb[1]
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))

    def norm(c):
        return tuple(c) if len(c) == 4 else (c[0], c[1], c[2], 255)

    if sw > 0:
        ms = Image.new('L', (W, H), 0)
        ImageDraw.Draw(ms).text((ox, oy), text, font=f, fill=255, stroke_width=sw, stroke_fill=255)
        if shadow:
            dx, dy, blur, scol = shadow
            m2 = ms.filter(ImageFilter.GaussianBlur(blur * ss)) if blur > 0 else ms
            layer = Image.new('RGBA', (W, H), (0, 0, 0, 0))
            col = Image.new('RGBA', (W, H), norm(scol))
            layer.paste(col, (int(round(dx * ss)), int(round(dy * ss))), m2)
            out = Image.alpha_composite(out, layer)
        sc = Image.new('RGBA', (W, H), norm(stroke_fill))
        out.paste(sc, (0, 0), ms)
    elif shadow:
        m = Image.new('L', (W, H), 0)
        ImageDraw.Draw(m).text((ox, oy), text, font=f, fill=255)
        dx, dy, blur, scol = shadow
        m2 = m.filter(ImageFilter.GaussianBlur(blur * ss)) if blur > 0 else m
        layer = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        col = Image.new('RGBA', (W, H), norm(scol))
        layer.paste(col, (int(round(dx * ss)), int(round(dy * ss))), m2)
        out = Image.alpha_composite(out, layer)

    m = Image.new('L', (W, H), 0)
    ImageDraw.Draw(m).text((ox, oy), text, font=f, fill=255)
    if grad:
        top, bot = norm(grad[0]), norm(grad[1])
        y0 = oy + bb[1]
        y1 = oy + bb[3]
        strip = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        px = strip.load()
        for y in range(H):
            t = 0.0 if y1 <= y0 else max(0.0, min(1.0, (y - y0) / float(y1 - y0)))
            c = tuple(int(round(top[k] + (bot[k] - top[k]) * t)) for k in range(4))
            for x in range(W):
                px[x, y] = c
        out.paste(strip, (0, 0), m)
    else:
        out.paste(Image.new('RGBA', (W, H), norm(fill)), (0, 0), m)
    box = out.getbbox()
    if box:
        out = out.crop(box)
    w1 = max(1, int(round(out.width / float(ss))))
    h1 = max(1, int(round(out.height / float(ss))))
    out = out.resize((w1, h1), Image.LANCZOS)
    if out.getbbox():
        out = out.crop(out.getbbox())
    return out


def fit(sp, max_w=None, max_h=None):
    """Reduz (mantendo proporcao) para caber em max_w x max_h."""
    sc = 1.0
    if max_w and sp.width > max_w:
        sc = min(sc, max_w / float(sp.width))
    if max_h and sp.height > max_h:
        sc = min(sc, max_h / float(sp.height))
    if sc < 0.999:
        nw = max(1, int(round(sp.width * sc)))
        nh = max(1, int(round(sp.height * sc)))
        sp = sp.resize((nw, nh), Image.LANCZOS)
    return sp


def fit_stretch(sp, w, h):
    return sp.resize((max(1, int(round(w))), max(1, int(round(h)))), Image.LANCZOS)


def save_ui(img, out_dir, name):
    """Salva como nos dumps de UI: de cabeca para baixo (flip vertical)."""
    img.transpose(Image.FLIP_TOP_BOTTOM).save(os.path.join(out_dir, name))


def gold_hline(d, x0, x1, y):
    for i, c in enumerate(GOLD3):
        d.line([(x0, y + i), (x1, y + i)], fill=c)


def gold_poly(img, pts, y):
    """linha dourada de 3 px em poligono (para faixas inclinadas)."""
    for i, c in enumerate(GOLD3):
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).polygon([(x, yy + y + i) for (x, yy) in pts], fill=c)
        img.alpha_composite(layer)


# ---------------------------------------------------------------------------
# banners de tutorial (512 x 256, salvos invertidos)
# ---------------------------------------------------------------------------
def banner_base(vb):
    """Painel base (fundo + linhas douradas + tiras de overflow) em espaco de atlas.

    vb = linha do atlas da borda dourada inferior do painel principal:
      120 (1 linha), 134 (3-4 linhas), 150 (2 linhas + icone).
    A tela mapeia a coluna esquerda (0..511) 1:1 em u e v esticado 1.1375 px/linha,
    com a borda inferior sempre em y~500; as tiras A/B/C (linhas 192..255) sao as
    tres faixas de 72 px da coluna direita (x 512..639).
    """
    img = blank(512, 256, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # painel principal: linhas 0..vb+2
    d.rectangle([0, 0, 511, vb + 2], fill=BANNER_BG)
    gold_hline(d, 0, 511, 0)                 # borda superior
    gold_hline(d, 338, 511, 5)               # linha interna (lado direito)
    gold_hline(d, 0, 301, vb - 6)            # acento inferior esquerdo
    gold_hline(d, 0, 511, vb)                # borda inferior
    # tira A (col 0..127, linhas 192..255): topo da coluna direita
    d.rectangle([0, 192, 127, 255], fill=BANNER_BG)
    gold_hline(d, 0, 127, 192)
    gold_hline(d, 0, 127, 197)
    # tira B (col 152..287, linhas 188..255): faixa do meio
    d.rectangle([152, 188, 287, 255], fill=BANNER_BG)
    if vb < 128:
        gold_hline(d, 152, 287, 248)
        d.rectangle([152, 251, 287, 255], fill=BANNER_CLEAR)
    # tira C (col 312..447): faixa de baixo (so existe com vb >= 134)
    if vb >= 134:
        r = vb + 64
        d.rectangle([312, 188, 447, r - 1], fill=BANNER_BG)
        gold_hline(d, 312, 447, r)
        d.rectangle([312, r + 3, 447, 255], fill=BANNER_CLEAR)
    return img


def banner_text(img, lines, area, pitch, font_name='pala.ttf', size=21.5,
                color=WHITE_TXT, max_w=386, x=114):
    """Desenha linhas centradas verticalmente na area (vatlas) com pitch dado."""
    # tamanho unico: reduz ate todas as linhas caberem em max_w
    sz = size
    while sz > 12:
        sps = [make_text(t, font_name, sz, fill=color, ss=4) for t in lines]
        if max(sp.width for sp in sps) <= max_w:
            break
        sz -= 0.5
    lh = max(sp.height for sp in sps)
    n = len(lines)
    block_h = (n - 1) * pitch + lh
    cy = (area[0] + area[1]) / 2.0
    top = cy - block_h / 2.0
    for i, sp in enumerate(sps):
        paste(img, sp, x, top + i * pitch)


def draw_dpad_icon(img, cx=56, cy=80, arm=28, thick=18):
    """Direcional (cruz) proprio: contorno vermelho, interior cinza, baixo claro."""
    def cross_layer(c, grow):
        a = arm + grow
        t = thick + grow
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).polygon([
            (cx - t, cy - a), (cx + t, cy - a), (cx + t, cy - t), (cx + a, cy - t),
            (cx + a, cy + t), (cx + t, cy + t), (cx + t, cy + a), (cx - t, cy + a),
            (cx - t, cy + t), (cx - a, cy + t), (cx - a, cy - t), (cx - t, cy - t)],
            fill=c)
        return layer
    img.alpha_composite(cross_layer((150, 22, 20, 127), 3))
    img.alpha_composite(cross_layer((112, 112, 118, 127), 0))
    # braco de baixo destacado (direcional para baixo)
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).rectangle([cx - thick + 2, cy + thick - 1, cx + thick - 2, cy + arm - 2], fill=(228, 228, 230, 127))
    img.alpha_composite(layer)


def draw_arrow_icon(img, x0=34, y0=20, x1=80, y1=40):
    """Seta/simbolo triangular apontando para a direita (vermelho com nucleo claro)."""
    cy = (y0 + y1) / 2.0
    for grow, col in ((3, (150, 22, 20, 127)), (0, (176, 176, 182, 127))):
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).polygon([(x0, y0 - grow), (x0, y1 + grow), (x1 + grow * 2, cy)], fill=col)
        img.alpha_composite(layer)


def draw_left_stick_icon(img, cx=56, cy=54):
    """Icone do analogico esquerdo: anel vermelho com 'ESQ' e base."""
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    # base (haste) abaixo do anel
    d.rounded_rectangle([cx - 16, cy + 20, cx + 16, cy + 44], radius=9, outline=(160, 24, 20, 127), width=3)
    # anel
    d.ellipse([cx - 33, cy - 23, cx + 33, cy + 23], fill=(26, 22, 28, 127), outline=(176, 26, 22, 127), width=4)
    img.alpha_composite(layer)
    t = make_text('ESQ', 'georgiab.ttf', 21, fill=(236, 232, 228, 127), ss=4)
    t = fit(t, max_w=52, max_h=18)
    paste(img, t, cx - t.width / 2.0, cy - t.height / 2.0)


def make_banners(out_dir):
    specs = [
        # nome, vb, area, pitch, linhas
        ('6b37b9b51bb63b9b-bc3ac04702ed1ce0-00002253.png', 120, (8, 118), 26,
         ['Pressione o botão de ataque', 'para dar um ataque normal.']),
        ('2429bef557797f0-ecb672a5dbc6c2ac-00002253.png', 150, (10, 142), 28,
         ['Se as balas acabarem, pare de atirar',
          'ou pressione START e BAIXO no',
          'direcional para recarregar.']),
        ('220c5403fdc8b672-f38d8bf97db77a67-00002253.png', 134, (12, 122), 26,
         ['Pressione o botão de pulo para pular.',
          'É possível atirar durante o pulo, uma',
          'ótima forma de desviar enquanto ataca.']),
        ('7f85b9d2cb06326b-a4e9fd07347657a7-00002253.png', 120, (8, 118), 26,
         ['O movimento é controlado', 'pelo analógico esquerdo.']),
        ('56aaf70ea6228032-f1b4b4b8be8bfda6-00002253.png', 120, (8, 118), 26,
         ['Pressione o botão de mira', 'para travar em um inimigo.']),
        ('d152087a7febea2a-c6116bd8dc435dc4-00002253.png', 120, (8, 118), 26,
         ['Pressione o botão de troca', 'para travar em outro inimigo.']),
        ('5a85db2dcda6129b-677686df70b85e2d-00002253.png', 134, (16, 120), 24,
         ['Quando um inimigo estiver travado,',
          'uma marca de alvo aparece na frente',
          'dele. Quanto mais estreita a marca,',
          'mais preciso será o tiro.']),
        ('dbdcd99b4f286864-70557a635c72d404-00002253.png', 134, (14, 122), 25,
         ['Com a mira travada no alvo, espere a',
          'marca ficar vermelha e atire. Isso dá',
          'um "Tiro Crítico" quase fatal',
          'contra o inimigo.']),
        ('a708d904bbdb8c60-2dcea72be1be0f3c-00002253.png', 120, (8, 118), 26,
         ['O marcador no radar indica', 'onde estão os inimigos.']),
    ]
    for name, vb, area, pitch, lines in specs:
        img = banner_base(vb)
        if name.startswith('2429bef5'):
            draw_arrow_icon(img)
            draw_dpad_icon(img)
        if name.startswith('7f85b9d2'):
            draw_left_stick_icon(img)
        banner_text(img, lines, area, pitch)
        save_ui(img, out_dir, name)


# ---------------------------------------------------------------------------
# HUD: atlas de abreviacoes/icones (128 x 256, salvo invertido)
# ---------------------------------------------------------------------------
def hud_label(text, w, h, font='arialbd.ttf'):
    """Texto de HUD: dourado com contorno escuro, comprimido para caber em w x h."""
    sp = make_text(text, font, 15, fill=GOLD_ACCENT, stroke=1.1, stroke_fill=DARK_OUTLINE, ss=5)
    return fit_stretch(sp, min(sp.width, w), h) if sp.width <= w else fit_stretch(sp, w, h)


def make_hud(out_dir):
    img = blank(128, 256, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # ---- linha 0..11: glifos de botoes ----
    def glyph_center(cx, cy, r=5.2):
        return cx, cy
    # triangulo verde
    d.polygon([(5, 3), (1, 10), (10, 10)], fill=(70, 170, 90, 127))
    # circulo vermelho
    d.ellipse([13, 2, 23, 11], outline=(220, 80, 80, 127), width=2)
    # X azul
    d.line([(25, 2), (34, 10)], fill=(90, 130, 220, 127), width=2)
    d.line([(34, 2), (25, 10)], fill=(90, 130, 220, 127), width=2)
    # quadrado rosa
    d.rectangle([38, 2, 46, 10], outline=(220, 130, 200, 127), width=2)
    for lbl, xc in (('L1', 53), ('L2', 65), ('R1', 77), ('R2', 89)):
        t = make_text(lbl, 'arialbd.ttf', 10, fill=(205, 205, 210, 127), stroke=0.6, stroke_fill=(25, 25, 28, 127), ss=5)
        t = fit(t, max_w=11.2, max_h=10)
        paste(img, t, xc - t.width / 2.0, 6.5 - t.height / 2.0)
    # mira (crosshair) amarela
    d.ellipse([99, 1, 111, 11], outline=(200, 170, 90, 127), width=1)
    d.ellipse([103, 4, 107, 8], outline=(200, 170, 90, 127), width=1)
    d.line([(105, 0), (105, 12)], fill=(200, 170, 90, 127))
    d.line([(97, 6), (113, 6)], fill=(200, 170, 90, 127))
    # pequeno cristal vermelho (canto direito)
    d.polygon([(122, 1), (126, 3), (125, 6), (122, 5)], fill=(190, 60, 40, 127))

    # ---- linha 13..22: icones de categoria ----
    tan = (196, 166, 98, 127)
    # 1) setas circulares (esquiva)
    d.arc([4, 14, 19, 23], 200, 360, fill=tan, width=2)
    d.arc([4, 13, 19, 22], 20, 180, fill=tan, width=2)
    d.polygon([(17, 13), (21, 16), (17, 17)], fill=tan)
    d.polygon([(6, 23), (2, 20), (6, 19)], fill=tan)
    # 2) bota (passo)
    d.rectangle([30, 14, 35, 21], fill=tan)
    d.polygon([(35, 18), (43, 20), (43, 22), (30, 22), (30, 18)], fill=tan)
    # 3) pegada
    d.ellipse([53, 16, 59, 22], fill=tan)
    for (dx, dy) in ((54, 14), (57, 13), (60, 14), (62, 16)):
        d.ellipse([dx, dy, dx + 2, dy + 2], fill=tan)
    # 4) olho/alvo
    d.arc([75, 13, 92, 23], 180, 360, fill=tan, width=2)
    d.arc([75, 13, 92, 23], 0, 180, fill=tan, width=1)
    d.ellipse([81, 16, 86, 20], fill=tan)
    # 5) barreira/escudo
    d.rectangle([99, 15, 103, 22], fill=tan)
    d.rectangle([106, 15, 116, 22], fill=tan)
    d.line([(103, 16), (106, 16)], fill=tan)
    d.line([(103, 21), (106, 21)], fill=tan)

    # ---- abreviacoes: 2 colunas, passo 12 px a partir da linha 24 ----
    left = ['ESQUIVA', 'PASSO LAT', 'CEGAR', 'DESORDEM', 'GUIADO', 'FLAUTA', 'FÚRIA',
            'GRANADA', 'FACA', 'ESCUDO', 'MORTE', 'PERFEITO', 'ENERGIA']
    right = ['BALA1', 'BALA2', 'BALA3', 'ESCALAR', 'DRAGÃO', 'CHUTE', 'KUNGFU', 'ESCOPETA', 'PULO']
    for i, t in enumerate(left):
        y = 24 + i * 12
        sp = make_text(t, 'arialbd.ttf', 13.5, fill=GOLD_ACCENT, stroke=1.0, stroke_fill=DARK_OUTLINE, ss=5)
        if sp.height > 11:
            sp = fit(sp, max_w=58, max_h=11)
        if sp.width > 58:
            sp = fit_stretch(sp, 58, sp.height)
        paste(img, sp, 32 - sp.width / 2.0, y + 6 - sp.height / 2.0)
    for i, t in enumerate(right):
        y = 24 + i * 12
        sp = make_text(t, 'arialbd.ttf', 13.5, fill=GOLD_ACCENT, stroke=1.0, stroke_fill=DARK_OUTLINE, ss=5)
        if sp.height > 11:
            sp = fit(sp, max_w=58, max_h=11)
        if sp.width > 58:
            sp = fit_stretch(sp, 58, sp.height)
        paste(img, sp, 96.5 - sp.width / 2.0, y + 6 - sp.height / 2.0)
    # sublinhado vermelho (selecao)
    d.rectangle([69, 137, 112, 139], fill=(168, 46, 34, 127))
    # VAGA 1/2/3
    for i in range(3):
        y = 209 + i * 16
        sp = make_text('VAGA %d' % (i + 1), 'arialbd.ttf', 15, fill=(196, 196, 204, 127), stroke=1.1,
                       stroke_fill=(28, 28, 32, 127), ss=5)
        sp = fit(sp, max_w=48, max_h=13)
        paste(img, sp, 31 - sp.width / 2.0, y + 6.5 - sp.height / 2.0)
    save_ui(img, out_dir, 'b4c77967c117375c-dae2c2fb282167a-000021d3.png')


# ---------------------------------------------------------------------------
# 139aeb32: icones PUSH / botoes (256 x 256)
# ---------------------------------------------------------------------------
def make_icons(out_dir):
    img = blank(256, 256, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # "Personagens inimigos" + linha dourada + seta + X azul
    t = make_text('Personagens inimigos', 'constan.ttf', 20, fill=(228, 228, 224, 120), stroke=1.2,
                  stroke_fill=(20, 22, 32, 120), ss=4)
    t = fit(t, max_w=150, max_h=21)
    paste(img, t, 1, 10 - t.height / 2.0)
    gold_hline(d, 0, 150, 29)
    # seta vermelha
    for grow, col in ((2, (140, 20, 18, 127)), (0, (208, 40, 34, 127))):
        d.polygon([(164, 6 - grow + 2), (164, 24 + grow), (187 + grow * 2, 15)], fill=col)
    d.polygon([(178, 15), (166, 15), (170, 11)], fill=(245, 200, 190, 127))
    # X azul em circulo escuro
    d.ellipse([196, 5, 218, 27], fill=(22, 22, 26, 127), outline=(90, 96, 110, 127), width=1)
    d.line([(202, 11), (212, 21)], fill=(80, 120, 214, 127), width=3)
    d.line([(212, 11), (202, 21)], fill=(80, 120, 214, 127), width=3)
    # APERTE! (no lugar de PUSH!)
    t = make_text('APERTE!', 'arialbi.ttf', 24, fill=(226, 232, 250, 127), stroke=1.6,
                  stroke_fill=(74, 84, 132, 127), shadow=(0, 0, 2.2, (110, 130, 210, 160)), ss=5)
    t = fit_stretch(t, 77, 21) if t.width > 77 else fit(t, max_h=21)
    paste(img, t, 8, 51.5 - t.height / 2.0)
    # caixas L1 L2 R1 R2
    for i, lbl in enumerate(('L1', 'L2', 'R1', 'R2')):
        y0 = 65 + i * 46
        y1 = y0 + 43
        d.rounded_rectangle([1, y0, 80, y1], radius=8, fill=(18, 18, 22, 127), outline=(208, 24, 22, 127), width=4)
        sp = make_text(lbl, 'georgiab.ttf', 34, fill=(198, 198, 202, 127), stroke=1.6, stroke_fill=(14, 14, 16, 127), ss=5)
        sp = fit(sp, max_w=58, max_h=33)
        paste(img, sp, 40.5 - sp.width / 2.0, (y0 + y1) / 2.0 - sp.height / 2.0)
    # botoes circulares: X, quadrado, triangulo, circulo
    def circle_btn(cx, cy, symbol, col):
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        dd = ImageDraw.Draw(layer)
        dd.ellipse([cx - 32, cy - 32, cx + 32, cy + 32], fill=(18, 18, 22, 120), outline=(196, 26, 24, 127), width=4)
        img.alpha_composite(layer)
        if symbol == 'x':
            for (x0, y0, x1, y1) in ((cx - 11, cy - 11, cx + 11, cy + 11), (cx + 11, cy - 11, cx - 11, cy + 11)):
                d.line([(x0, y0), (x1, y1)], fill=col, width=6)
        elif symbol == 'sq':
            d.rectangle([cx - 13, cy - 13, cx + 13, cy + 13], outline=col, width=5)
        elif symbol == 'tri':
            d.polygon([(cx, cy - 15), (cx - 16, cy + 13), (cx + 16, cy + 13)], outline=col, width=5)
            # contorno mais grosso
            d.line([(cx, cy - 15), (cx - 16, cy + 13)], fill=col, width=5)
            d.line([(cx, cy - 15), (cx + 16, cy + 13)], fill=col, width=5)
            d.line([(cx - 16, cy + 13), (cx + 16, cy + 13)], fill=col, width=5)
        elif symbol == 'ci':
            d.ellipse([cx - 14, cy - 14, cx + 14, cy + 14], outline=col, width=5)

    circle_btn(118, 97, 'x', (92, 124, 214, 127))
    circle_btn(185, 97, 'sq', (206, 120, 186, 127))
    circle_btn(118, 165, 'tri', (96, 176, 116, 127))
    circle_btn(185, 165, 'ci', (206, 96, 110, 127))
    save_ui(img, out_dir, '139aeb3286bd96a4-2ff58feea9883cd9-00002213.png')


# ---------------------------------------------------------------------------
# menus / rotulos
# ---------------------------------------------------------------------------
def make_menu_labels(out_dir):
    """16ae1996 (128x128): MOVE / SKILL EDIT / SAVE / LOAD."""
    img = blank(128, 128, BANNER_CLEAR)
    rows = [(6, 23, 'MOVER'), (38, 55, 'EDITAR HABIL.'), (70, 87, 'SALVAR'), (102, 119, 'CARREGAR')]
    for y0, y1, text in rows:
        h = y1 - y0 + 1
        sp = make_text(text, 'timesbi.ttf', 22, stroke=1.25, stroke_fill=(0, 0, 0, 127),
                       grad=((238, 238, 240, 127), (128, 128, 134, 127)), shadow=(1.3, 1.4, 0, (0, 0, 0, 150)), ss=4)
        sp = fit(sp, max_w=117, max_h=18.5)
        paste(img, sp, 4, y0 + (h - sp.height) / 2.0)
    save_ui(img, out_dir, '16ae199619d96c10-4e7ea0535353c385-00001dd4.png')


def make_help_lines(out_dir):
    """14a76de9 (512x128): textos de ajuda da barra inferior do hub."""
    img = blank(512, 128, BANNER_CLEAR)
    lines = [(11.5, 'Escolha o destino.'), (37, 'Configure as habilidades.'), (61, 'Salvar jogo.'),
             (85, 'Carregar jogo.'), (107.5, 'Escolha o destino.')]
    for cy, text in lines:
        sp = make_text(text, 'pala.ttf', 19, fill=(255, 255, 255, 94), ss=4)
        paste(img, sp, 253 - sp.width / 2.0, cy - sp.height / 2.0)
    save_ui(img, out_dir, '14a76de9f1cb444d-41b1a197de86b752-00001e54.png')


def make_chapters(out_dir):
    """4ffe3d97 (128x64): JAPAO / ITALIA."""
    img = blank(128, 64, BANNER_CLEAR)
    for y0, y1, text, x in ((0, 22, 'JAPÃO', 0), (32, 53, 'ITÁLIA', 1)):
        sp = make_text(text, 'timesbd.ttf', 31, stroke=1.5, stroke_fill=(26, 16, 6, 127),
                       grad=((255, 252, 236, 127), (206, 148, 44, 127)), shadow=(1.6, 2.0, 0.4, (10, 8, 4, 170)), ss=5)
        sp = fit(sp, max_w=96 if text == 'JAPÃO' else 90, max_h=y1 - y0 + 1)
        paste(img, sp, x, y0 + (y1 - y0 + 1 - sp.height) / 2.0)
    save_ui(img, out_dir, '4ffe3d973b2a7c79-91937bac88512c16-000019d3.png')


def make_loading(out_dir):
    """51420f40 (256x32): Now Loading."""
    img = blank(256, 32, BANNER_CLEAR)
    sp = make_text('Carregando...', 'timesbi.ttf', 27, stroke=1.8, stroke_fill=(16, 16, 18, 127),
                   grad=((214, 214, 220, 127), (150, 150, 158, 127)), ss=4)
    sp = fit(sp, max_w=240, max_h=27)
    paste(img, sp, 2, 17 - sp.height / 2.0)
    save_ui(img, out_dir, '51420f40aac549f-162d175ce667fa98-00001613.png')


def make_new_pin(out_dir):
    """6a9301f5 (256x64): placa do mapa + '-NOVO-' + 3 pinos."""
    img = blank(256, 64, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # placa (paralelogramo escuro)
    top, bot = (62, 60, 58), (34, 30, 28)
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    dl = ImageDraw.Draw(layer)
    dl.polygon([(37, 2), (196, 2), (174, 31), (4, 31)], fill=(46, 44, 42, 127))
    for i, c in enumerate(GOLD3):
        dl.line([(9, 28 + i), (173, 28 + i)], fill=c)
    dl.line([(37, 2), (196, 2)], fill=(120, 112, 104, 127), width=1)
    dl.line([(37, 2), (4, 31)], fill=(92, 86, 80, 127), width=1)
    dl.line([(196, 2), (174, 31)], fill=(92, 86, 80, 127), width=1)
    img.alpha_composite(layer)
    # -NOVO- vermelho com brilho
    sp = make_text('-NOVO-', 'timesbi.ttf', 21, stroke=0, grad=((255, 250, 246, 127), (255, 214, 206, 127)),
                   shadow=(0, 0, 3.2, (224, 34, 28, 230)), ss=4)
    sp = fit(sp, max_w=70, max_h=18)
    paste(img, sp, 5, 46 - sp.height / 2.0)
    # tres pinos (marcadores de mapa)
    pins = [(83, (118, 140, 204)), (114, (168, 170, 176)), (146, (214, 180, 80))]
    for cx, col in pins:
        cy = 43
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        dd = ImageDraw.Draw(layer)
        # ponta
        dd.polygon([(cx - 8, cy + 6), (cx + 8, cy + 6), (cx, cy + 16)], fill=(28, 26, 26, 127))
        dd.polygon([(cx - 6, cy + 7), (cx + 6, cy + 7), (cx, cy + 14)], fill=col + (127,))
        # cabeca
        dd.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(28, 26, 26, 127))
        dd.ellipse([cx - 8, cy - 8, cx + 8, cy + 8], fill=col + (127,))
        dd.rectangle([cx - 4, cy - 4, cx + 4, cy + 4], fill=(236, 236, 240, 127))
        dd.rectangle([cx - 2, cy - 2, cx + 2, cy + 2], fill=col + (127,))
        img.alpha_composite(layer)
    save_ui(img, out_dir, '6a9301f5f0634218-7e21cef1514e94c0-00001a13.png')


def make_skip_dialog(out_dir):
    """9d05fbc8 (512x64): Skip Tutorial? Yes / No."""
    img = blank(512, 64, BANNER_CLEAR)
    title = make_text('Pular tutorial?', 'georgiai.ttf', 21, fill=(255, 255, 255, 94), ss=4)
    paste(img, title, 255.5 - title.width / 2.0, 12.5 - title.height / 2.0)
    yes = make_text('Sim', 'georgiai.ttf', 16, fill=(255, 255, 255, 94), ss=4)
    paste(img, yes, 208.5 - yes.width / 2.0, 35 - yes.height / 2.0)
    no = make_text('Não', 'georgiai.ttf', 16, fill=(255, 255, 255, 94), ss=4)
    paste(img, no, 302 - no.width / 2.0, 35 - no.height / 2.0)
    save_ui(img, out_dir, '9d05fbc8a9928c9e-41b1a197de86b752-00001a54.png')


def make_press_start(out_dir):
    """7bd66655 (512x32): PRESS START BUTTON."""
    img = blank(512, 32, BANNER_CLEAR)
    sp = make_text('PRESSIONE START', 'georgiaz.ttf', 24, stroke=1.5, stroke_fill=(12, 12, 12, 127),
                   grad=((236, 236, 236, 127), (164, 164, 168, 127)), ss=4)
    sp = fit(sp, max_w=300, max_h=22)
    paste(img, sp, 255.5 - sp.width / 2.0, 15.5 - sp.height / 2.0)
    save_ui(img, out_dir, '7bd666556642715d-2137d6789f4132d0-00001654.png')


def make_kill_counter(out_dir):
    """ecd7bec9 (256x32): 1234567890x KILL -> digitos (mesmas celulas de 16 px) + x ABATES."""
    img = blank(256, 32, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    grad = ((210, 210, 214, 127), (138, 138, 144, 127))
    for i, ch in enumerate('1234567890'):
        sp = make_text(ch, 'timesbi.ttf', 30, stroke=1.5, stroke_fill=(26, 28, 30, 127), grad=grad, ss=4)
        sp = fit(sp, max_w=15.5, max_h=25)
        cx = 7.5 + 16 * i
        paste(img, sp, cx - sp.width / 2.0, 15.5 - sp.height / 2.0)
    xs = make_text('x', 'timesbi.ttf', 22, stroke=1.4, stroke_fill=(26, 28, 30, 127), grad=grad, ss=4)
    xs = fit(xs, max_w=12, max_h=15)
    paste(img, xs, 167.5 - xs.width / 2.0, 17 - xs.height / 2.0)
    kill = make_text('ABATES', 'timesbi.ttf', 30, stroke=1.5, stroke_fill=(26, 24, 20, 127),
                     grad=((216, 188, 118, 127), (150, 116, 52, 127)), ss=4)
    kill = fit(kill, max_w=51, max_h=24)
    paste(img, kill, 178, 15.5 - kill.height / 2.0)
    save_ui(img, out_dir, 'ecd7bec98d2750e7-aec5acd0948262ae-00001613.png')


def make_credits(out_dir):
    """76b0f850 (256x512): lista de personagens/papeis (16 linhas)."""
    img = blank(256, 512, BANNER_CLEAR)
    names = ['Crow', 'Keiko', 'Judas', 'Bucho', 'Keats', 'Mizuguchi', 'Alice', 'Butch', 'Dragon',
             'Boris', 'Vidente', 'Homem', 'Mestre', 'Dono do Pub', 'Informante', 'Atendente']
    ys = [3, 23, 42, 62, 83, 102, 122, 142, 163, 183, 202, 223, 243, 262, 283, 302]
    for name, y in zip(names, ys):
        sp = make_text(name, 'pala.ttf', 15.5, fill=(228, 225, 212, 127), stroke=0.9, stroke_fill=(26, 24, 22, 127), ss=5)
        sp = fit(sp, max_w=125, max_h=16.5)
        paste(img, sp, 3, y + 8 - sp.height / 2.0)
    save_ui(img, out_dir, '76b0f850cbef9db9-e2f7fdceeecc60a5-00002614.png')


# ---------------------------------------------------------------------------
# destinos do hub: arte propria + rotulos (256x256)
# ---------------------------------------------------------------------------
def draw_range_photo(w=216, h=132):
    """Arte propria: estande de tiro subterraneo (perspectiva, alvos, luzes)."""
    im = Image.new('RGB', (w, h), (18, 20, 26))
    d = ImageDraw.Draw(im)
    # parede de fundo e teto
    d.rectangle([0, 0, w, 40], fill=(16, 18, 24))
    d.rectangle([0, 40, w, 86], fill=(50, 56, 66))
    d.rectangle([0, 86, w, h], fill=(34, 36, 42))
    # faixas/stripes do teto
    for i in range(6):
        x = 12 + i * 38
        d.rectangle([x, 6, x + 22, 12], fill=(150, 158, 170))
        d.rectangle([x + 4, 12, x + 18, 16], fill=(96, 104, 118))
    # corredores (perspectiva para o centro)
    cx, cy = w // 2, 62
    for k in range(-3, 4):
        xb = cx + k * 36
        d.line([(xb, h), (cx + k * 12, cy + 24)], fill=(22, 24, 30), width=3)
    d.line([(0, 90), (w, 90)], fill=(70, 76, 88), width=2)
    # alvos (silhuetas escuras) ao fundo
    for k in range(-2, 3):
        tx = cx + k * 38 - 6
        ty = 52 + abs(k) * 2
        d.rectangle([tx, ty, tx + 12, ty + 26], fill=(14, 15, 18))
        d.ellipse([tx + 2, ty - 8, tx + 10, ty], fill=(14, 15, 18))
        d.rectangle([tx - 2, ty + 26, tx + 14, ty + 30], fill=(8, 8, 10))
    # linha de tiro (mesa) em primeiro plano
    d.polygon([(0, 100), (w, 100), (w, h), (0, h)], fill=(28, 30, 34))
    d.polygon([(60, 100), (156, 100), (190, h), (26, h)], fill=(44, 46, 52))
    d.line([(60, 100), (156, 100)], fill=(120, 124, 132), width=2)
    # luzes de teto refletidas
    for i in range(5):
        x = 22 + i * 44
        d.ellipse([x - 3, 20, x + 3, 26], fill=(240, 226, 180))
        d.rectangle([x - 1, 26, x + 1, 42], fill=(120, 112, 86))
    # granulado/vinheta
    px = np.array(im).astype(np.int16)
    yy, xx = np.mgrid[0:h, 0:w]
    v = 1.0 - 0.45 * (((xx - w / 2) / (w / 2)) ** 2 + ((yy - h / 2) / (h / 2)) ** 2)
    px = np.clip(px * v[..., None], 0, 255).astype(np.uint8)
    return Image.fromarray(px, 'RGB')


def draw_club_photo(w=216, h=132):
    """Arte propria: interior de boate (balcao, luzes, silhuetas)."""
    im = Image.new('RGB', (w, h), (24, 12, 14))
    d = ImageDraw.Draw(im)
    # parede de fundo com gradiente quente
    for y in range(h):
        t = y / float(h)
        c = (int(58 - 26 * t), int(26 - 12 * t), int(24 - 10 * t))
        d.line([(0, y), (w, y)], fill=c)
    # prateleiras de garrafas
    for row in range(3):
        y = 24 + row * 16
        d.rectangle([8, y + 10, 150, y + 12], fill=(20, 12, 10))
        for i in range(14):
            x = 12 + i * 10
            col = ((120 + (i * 37) % 90), (70 + (i * 23) % 60), (30 + (i * 13) % 40))
            d.rectangle([x, y, x + 4, y + 10], fill=col)
            d.rectangle([x + 1, y - 3, x + 3, y], fill=col)
    # globos de luz quentes
    for (gx, gy, r, col) in ((40, 16, 10, (240, 160, 70)), (104, 12, 12, (250, 190, 90)), (170, 20, 9, (230, 120, 60))):
        d.ellipse([gx - r, gy - r, gx + r, gy + r], fill=col)
    # balcao em perspectiva
    d.polygon([(0, 96), (w, 78), (w, 104), (0, 120)], fill=(78, 34, 22))
    d.polygon([(0, 96), (w, 78), (w, 82), (0, 101)], fill=(150, 84, 46))
    d.polygon([(0, 120), (w, 104), (w, h), (0, h)], fill=(22, 10, 10))
    # banquetas
    for x in (28, 74, 122, 168):
        d.rectangle([x - 2, 112, x + 2, h], fill=(12, 8, 8))
        d.ellipse([x - 12, 102, x + 12, 114], fill=(40, 18, 16))
    # silhuetas de clientes
    for (px0, ph) in ((116, 58), (196, 66)):
        d.ellipse([px0 - 8, 96 - ph, px0 + 8, 96 - ph + 18], fill=(16, 10, 12))
        d.polygon([(px0 - 14, 96 - ph + 18), (px0 + 14, 96 - ph + 18), (px0 + 18, 124), (px0 - 18, 124)], fill=(16, 10, 12))
    # leve brilho/poeira
    px = np.array(im).astype(np.int16)
    yy, xx = np.mgrid[0:h, 0:w]
    v = 1.05 - 0.4 * (((xx - w / 2) / (w / 2)) ** 2 + ((yy - h / 2) / (h / 2)) ** 2)
    px = np.clip(px * v[..., None], 0, 255).astype(np.uint8)
    return Image.fromarray(px, 'RGB')


def place_photo(img, photo, x0, y0, border=(10, 10, 12, 127)):
    """Coloca a foto com uma moldura escura fina dentro da area do atlas."""
    w, h = photo.size
    d = ImageDraw.Draw(img)
    d.rectangle([x0 - 2, y0 - 2, x0 + w + 1, y0 + h + 1], fill=border)
    layer = Image.new('RGBA', (w, h))
    layer.paste(photo.convert('RGBA'), (0, 0))
    # alpha 127 e cantos: mantem retangular
    img.paste(Image.alpha_composite(img.crop((x0, y0, x0 + w, y0 + h)), Image.merge('RGBA', (*photo.split(), Image.new('L', (w, h), 127)))), (x0, y0))


def make_destinations(out_dir):
    # --- 77729c31: Club Orchidea ---
    img = blank(256, 256, BANNER_CLEAR)
    place_photo(img, draw_club_photo(), 17, 15)
    t = make_text('Club Orchidea', 'pala.ttf', 14.5, fill=(255, 255, 255, 111), stroke=0.8,
                  stroke_fill=(40, 36, 34, 100), ss=5)
    t = fit(t, max_w=130, max_h=14)
    paste(img, t, 29, 191.5 - t.height / 2.0)
    save_ui(img, out_dir, '77729c3164f0e5d-ce0dab6d6026ad9e-00002213.png')

    # --- d62700eb: estande do Bucho / do Butch ---
    img = blank(256, 256, BANNER_CLEAR)
    place_photo(img, draw_range_photo(), 17, 15)
    for (y0, who) in ((176, 'do Bucho'), (208, 'do Butch')):
        l1 = make_text('Estande Subterrâneo', 'pala.ttf', 14.5, fill=(255, 255, 255, 111), stroke=0.8,
                       stroke_fill=(40, 36, 34, 100), ss=5)
        l1 = fit(l1, max_w=159, max_h=14)
        l2 = make_text(who, 'pala.ttf', 14.5, fill=(255, 255, 255, 111), stroke=0.8,
                       stroke_fill=(40, 36, 34, 100), ss=5)
        l2 = fit(l2, max_w=159, max_h=14)
        paste(img, l1, 29, y0 + 7.5 - l1.height / 2.0)
        paste(img, l2, 29, y0 + 21.5 - l2.height / 2.0)
    save_ui(img, out_dir, 'd62700ebb8591c2d-98789d6b978a4e48-00002213.png')


# ---------------------------------------------------------------------------
# previa
# ---------------------------------------------------------------------------
def write_previews(out_dir, prev_dir):
    os.makedirs(prev_dir, exist_ok=True)
    for name in sorted(os.listdir(out_dir)):
        if not name.endswith('.png'):
            continue
        im = Image.open(os.path.join(out_dir, name)).convert('RGBA')
        im = im.transpose(Image.FLIP_TOP_BOTTOM)
        bg = Image.new('RGBA', im.size, (74, 74, 92, 255))
        bg.alpha_composite(im)
        bg.convert('RGB').save(os.path.join(prev_dir, 'pv_' + name[:16] + '.png'))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-OutDir', default=os.path.join(ROOT, 'pack', 'ptbr'))
    ap.add_argument('-Preview', default='')
    args = ap.parse_args()
    out_dir = args.OutDir
    os.makedirs(out_dir, exist_ok=True)
    make_banners(out_dir)
    make_hud(out_dir)
    make_icons(out_dir)
    make_menu_labels(out_dir)
    make_help_lines(out_dir)
    make_chapters(out_dir)
    make_loading(out_dir)
    make_new_pin(out_dir)
    make_skip_dialog(out_dir)
    make_press_start(out_dir)
    make_kill_counter(out_dir)
    make_credits(out_dir)
    make_destinations(out_dir)
    files = sorted(f for f in os.listdir(out_dir) if f.endswith('.png'))
    print('pack pt-BR: %d texturas em %s' % (len(files), out_dir))
    for f in files:
        print('  ' + f)
    if args.Preview:
        write_previews(out_dir, args.Preview)
        print('previews em ' + args.Preview)


if __name__ == '__main__':
    main()
