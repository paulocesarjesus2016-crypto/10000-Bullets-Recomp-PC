#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera o pack de traducao pt-BR do BulletsRecomp (pack/ptbr).

Toda a arte e ORIGINAL, desenhada aqui (nada e copiado do jogo): banners de
tutorial, atlas do HUD, menus do hub, rotulos de capitulo/destino, prompts e
avisos; telas de titulo/opcoes/controles/save-load/preparo; menu de pausa,
dialogo de pausa, tela de resultado (cabecalhos, rotulos, atlas de rank) e
nomes de habilidades.  Os PNGs usam os mesmos nomes dos dumps de textura do
renderizador (PS2_TEX_PACK) e o mesmo tamanho/orientacao (os dumps de UI saem
de cabeca para baixo, entao o desenho e salvo invertido na vertical).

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
    left = ['ESQUIVA', 'SOMBRA', 'CEGAR', 'DESORDEM', 'GUIADO', 'AUTO', 'FÚRIA',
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
# UI restante: titulo, opcoes, save/load, preparacao, controles, prompts PS
# ---------------------------------------------------------------------------
SILVER_GRAD = ((246, 246, 250, 127), (128, 128, 136, 127))
ATLAS_STROKE = (4, 4, 6, 127)
ATLAS_SHADOW = (0.8, 0.9, 0.0, (0, 0, 0, 150))
HELP_FILL = (255, 255, 255, 112)


def silver_text(text, size=22, font='timesbi.ttf', stroke=1.0, grad=SILVER_GRAD, shadow=ATLAS_SHADOW):
    return make_text(text, font, size, grad=grad, stroke=stroke, stroke_fill=ATLAS_STROKE, shadow=shadow, ss=5)


def put_item(img, text, box, size=22, font='timesbi.ttf', stroke=1.0, grad=SILVER_GRAD,
             shadow=ATLAS_SHADOW, align='left', fill=None):
    """Desenha text dentro de box (x0, y0, x1, y1) reduzindo para caber."""
    x0, y0, x1, y1 = box
    w = max(1, x1 - x0)
    h = max(1, y1 - y0)
    if fill is not None:
        sp = make_text(text, font, size, fill=fill, stroke=stroke, stroke_fill=ATLAS_STROKE, shadow=shadow, ss=5)
    else:
        sp = silver_text(text, size, font, stroke, grad, shadow)
    sp = fit(sp, max_w=w, max_h=h)
    px = x0 + (w - sp.width) / 2.0 if align == 'center' else float(x0)
    py = y0 + (h - sp.height) / 2.0
    paste(img, sp, px, py)


def put_lines(img, lines, box, size=22, font='timesbi.ttf', stroke=1.0, grad=SILVER_GRAD,
              shadow=ATLAS_SHADOW, align='left', gap=1.0, fill=None):
    x0, y0, x1, y1 = box
    w = max(1, x1 - x0)
    h = max(1, y1 - y0)
    n = len(lines)
    lh = (h - gap * (n - 1)) / float(n)
    y = float(y0)
    for ln in lines:
        if fill is not None:
            sp = make_text(ln, font, size, fill=fill, stroke=stroke, stroke_fill=ATLAS_STROKE,
                           shadow=shadow, ss=5)
        else:
            sp = silver_text(ln, size, font, stroke, grad, shadow)
        sp = fit(sp, max_w=w, max_h=lh)
        px = x0 + (w - sp.width) / 2.0 if align == 'center' else float(x0)
        paste(img, sp, px, y + (lh - sp.height) / 2.0)
        y += lh + gap


def put_help(img, text, box, size=24, fill=HELP_FILL, font='pala.ttf'):
    """Linha de ajuda centralizada no box original (texto claro suavizado)."""
    x0, y0, x1, y1 = box
    w = max(1, x1 - x0)
    h = max(1, y1 - y0)
    sp = make_text(text, font, size, fill=fill, ss=4)
    sp = fit(sp, max_w=w, max_h=h)
    paste(img, sp, x0 + (w - sp.width) / 2.0, y0 + (h - sp.height) / 2.0)


def put_paragraph(img, text, box, font='times.ttf', max_size=18.5, min_size=12.5,
                  fill=(254, 254, 254, 127), pitch=1.08, align='left', ss=4, valign='top'):
    """Texto de paragrafo (com quebra automatica) dentro de box, reduzindo a fonte
    ate a tinta caber em box.  Renderiza a mascara em supersampling, recorta na
    tinta e coloriza com fill (RGBA); valign='top' encosta a tinta no topo."""
    x0, y0, x1, y1 = box
    bw = max(1, int(x1 - x0))
    bh = max(1, int(y1 - y0))
    words = text.split()
    size = float(max_size)
    while True:
        f = ImageFont.truetype(font_path(font), max(2, int(round(size * ss))))
        lines = []
        cur = ''
        ok = True
        for wd in words:
            trial = wd if not cur else cur + ' ' + wd
            if f.getlength(trial) <= bw * ss:
                cur = trial
            else:
                if cur:
                    lines.append(cur)
                cur = wd
                if f.getlength(cur) > bw * ss:
                    ok = False
                    break
        if cur and ok:
            lines.append(cur)
        lh = int(round(size * pitch * ss))
        mask = Image.new('L', (bw * ss, (bh + 240) * ss), 0)
        md = ImageDraw.Draw(mask)
        for i, ln in enumerate(lines):
            tx = ((bw * ss - f.getlength(ln)) / 2.0) if align == 'center' else 0
            md.text((tx, 8 * ss + i * lh), ln, font=f, fill=255)
        bb = mask.getbbox()
        if bb is not None:
            ink_w = bb[2] - bb[0]
            ink_h = bb[3] - bb[1]
        else:
            ink_w = ink_h = 0
        if ok and ink_w <= bw * ss and ink_h <= bh * ss:
            break
        size -= 0.5
        if size < min_size:
            break
    if bb is None:
        return size, lines
    ink = mask.crop(bb)
    w1 = max(1, int(round(ink.width / float(ss))))
    h1 = max(1, int(round(ink.height / float(ss))))
    ink = ink.resize((w1, h1), Image.LANCZOS)
    a = (np.asarray(ink, dtype=np.uint16) * fill[3] // 255).astype(np.uint8)
    arr = np.zeros((h1, w1, 4), dtype=np.uint8)
    arr[:, :, 0] = fill[0]
    arr[:, :, 1] = fill[1]
    arr[:, :, 2] = fill[2]
    arr[:, :, 3] = a
    py = y0 if valign == 'top' else y0 + (bh - h1) // 2
    paste(img, Image.fromarray(arr, 'RGBA'), x0, py)
    return size, lines


def draw_blue_bar(img, x0, y0, x1, y1, bright=1.0):
    """Barra azul de selecao (arte propria, gradiente horizontal/vertical)."""
    w = max(1, x1 - x0)
    h = max(1, y1 - y0)
    xs = np.linspace(0.0, 1.0, w)
    ys = np.linspace(0.0, 1.0, h)
    hx = 0.24 + 0.76 * np.exp(-((xs - 0.28) / 0.36) ** 2)
    vy = 0.60 + 0.40 * np.sin(np.pi * ys)
    base = np.array([66.0, 144.0, 250.0])
    k = np.outer(vy, hx) * bright
    rgb = np.clip(base[None, None, :] * k[:, :, None], 0, 255).astype(np.uint8)
    arr = np.zeros((h, w, 4), dtype=np.uint8)
    arr[:, :, :3] = rgb
    arr[:, :, 3] = 127
    img.alpha_composite(Image.fromarray(arr, 'RGBA'), (int(x0), int(y0)))


def glow_poly(img, pts, width=3.0, blur=2.2, col=(240, 236, 226, 127), glow=(196, 192, 186, 110)):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    d.line(list(pts) + [pts[0]], fill=glow, width=max(1, int(round(width + 3))), joint='curve')
    layer = layer.filter(ImageFilter.GaussianBlur(blur))
    img.alpha_composite(layer)
    layer2 = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d2 = ImageDraw.Draw(layer2)
    d2.line(list(pts) + [pts[0]], fill=col, width=max(1, int(round(width))), joint='curve')
    img.alpha_composite(layer2)


def ps_symbol(d, cx, cy, kind, r=6.0, width=2):
    if kind == 'cross':
        col = (86, 128, 222, 127)
        d.line([(cx - r, cy - r), (cx + r, cy + r)], fill=col, width=width)
        d.line([(cx + r, cy - r), (cx - r, cy + r)], fill=col, width=width)
    elif kind == 'circle':
        col = (220, 78, 74, 127)
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=col, width=width)
    elif kind == 'square':
        col = (206, 120, 190, 127)
        d.rectangle([cx - r, cy - r, cx + r, cy + r], outline=col, width=width)
    elif kind == 'triangle':
        col = (84, 174, 96, 127)
        pts = [(cx, cy - r - 1), (cx - r, cy + r), (cx + r, cy + r)]
        d.line(pts + [pts[0]], fill=col, width=width)
        d.line([pts[0], pts[1]], fill=col, width=width)
        d.line([pts[0], pts[2]], fill=col, width=width)


def ps_button(img, cx, cy, kind, r=8.0):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(44, 48, 58, 127), outline=(120, 126, 140, 127), width=1)
    ps_symbol(d, cx, cy, kind, r * 0.62, width=max(1, int(round(r * 0.26))))
    img.alpha_composite(layer)


def ps_bumper(img, cx, cy, w, h, label):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    r = min(w, h) * 0.35
    d.rounded_rectangle([cx - w / 2.0, cy - h / 2.0, cx + w / 2.0, cy + h / 2.0], radius=r,
                        fill=(52, 57, 68, 127), outline=(138, 146, 160, 127), width=1)
    img.alpha_composite(layer)
    tp = make_text(label, 'segoeuib.ttf', 12, fill=(240, 242, 248, 127), stroke=0.3,
                   stroke_fill=(20, 22, 28, 127), ss=5)
    tp = fit(tp, max_w=w * 0.72, max_h=h * 0.66)
    paste(img, tp, cx - tp.width / 2.0, cy - tp.height / 2.0)


def ps_dpad(img, cx, cy, r=9.0):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    t = r * 0.36
    a = r
    pts = [(cx - t, cy - a), (cx + t, cy - a), (cx + t, cy - t), (cx + a, cy - t),
           (cx + a, cy + t), (cx + t, cy + t), (cx + t, cy + a), (cx - t, cy + a),
           (cx - t, cy + t), (cx - a, cy + t), (cx - a, cy - t), (cx - t, cy - t)]
    d.polygon(pts, fill=(66, 72, 84, 127))
    d.line(pts + [pts[0]], fill=(156, 162, 176, 127), width=1)
    d.ellipse([cx - r * 0.28, cy - r * 0.28, cx + r * 0.28, cy + r * 0.28], fill=(32, 34, 40, 127))
    img.alpha_composite(layer)


def prompt_label(text, w, h):
    sp = make_text(text, 'segoeuiz.ttf', 18, fill=(246, 247, 250, 127),
                   shadow=(1.0, 1.0, 0.4, (0, 0, 0, 160)), ss=4)
    return fit(sp, max_w=w, max_h=h)


def put_prompt(img, text, x, cy, w, h):
    sp = prompt_label(text, w, h)
    paste(img, sp, x, cy - sp.height / 2.0)


def draw_prompt_bar(img, cap_h):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for y in range(6):
        if y < 2:
            col = (246, 224, 160, 127)
        elif y < 5:
            col = (206, 166, 86, 127)
        else:
            col = (112, 78, 30, 127)
        d.line([(4, y), (652, y)], fill=col)
    d.polygon([(652, 0), (662, 5), (652, 5)], fill=(150, 112, 40, 127))
    d.rectangle([656, 0, 688, cap_h], fill=(10, 22, 42, 127))
    d.line([(656, 0), (656, cap_h)], fill=(26, 48, 78, 127))
    img.alpha_composite(layer)


def make_title_menu(out_dir):
    """386ea4ea (256x128): menu do titulo NOVO JOGO / CARREGAR JOGO / OPCOES."""
    img = blank(256, 128, BANNER_CLEAR)
    draw_blue_bar(img, 4, 100, 251, 124, bright=0.95)
    grad = ((242, 242, 248, 127), (138, 138, 148, 127))
    sh = (1.0, 1.2, 0.5, (0, 0, 0, 170))
    put_item(img, 'NOVO JOGO', (55, 5, 200, 27), size=27, font='georgiaz.ttf', stroke=1.3,
             grad=grad, shadow=sh, align='center')
    put_item(img, 'CARREGAR JOGO', (13, 37, 242, 59), size=27, font='georgiaz.ttf', stroke=1.3,
             grad=grad, shadow=sh, align='center')
    put_item(img, 'OPÇÕES', (78, 69, 180, 91), size=27, font='georgiaz.ttf', stroke=1.3,
             grad=grad, shadow=sh, align='center')
    save_ui(img, out_dir, '386ea4ea4ccf5c0-370e8be5cecf8809-00001e13.png')


def make_option_screen(out_dir):
    # --- 273f0b97 (128x32): cabecalho OPTION ---
    img = blank(128, 32, BANNER_CLEAR)
    put_item(img, 'OPÇÕES', (1, 6, 118, 32), size=30, font='timesbi.ttf', stroke=1.4,
             grad=((248, 248, 250, 127), (140, 140, 146, 127)), align='left')
    save_ui(img, out_dir, '273f0b97a740e270-307334975eea8ed9-000015d4.png')

    # --- 86d91441 (512x128): rotulos e valores das opcoes ---
    img = blank(512, 128, BANNER_CLEAR)
    items = [
        ((2, 4, 123, 23), 'DIFICULDADE', 'left'),
        ((194, 4, 382, 23), 'CONFIGURAR BOTÕES', 'left'),
        ((402, 3, 495, 23), 'NORMAL', 'left'),
        ((2, 28, 138, 47), 'VOLUME BGM', 'left'),
        ((194, 28, 289, 47), 'PADRÃO', 'left'),
        ((417, 28, 481, 46), 'DIFÍCIL', 'left'),
        ((2, 52, 117, 71), 'VOLUME SFX', 'left'),
        ((192, 52, 243, 70), 'SAIR', 'left'),
        ((273, 52, 320, 70), 'MÍN', 'left'),
        ((329, 52, 381, 70), 'MÁX', 'left'),
        ((388, 52, 510, 71), 'MUITO DIFÍCIL', 'left'),
        ((1, 76, 168, 95), 'AJUSTES DE ÁUDIO', 'left'),
        ((219, 75, 308, 95), 'MONAURAL', 'left'),
        ((421, 75, 479, 95), 'FÁCIL', 'left'),
        ((10, 99, 129, 119), 'EXTREMO', 'left'),
        ((220, 99, 304, 119), 'ESTÉREO', 'left'),
        ((392, 99, 508, 119), 'MUITO FÁCIL', 'left'),
    ]
    for box, text, al in items:
        put_item(img, text, box, size=23, align=al)
    save_ui(img, out_dir, '86d91441116f5886-4e214dec32e82d6c-00001e54.png')

    # --- f9dfa08d (128x64): VIBRATION ON OFF ---
    img = blank(128, 64, BANNER_CLEAR)
    put_item(img, 'VIBRAÇÃO', (0, 0, 116, 25), size=23, align='left')
    put_item(img, 'SIM', (13, 26, 49, 46), size=22, align='center')
    put_item(img, 'NÃO', (74, 26, 118, 46), size=22, align='center')
    save_ui(img, out_dir, 'f9dfa08d4b0d34b9-2137d6789f4132d0-000019d4.png')

    # --- d81d50d0 (512x256): textos de ajuda das opcoes ---
    img = blank(512, 256, BANNER_CLEAR)
    lines = [
        ((152, 11, 355, 29), 'Define a dificuldade do jogo.'),
        ((178, 43, 329, 59), 'Define o volume da música.'),
        ((183, 75, 324, 91), 'Define o volume dos efeitos.'),
        ((157, 107, 350, 125), 'Ajusta as configurações de áudio.'),
        ((125, 139, 381, 157), 'Configura os botões do controle.'),
        ((157, 204, 350, 221), 'Sai da tela de opções.'),
        ((136, 235, 371, 251), 'Ativa ou desativa a vibração.'),
    ]
    for box, text in lines:
        put_help(img, text, box, size=24)
    save_ui(img, out_dir, 'd81d50d01c743f46-41b1a197de86b752-00002254.png')


def make_save_load(out_dir):
    # --- aea70bec (512x128): perguntas + LOAD/SAVE ---
    img = blank(512, 128, BANNER_CLEAR)
    put_help(img, 'Qual arquivo você deseja carregar?', (101, 4, 411, 23), size=24, fill=(250, 250, 252, 120))
    put_help(img, 'Em qual arquivo você deseja salvar o jogo?', (34, 28, 478, 47), size=24,
             fill=(250, 250, 252, 120))
    put_item(img, 'CARREGAR', (64, 85, 154, 113), size=34, font='timesbi.ttf', stroke=1.4, align='center')
    put_item(img, 'SALVAR', (321, 85, 408, 113), size=34, font='timesbi.ttf', stroke=1.4, align='center')
    save_ui(img, out_dir, 'aea70bec09870776-828fcccd5f69f659-00001e53.png')

    # --- e7984df4 (512x128): rotulos/valores do save/load ---
    img = blank(512, 128, BANNER_CLEAR)
    # linha 1
    put_item(img, 'Arq.', (0, 2, 26, 20), size=22)
    put_item(img, ':', (59, 4, 69, 18), size=22, align='center')
    digits = [
        ('0', (73, 2, 88, 19)), ('1', (89, 2, 101, 19)), ('2', (104, 2, 120, 19)),
        ('3', (120, 2, 135, 19)), ('4', (136, 2, 151, 19)), ('5', (152, 2, 168, 19)),
        ('6', (168, 2, 183, 19)), ('7', (185, 2, 200, 19)), ('8', (200, 2, 215, 19)),
        ('9', (216, 2, 231, 19)),
    ]
    for ch, box in digits:
        put_item(img, ch, box, size=22, align='center')
    put_item(img, 'SEM DADOS', (232, 2, 312, 20), size=22)
    put_item(img, 'NORMAL', (361, 2, 441, 20), size=22)
    # linha 2
    put_item(img, 'Tempo de Jogo', (1, 25, 115, 48), size=22)
    put_item(img, 'Alice', (136, 25, 179, 44), size=22)
    put_item(img, 'FÁCIL', (232, 26, 283, 44), size=22)
    put_item(img, 'MUITO DIFÍCIL', (362, 26, 463, 44), size=22)
    # linha 3
    put_item(img, 'Dificuldade', (0, 49, 72, 72), size=22)
    put_item(img, 'Boris', (137, 49, 180, 68), size=22)
    put_item(img, 'DIFÍCIL', (232, 50, 288, 68), size=22)
    put_item(img, 'EXTREMO', (361, 50, 461, 68), size=22)
    # linha 4
    put_item(img, 'Modo', (0, 73, 48, 92), size=22)
    put_item(img, 'Dragon', (137, 74, 197, 96), size=22)
    put_item(img, 'MÁX', (232, 74, 279, 92), size=22)
    put_item(img, 'TODOS', (360, 74, 501, 92), size=22)
    # linha 5
    put_item(img, 'Personagens', (0, 97, 181, 120), size=22)
    put_item(img, 'Cap.', (183, 99, 232, 119), size=22)
    put_item(img, 'DEUS', (233, 98, 277, 116), size=22)
    put_item(img, 'MUITO FÁCIL', (362, 98, 458, 116), size=22)
    save_ui(img, out_dir, 'e7984df48318dc69-1f9258ab86971496-00001e54.png')

    # --- bb66d086 (512x32): placa + SLOT1 SLOT2 -> VAGA 1 VAGA 2 ---
    img = blank(512, 32, BANNER_CLEAR)
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    panel = [(48, 3), (318, 3), (333, 15), (318, 28), (33, 28), (48, 15)]
    d.polygon(panel, fill=(52, 30, 14, 127))
    for y in range(4, 28):
        k = (y - 4) / 23.0
        c = (int(78 - 42 * k), int(42 - 22 * k), int(18 - 8 * k), 127)
        d.line([(50, y), (316, y)], fill=c)
    d.line([(48, 3), (318, 3)], fill=(108, 66, 34, 127), width=1)
    for i, col in enumerate(GOLD3):
        d.line([(33, 25 + i), (318, 25 + i)], fill=col)
    d.polygon([(316, 3), (334, 15), (316, 29)], fill=(22, 40, 66, 127))
    d.line([(316, 3), (334, 15)], fill=(150, 112, 40, 127), width=1)
    img.alpha_composite(layer)
    put_item(img, 'VAGA 1', (354, 7, 415, 25), size=20, font='arialbd.ttf', stroke=1.1,
             grad=((240, 239, 236, 127), (178, 176, 172, 127)), align='center')
    put_item(img, 'VAGA 2', (418, 7, 481, 25), size=20, font='arialbd.ttf', stroke=1.1,
             grad=((240, 239, 236, 127), (178, 176, 172, 127)), align='center')
    save_ui(img, out_dir, 'bb66d086cc49edaa-e77ac9a92d310f97-00001653.png')

    # --- a74569ac (512x512): nomes de capitulos/destinos ---
    img = blank(512, 512, BANNER_CLEAR)
    left = [
        ((0, 3, 118, 19), 'Club Orchidea'),
        ((0, 25, 146, 48), ['Estande de Tiro', 'Subterrâneo do Bucho']),
        ((0, 52, 85, 70), 'Apartamento'),
        ((0, 75, 118, 91), 'Pub Barberini'),
        ((0, 99, 144, 118), 'Loja de Informações'),
        ((0, 123, 144, 139), 'Avenida Natchiora'),
        ((0, 147, 102, 163), 'Hotel Cielo'),
        ((0, 172, 152, 190), 'Praça Saintamour'),
        ((0, 196, 68, 211), 'Mansão'),
        ((0, 219, 43, 235), 'Clube'),
        ((0, 241, 154, 263), ['Centro Comercial', 'Subterrâneo']),
        ((0, 267, 60, 286), 'Ponte'),
        ((0, 289, 146, 312), ['Estande de Tiro', 'Subterrâneo do Butch']),
        ((0, 316, 43, 334), 'Dojô'),
        ((0, 339, 153, 358), 'Fábrica Abandonada'),
        ((0, 363, 59, 379), 'Igreja'),
        ((0, 388, 43, 403), 'Café'),
        ((0, 411, 68, 427), 'Teatro'),
        ((0, 436, 77, 453), 'Aquário'),
        ((0, 457, 123, 480), ['Mansão da', 'Vidente']),
        ((0, 484, 68, 502), 'Aeroporto'),
    ]
    right = [
        ((253, 4, 325, 22), 'Fábrica'),
        ((253, 27, 391, 46), 'Avenida Solplesa'),
        ((253, 51, 400, 70), 'Praça Barberini'),
        ((253, 75, 400, 94), 'Praça Barberini'),
        ((253, 99, 400, 115), 'Avenida Natchiora'),
        ((253, 123, 358, 139), 'Hotel Cielo'),
        ((252, 148, 408, 166), 'Praça Saintamour'),
        ((253, 171, 299, 187), 'Clube'),
        ((253, 196, 333, 214), 'Aquário'),
        ((253, 219, 324, 235), 'Teatro'),
        ((253, 243, 316, 262), 'Ponte'),
        ((253, 268, 299, 286), 'Dojô'),
        ((253, 291, 315, 307), 'Igreja'),
        ((253, 315, 317, 334), 'Metrô'),
        ((253, 339, 409, 358), 'Fábrica Abandonada'),
        ((253, 364, 299, 379), 'Café'),
        ((253, 384, 411, 408), ['Estande de Tiro', 'Subterrâneo']),
        ((253, 411, 400, 427), 'Avenida Natchiora'),
        ((253, 436, 299, 451), 'Café'),
        ((253, 460, 411, 476), 'TUDO CONCLUÍDO'),
    ]
    for box, txt in left + right:
        if isinstance(txt, list):
            put_lines(img, txt, box, size=20, gap=0.5)
        else:
            put_item(img, txt, box, size=24)
    save_ui(img, out_dir, 'a74569ac982cc151-9e68bf1caf20df1-00002654.png')


def make_prep_screen(out_dir):
    # --- e3284f05 (512x256): rotulos da preparacao de batalha / edicao de habilidades ---
    img = blank(512, 256, BANNER_CLEAR)
    # molduras luminosas (arte propria)
    glow_poly(img, [(56, 75), (256, 75), (228, 104), (28, 104)])
    glow_poly(img, [(54, 141), (180, 141), (154, 170), (26, 170)])
    # barra azul de skill point
    draw_blue_bar(img, 0, 197, 113, 212, bright=0.9)
    # titulos
    put_item(img, 'PREPARAÇÃO DE BATALHA', (3, 6, 330, 32), size=30, font='timesbi.ttf', stroke=1.5)
    put_item(img, 'EDITAR HABIL.', (2, 38, 172, 64), size=30, font='timesbi.ttf', stroke=1.5)
    # canto superior direito: L1 R1 Trocar personagem
    ps_bumper(img, 362, 19.5, 24, 14, 'L1')
    ps_bumper(img, 388, 19.5, 24, 14, 'R1')
    lbl = make_text('Trocar personagem', 'segoeuiz.ttf', 15, fill=(226, 226, 232, 127), stroke=0.6,
                    stroke_fill=(8, 8, 10, 127), ss=4)
    lbl = fit(lbl, max_w=85, max_h=15)
    paste(img, lbl, 403, 19.5 - lbl.height / 2.0)
    # coluna direita
    right = [
        ((289, 45, 463, 63), 'DADOS DO PERSONAGEM'),
        ((289, 69, 436, 87), 'AUMENTAR NÍVEL'),
        ((289, 93, 401, 111), 'VAGA DE HABIL.'),
        ((289, 117, 341, 135), 'SALVAR'),
        ((289, 141, 345, 159), 'CARREGAR'),
        ((289, 165, 367, 183), 'OPÇÕES'),
        ((289, 189, 354, 207), 'INICIAR'),
        ((289, 212, 339, 231), 'SAIR'),
        ((288, 237, 484, 255), 'SELECIONAR PERSONAGEM'),
    ]
    for box, txt in right:
        put_item(img, txt, box, size=23)
    # linha de skill point
    put_item(img, 'PONTOS HABIL.', (131, 203, 232, 215), size=16)
    put_item(img, 'MÁX', (239, 200, 284, 215), size=18)
    digs = [('1', 2, 13), ('2', 16, 31), ('3', 33, 47), ('4', 49, 63), ('5', 65, 80),
            ('6', 81, 95), ('7', 98, 111), ('8', 113, 127), ('9', 130, 143), ('0', 146, 159)]
    for ch, x0, x1 in digs:
        put_item(img, ch, (x0, 223, x1, 239), size=20, align='center')
    put_item(img, 'PRÓX. NÍVEL', (162, 227, 254, 239), size=15)
    put_item(img, 'Nv', (260, 223, 285, 239), size=18)
    save_ui(img, out_dir, 'e3284f054ed8c-fe4a4909b80566f3-00002253.png')

    # --- 753ed399 (512x256): nomes dos personagens + descricao ---
    img = blank(512, 256, BANNER_CLEAR)
    nfont = 'palabi.ttf'
    ngrad = ((250, 250, 255, 127), (150, 150, 166, 127))
    nsh = (1.4, 1.8, 0.7, (0, 0, 0, 175))
    for box, txt in [((61, 3, 160, 32), 'Crow'), ((287, 2, 384, 32), 'Alice'),
                     ((61, 82, 164, 112), 'Boris'), ((235, 82, 438, 112), 'Black Alice'),
                     ((42, 164, 181, 199), 'Dragon')]:
        put_item(img, txt, box, size=46, font=nfont, stroke=1.8, grad=ngrad, shadow=nsh, align='center')
    sp = make_text('Consumo do medidor de arma', 'georgiai.ttf', 16, fill=(238, 238, 242, 127),
                   shadow=(0.6, 0.7, 0.0, (0, 0, 0, 150)), ss=5)
    sp = fit(sp, max_w=162, max_h=18)
    paste(img, sp, 227, 162 + (18 - sp.height) / 2.0)
    save_ui(img, out_dir, '753ed3997c068138-cd9f21d15dd5d413-00002254.png')

    # --- 4a6f8a8c (512x256): textos de ajuda da preparacao / edicao de habilidades ---
    img = blank(512, 256, BANNER_CLEAR)
    help_lines = [
        ((171, 4, 336, 20), 'Selecione o personagem.'),
        ((136, 28, 371, 46), 'Veja o perfil do personagem.'),
        ((152, 52, 356, 68), 'Suba o nível da habilidade.'),
        ((131, 76, 376, 92), 'Salve a habilidade na vaga.'),
        ((206, 101, 301, 118), 'Salvar jogo.'),
        ((206, 124, 301, 142), 'Carregar jogo.'),
        ((136, 148, 371, 166), 'Vá para a tela de opções.'),
        ((161, 173, 346, 190), 'Iniciar fase de ação.'),
        ((141, 196, 366, 212), 'Sair da tela de habilidades.'),
        ((101, 220, 406, 236), 'Escolha o nível de habilidade a subir.'),
    ]
    for box, text in help_lines:
        put_help(img, text, box, size=24)
    save_ui(img, out_dir, '4a6f8a8cc8f111a1-41b1a197de86b752-00002254.png')

    # --- f117a187 (128x256): lista de habilidades da preparacao ---
    img = blank(128, 256, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # icones do topo
    ps_symbol(d, 8, 6, 'triangle', 5.0, 2)
    ps_symbol(d, 24, 6, 'circle', 5.0, 2)
    ps_symbol(d, 40, 6, 'cross', 5.0, 2)
    ps_symbol(d, 56, 6, 'square', 5.0, 2)
    for ch, cx in (('A', 72), ('B', 90)):
        t = make_text(ch, 'arialbd.ttf', 13, fill=(205, 205, 210, 127), stroke=0.8,
                      stroke_fill=(16, 16, 20, 127), ss=5)
        paste(img, t, cx - t.width / 2.0, 6 - t.height / 2.0)
    d.ellipse([101, 1, 115, 11], outline=(200, 170, 90, 127), width=1)
    d.ellipse([105, 4, 111, 8], outline=(200, 170, 90, 127), width=1)
    d.rectangle([121, 3, 127, 6], fill=(168, 46, 34, 127))
    # segunda linha de icones (categoria)
    tan = (196, 166, 98, 127)
    ps_dpad(img, 12, 18, 6.5)
    d.polygon([(30, 15), (34, 15), (34, 20), (42, 21), (42, 23), (30, 23)], fill=tan)
    d.rectangle([50, 16, 60, 22], fill=tan)
    d.rectangle([60, 18, 66, 21], fill=tan)
    d.arc([76, 13, 94, 23], 180, 360, fill=tan, width=2)
    d.ellipse([82, 15, 88, 21], fill=tan)
    d.rectangle([99, 16, 106, 22], fill=tan)
    d.polygon([(106, 17), (114, 19), (106, 21)], fill=tan)
    d.rectangle([2, 27, 22, 33], fill=tan)
    d.rectangle([14, 29, 20, 32], fill=(22, 26, 34, 127))
    d.rectangle([118, 29, 127, 34], fill=(30, 32, 38, 127))

    left = ['NENHUM', 'ESQUIVA', 'SOMBRA', 'CEGAR', 'DESORDEM', 'GUIADO', 'AUTO', 'FÚRIA',
            'GRANADA', 'FACA', 'ESCUDO', 'MORTE', 'PERFEITO', 'BALA1', 'BALA2', 'BALA3',
            'ESCALAR', 'DRAGÃO']
    right = ['CHUTE', 'KUNGFU', 'ESCOPETA', 'PULO', 'TIRO', 'GANCHO', 'CORRER', 'MEDIDOR+',
             'VIDA+', 'ACROBATA', 'ENERGIA']
    for i, t in enumerate(left):
        cy = 42.0 + i * 12
        fill = (226, 91, 89, 127) if i == 0 else GOLD_ACCENT
        sp = make_text(t, 'arialbd.ttf', 13.5, fill=fill, stroke=1.0, stroke_fill=DARK_OUTLINE, ss=5)
        if sp.height > 11:
            sp = fit(sp, max_w=58, max_h=11)
        if sp.width > 58:
            sp = fit_stretch(sp, 58, sp.height)
        paste(img, sp, 32 - sp.width / 2.0, cy - sp.height / 2.0)
    for i, t in enumerate(right):
        cy = 42.0 + i * 12
        sp = make_text(t, 'arialbd.ttf', 13.5, fill=GOLD_ACCENT, stroke=1.0, stroke_fill=DARK_OUTLINE, ss=5)
        if sp.height > 11:
            sp = fit(sp, max_w=58, max_h=11)
        if sp.width > 58:
            sp = fit_stretch(sp, 58, sp.height)
        paste(img, sp, 96.5 - sp.width / 2.0, cy - sp.height / 2.0)
    # barra vermelha e barra azul de selecao
    d.rectangle([69, 174, 113, 177], fill=(168, 46, 34, 127))
    draw_blue_bar(img, 64, 181, 127, 193, bright=0.9)
    for i in range(3):
        cy = 215.5 + i * 16
        sp = make_text('VAGA %d' % (i + 1), 'arialbd.ttf', 15, fill=(205, 205, 214, 127), stroke=1.1,
                       stroke_fill=(28, 28, 32, 127), ss=5)
        sp = fit(sp, max_w=48, max_h=13)
        paste(img, sp, 94.5 - sp.width / 2.0, cy - sp.height / 2.0)
    save_ui(img, out_dir, 'f117a1875fbda2fc-ff91d703b191a8a3-000021d3.png')


def make_controls_screen(out_dir):
    # --- e1e8f239 (512x128): ajuda da tela de controles ---
    img = blank(512, 128, BANNER_CLEAR)
    lines = [
        ((118, 4, 384, 22), 'Restaura as configurações padrão.'),
        ((118, 28, 384, 46), 'Personaliza os botões do controle.'),
        ((97, 53, 405, 70), 'Sai da tela de configuração de botões.'),
    ]
    for box, text in lines:
        put_help(img, text, box, size=24)
    save_ui(img, out_dir, 'e1e8f23984bc1dfd-41b1a197de86b752-00001e54.png')

    # --- 9394adea (256x256): lista de botoes da configuracao ---
    img = blank(256, 256, BANNER_CLEAR)
    # icones dos botoes PS na coluna direita
    for kind, cy in (('circle', 12), ('cross', 36), ('square', 60), ('triangle', 84)):
        ps_button(img, 211, cy, kind, 11.0)
    for lbl, cy in (('L1', 108), ('L2', 132), ('R1', 156), ('R2', 180)):
        ps_bumper(img, 210.5, cy, 37, 18, lbl)
    labels = [
        ((73, 3, 118, 21), 'Tiro'),
        ((40, 27, 151, 45), 'Artes Marciais'),
        ((73, 52, 119, 72), 'Pular'),
        ((41, 75, 148, 94), 'Tempo extra'),
        ((63, 99, 130, 117), 'Hab. A'),
        ((63, 123, 129, 141), 'Hab. B'),
        ((61, 147, 131, 165), 'Mirar'),
        ((3, 171, 189, 192), 'Trocar alvo da mira'),
        ((0, 196, 47, 213), 'AUTO'),
        ((53, 196, 70, 213), '1'),
        ((76, 196, 94, 213), '2'),
        ((100, 196, 118, 213), '3'),
        ((0, 220, 60, 238), 'AUTO'),
        ((118, 220, 235, 238), 'PERSONALIZAR'),
    ]
    for box, text in labels:
        put_item(img, text, box, size=23, align='center')
    save_ui(img, out_dir, '9394adea9d76a2bb-d2749b765d31fc2f-00002213.png')

    # --- c41b42b1 (128x256): Chapter 1..7 -> Capitulo 1..7 ---
    img = blank(128, 256, BANNER_CLEAR)
    for i in range(7):
        y0 = 6 + i * 32
        put_item(img, 'Capítulo %d' % (i + 1), (5, y0, 121, y0 + 22), size=26, font='georgiai.ttf',
                 stroke=0.8, grad=((236, 236, 240, 127), (136, 136, 142, 127)), align='left')
    save_ui(img, out_dir, 'c41b42b1b30a76d9-41b1a197de86b752-000021d4.png')

    # --- 5cab72c1 (512x512): verificacao do memory card (fundo preto) ---
    img = Image.new('RGBA', (512, 512), (0, 0, 0, 127))
    put_help(img, 'Verificando o cartão de memória.', (163, 201, 480, 218), size=23,
             fill=(224, 224, 228, 127), font='pala.ttf')
    put_help(img, 'Não remova o cartão de memória.', (97, 233, 512, 250), size=23,
             fill=(224, 224, 228, 127), font='pala.ttf')
    save_ui(img, out_dir, '5cab72c1dbe201b1-abf3a7218a5764fe-00002653.png')

    # --- 1c21dc3b (128x512): texto japones residual -> Adivinhacao ---
    img = Image.new('RGBA', (128, 512), (0, 0, 0, 127))
    sp = make_text('Adivinhação.', 'pala.ttf', 14, fill=(196, 196, 200, 127), ss=4)
    sp = fit(sp, max_w=120, max_h=14)
    paste(img, sp, 0, 236 + (14 - sp.height) / 2.0)
    save_ui(img, out_dir, '1c21dc3bd54ca1a4-abf3a7218a5764fe-000025d3.png')


def make_ps_prompts(out_dir):
    """Versoes PlayStation pt-BR dos prompts (usadas quando 'Botoes Xbox' esta desligado)."""
    # --- fcaf3ead (1024x32): barra de prompts de menu ---
    img = blank(1024, 32, BANNER_CLEAR)
    draw_prompt_bar(img, 32)
    groups = [
        # (x, itens) ; itens: ('dpad'|'cross'|'triangle'|'circle'|'square', xcentro) ou (texto, x, w)
        [('dpad', 18), ('Escolha', 30, 35), ('cross', 74), ('Confirmar', 85, 44),
         ('triangle', 138), ('Voltar', 148, 30)],
        [('dpad', 207), ('Escolha', 219, 35), ('cross', 263), ('Confirmar', 274, 44),
         ('triangle', 327), ('Sair', 337, 21)],
        [('dpad', 461), ('Escolha', 473, 35), ('cross', 517), ('Confirmar', 528, 46)],
    ]
    for grp in groups:
        for it in grp:
            if it[0] == 'dpad':
                ps_dpad(img, it[1], 19, 8.6)
            elif isinstance(it[0], str) and it[0] in ('cross', 'triangle', 'circle', 'square'):
                ps_button(img, it[1], 19, it[0], 8.0)
            else:
                put_prompt(img, it[0], it[1], 19, it[2], 13)
    save_ui(img, out_dir, 'fcaf3eade846e5fd-62b24b5e301ef8b-00001693.png')

    # --- 3b924883 (1024x64): prompts da preparacao de batalha ---
    img = blank(1024, 64, BANNER_CLEAR)
    draw_prompt_bar(img, 32)
    cy1, cy2 = 18, 43
    def bump_pair(x, cy):
        ps_bumper(img, x, cy, 18, 12, 'L1')
        ps_bumper(img, x + 21, cy, 18, 12, 'R1')
    # linha 1
    bump_pair(69, cy1); put_prompt(img, 'Trocar personagem', 102, cy1, 80, 12.5)
    ps_dpad(img, 192, cy1, 8.6); put_prompt(img, 'Escolha', 203, cy1, 33, 12)
    ps_button(img, 244.5, cy1, 'cross', 8.2); put_prompt(img, 'Confirmar', 255, cy1, 45, 12)
    bump_pair(818, cy1); put_prompt(img, 'Trocar personagem', 851, cy1, 80, 12.5)
    ps_button(img, 941, cy1, 'triangle', 8.2); put_prompt(img, 'Sair', 952, cy1, 20, 12)
    # linha 2
    bump_pair(10, cy2); put_prompt(img, 'Trocar personagem', 45, cy2, 88, 11.5)
    ps_dpad(img, 144, cy2, 8.6); put_prompt(img, 'Escolha', 155, cy2, 35, 11.5)
    ps_button(img, 200, cy2, 'cross', 8.2); put_prompt(img, 'Confirmar', 210, cy2, 41, 11.5)
    ps_button(img, 261.5, cy2, 'triangle', 8.2); put_prompt(img, 'Sair', 272, cy2, 20, 11.5)
    ps_dpad(img, 372, cy2, 8.6); put_prompt(img, 'Escolha', 382, cy2, 36, 11.5)
    ps_button(img, 427, cy2, 'cross', 8.2); put_prompt(img, 'Confirmar', 437, cy2, 45, 11.5)
    ps_button(img, 601, cy2, 'triangle', 8.2); put_prompt(img, 'Sair', 611, cy2, 20, 11.5)
    ps_dpad(img, 833, cy2, 8.6); put_prompt(img, 'Escolha', 843, cy2, 36, 11.5)
    ps_button(img, 888, cy2, 'cross', 8.2); put_prompt(img, 'Confirmar', 898, cy2, 41, 11.5)
    ps_button(img, 949, cy2, 'triangle', 8.2); put_prompt(img, 'Sair', 959, cy2, 20, 11.5)
    save_ui(img, out_dir, '3b924883f4a07781-b13d5882407f0703-00001a93.png')

    # --- molduras de janela de dialogo com "Cancelar" (512x128) ---
    def window_atlas(kind, name, cap_h=32):
        im = blank(512, 128, BANNER_CLEAR)
        lay = Image.new('RGBA', im.size, (0, 0, 0, 0))
        ld = ImageDraw.Draw(lay)
        # fundo azul translucido
        for y in range(8, 88):
            t = (y - 8) / 79.0
            c = (int(22 - 10 * t), int(36 - 16 * t), int(66 - 28 * t), 112)
            ld.line([(4, y), (491, y)], fill=c)
        # faixas douradas
        for y0, h in ((0, 4), (5, 3), (88, 3), (92, 4)):
            for j in range(h):
                k = j / max(1.0, h - 1.0)
                c = (int(140 + 90 * math.sin(math.pi * k)), int(102 + 78 * math.sin(math.pi * k)),
                     int(34 + 62 * math.sin(math.pi * k)), 127)
                ld.line([(0, y0 + j), (496, y0 + j)], fill=c)
            ld.line([(0, y0 + h), (496, y0 + h)], fill=(90, 58, 20, 127))
        # laterais
        ld.rectangle([0, 8, 4, 87], fill=(42, 48, 62, 127))
        ld.rectangle([492, 8, 495, 87], fill=(8, 12, 22, 127))
        im.alpha_composite(lay)
        # barra de selecao azul
        draw_blue_bar(im, 12, 100, 212, 124, bright=0.95)
        if kind == 'triangle':
            ps_button(im, 239.5, 112, 'triangle', 10.4)
        else:
            ps_button(im, 239.5, 112, 'cross', 10.4)
        sp = prompt_label('Cancelar', 56, 15)
        paste(im, sp, 258, 112 - sp.height / 2.0)
        save_ui(im, out_dir, name)
    window_atlas('triangle', 'd00740ffb787cabb-9793d609d3a94aca-00001e53.png')
    window_atlas('cross', 'f2f58ac52812ef61-c4cbd3889b4a09ee-00001e53.png')


def make_extra_textures(out_dir):
    """Bio do Crow, atlas de nomes de habilidades, dialogos e descricao AVOID."""
    # --- 679d735f (512x128): dialogos da preparacao de batalha ---
    img = blank(512, 128, BANNER_CLEAR)
    dlg_fill = (255, 255, 255, 127)
    dlg = [
        ((69, 9, 250, 24), 'Aumentar nível da habilidade?'),
        ((403, 9, 429, 24), 'Sim'),
        ((5, 41, 313, 58), 'Está satisfeito com estas configurações?'),
        ((405, 41, 425, 58), 'Não'),
        ((71, 73, 248, 90), 'Deseja começar?'),
        ((346, 73, 483, 90), 'Voltar uma etapa.'),
        ((54, 105, 199, 119), 'Ir para a tela de salvar.'),
        ((310, 105, 454, 119), 'Ir para a próxima tela.'),
    ]

    def dline(text, box):
        x0, y0, x1, y1 = box
        sp = make_text(text, 'timesi.ttf', 21.0, fill=dlg_fill, ss=5)
        sp = fit_stretch(sp, x1 - x0, y1 - y0)
        paste(img, sp, x0, y0)

    for box, txt in dlg:
        dline(txt, box)
    save_ui(img, out_dir, '679d735f549ad1db-41b1a197de86b752-00001e54.png')

    # --- cfb12d8b (512x256): atlas de nomes de habilidades ---
    img = blank(512, 256, BANNER_CLEAR)

    def sname(text, box, size=23.0):
        x0, y0, x1, y1 = box
        w = max(1, x1 - x0)
        h = max(1, y1 - y0)
        sp = make_text(text, 'times.ttf', size, fill=(236, 236, 236, 127),
                       shadow=(1.6, 1.6, 0.0, (4, 4, 6, 140)), ss=5)
        sp = fit_stretch(sp, w, h)
        paste(img, sp, x0, y0)

    names = [
        ((7, 3, 68, 20), 'ESQUIVA'),
        ((176, 3, 296, 20), 'MORTE FATAL'),
        ((343, 3, 416, 20), 'DRAGÃO'),
        ((8, 27, 140, 44), 'PASSO SOMBRIO'),
        ((176, 27, 332, 44), 'MUNDO PERFEITO'),
        ((7, 51, 128, 68), 'TIRO CEGO'),
        ((176, 51, 261, 68), 'ESCOPETA'),
        ((8, 75, 164, 92), 'TIRO CAÓTICO'),
        ((175, 75, 308, 92), 'TEMPO DE BALA'),
        ((7, 99, 140, 116), 'TIRO GUIADO'),
        ((175, 99, 260, 116), 'GANCHO'),
        ((8, 123, 116, 140), 'AUTOMÁTICO'),
        ((176, 123, 213, 140), 'CORRER'),
        ((8, 147, 56, 164), 'FÚRIA'),
        ((175, 147, 272, 164), 'MEDIDOR+'),
        ((8, 171, 116, 188), 'GRANADA'),
        ((175, 171, 236, 188), 'VIDA+'),
        ((8, 195, 140, 212), 'TIRO DE FACA'),
        ((175, 195, 260, 212), 'ACROBATA'),
        ((8, 219, 164, 236), 'ESCUDO DE ENERGIA'),
        ((176, 219, 320, 236), 'FORÇA DE ENERGIA'),
    ]
    for box, txt in names:
        sname(txt, box)
    save_ui(img, out_dir, 'cfb12d8b6e364c91-efea74855822184b-00002254.png')

    # --- descricoes de habilidades (512x256; tiras de continuacao ficam vazias) ---
    # texto todo desenhado no tile principal (x 3..508, tinta em y 7..~87), como
    # o painel de descricao do jogo exibe ~4 linhas nessa area.
    descs = [
        ('610744cb4ccad471-690f579a3e90aaa3-00002254.png',
         'Habilidade usada para esquivar de todos os ataques inimigos. Quando ativada, '
         'você fica invencível contra todos os ataques inimigos, exceto explosões. '
         'Colete Esquiva 2 para reduzir o consumo do Medidor de Arma.'),
        ('fbd77712a44d8e47-6162c82e9729772f-00002254.png',
         'Habilidade usada para esquivar de todos os ataques inimigos. Quando ativada, '
         'você fica invencível contra todos os ataques inimigos, exceto explosões. '
         'Colete Esquiva 3 para reduzir o consumo do Medidor de Arma.'),
        ('58faf138895d9ca0-7ef99b4a57ad4c35-00002254.png',
         'Habilidade usada para atacar inimigos ao lado. É um ataque de um único disparo, '
         'mas muito útil como Tiro Crítico. Colete Tiro Cego Nv. 2 para reduzir o consumo '
         'do Medidor de Arma e atacar pelas costas.'),
        ('a301ba0488a75bc9-6e01b71e82ea25b4-00002254.png',
         'Vida+ não obtida. Habilidade "periférica" que aumenta o nível máximo do Medidor '
         'de Vida (mesmo que não esteja na Vaga de Habilidade, faz efeito quando obtida).'),
        ('baa545be9351217d-c931354ac8cc1c4f-00002254.png',
         'Medidor+ não obtido. Habilidade "periférica" que aumenta o nível máximo do Medidor '
         'de Arma (mesmo que não esteja na Vaga de Habilidade, faz efeito quando obtido).'),
        ('71282100195ccfed-e8619fff9f4ccde9-00002254.png',
         'Habilidade "periférica" que permite usar o Tempo de Bala (mesmo que não esteja '
         'na Vaga de Habilidade, faz efeito quando obtida). Colete Tempo de Bala 2 para '
         'melhorar a habilidade Tempo de Bala.'),
        ('3b6a77e5023b2a4e-8034bed9218edc36-00002254.png',
         'Habilidade "periférica" de salto (mesmo que não esteja na Vaga de Habilidade, '
         'faz efeito quando obtida). Colete Acrobata 2 para liberar 2 saltos consecutivos.'),
        ('d3fabafb6ccb25af-738a7e05b4eacd3e-00002254.png',
         'Habilidade "periférica" usada para lançar o inimigo para o alto (mesmo que não '
         'esteja na Vaga de Habilidade, faz efeito quando obtida). Inimigos lançados ao ar '
         'podem ser atacados normalmente. Colete Gancho 2 para reduzir o consumo do Medidor '
         'de Arma e lançar o inimigo mais alto.'),
    ]
    for name, txt in descs:
        img = blank(512, 256, BANNER_CLEAR)
        put_paragraph(img, txt, (3, 7, 508, 87), font='times.ttf', max_size=18.5, min_size=13.0,
                      fill=(254, 254, 254, 127), pitch=1.08)
        save_ui(img, out_dir, name)

    # --- 7550fcd9 (512x256): biografia do Crow ---
    img = blank(512, 256, BANNER_CLEAR)
    txt = ('Cuida do trabalho sujo como assassino de aluguel do sindicato criminoso de Papa Tonio. '
           'Atualmente faz parceria com Judas, que lhe ensinou os truques do ofício de assassino. '
           'De descendência irlandesa, mas de nacionalidade italiana. 24 anos. '
           'Um personagem padrão, igualmente hábil no ataque e na defesa.')
    put_paragraph(img, txt, (3, 7, 508, 94), font='times.ttf', max_size=18.5, min_size=13.0,
                  fill=(254, 254, 254, 127), pitch=1.08)
    save_ui(img, out_dir, '7550fcd9eaf03eee-8f6bd3e64f63de31-00002254.png')

    # --- 720e5479 (512x256): aviso de vaga de habilidade vazia ---
    img = blank(512, 256, BANNER_CLEAR)
    msg = 'A vaga de habilidade está vazia.'
    sz = 19.5
    while sz > 12:
        sp = make_text(msg, 'times.ttf', sz, fill=(254, 254, 254, 127), ss=4)
        if sp.width <= 247:
            break
        sz -= 0.5
    paste(img, sp, 3, 7)
    save_ui(img, out_dir, '720e547905c7010e-f88ca06d95591d83-00002254.png')

    # --- de0c8986 (512x256): aviso "habilidade nao definida" ---
    img = blank(512, 256, BANNER_CLEAR)
    paste(img, make_text('Habilidade não definida.', 'times.ttf', 19.5, fill=(254, 254, 254, 127), ss=4), 3, 7)
    save_ui(img, out_dir, 'de0c8986d3181410-160d18cedf0a36ee-00002254.png')

    # --- f0fa05be (128x128): menu de modos (DESAFIO/ATAQUE/TUTORIAL/BATALHA LIVRE/SAIR) ---
    img = blank(128, 128, BANNER_CLEAR)
    mode_items = [
        ((6, 3, 122, 21), 'DESAFIO'),
        ((24, 27, 104, 45), 'ATAQUE'),
        ((15, 51, 114, 69), 'TUTORIAL'),
        ((0, 75, 128, 93), 'BATALHA LIVRE'),
        ((40, 99, 88, 117), 'SAIR'),
    ]
    for box, txt in mode_items:
        put_item(img, txt, box, size=22, font='timesbi.ttf', stroke=1.25,
                 grad=((238, 238, 240, 127), (128, 128, 134, 127)),
                 shadow=(1.3, 1.4, 0, (0, 0, 0, 150)), align='center')
    save_ui(img, out_dir, 'f0fa05be8f210094-117518666d44f6a4-00001dd4.png')

    # --- c63d5d6f (512x64): linhas de ajuda "Selecione o modo de jogo." / "Selecione a fase." ---
    img = blank(512, 64, BANNER_CLEAR)
    put_help(img, 'Selecione o modo de jogo.', (100, 6, 408, 26), size=23)
    put_help(img, 'Selecione a fase.', (150, 38, 358, 58), size=23)
    save_ui(img, out_dir, 'c63d5d6f6a3c7f8d-41b1a197de86b752-00001a54.png')

    # --- 6ce30b96 (512x64): "Sair do modo? Sim Nao" + "E esta a fase que voce deseja jogar?" ---
    img = blank(512, 64, BANNER_CLEAR)
    put_help(img, 'Sair do modo?', (118, 2, 242, 21), size=21)
    put_help(img, 'Sim', (368, 3, 426, 20), size=21)
    put_help(img, 'Não', (436, 3, 496, 20), size=21)
    put_help(img, 'É esta a fase que você deseja jogar?', (4, 27, 362, 47), size=21)
    save_ui(img, out_dir, '6ce30b96b96717a-41b1a197de86b752-00001a54.png')

    # --- 2cb3e918 (512x128): cabecalho + ajuda "SELECIONE A DIFICULDADE." / "SELECIONE O MODO DE JOGO." ---
    img = blank(512, 128, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    gold_hline(d, 0, 418, 0)
    gold_hline(d, 176, 417, 10)
    gold_hline(d, 0, 238, 16)
    gold_hline(d, 0, 414, 26)
    d.rectangle([142, 32, 369, 48], fill=(34, 44, 76, 80))
    put_item(img, 'SELECIONE A DIFICULDADE.', (4, 66, 372, 95), size=30, font='timesbi.ttf',
             stroke=1.4, align='left')
    put_item(img, 'SELECIONE O MODO DE JOGO.', (4, 98, 372, 127), size=30, font='timesbi.ttf',
             stroke=1.4, align='left')
    save_ui(img, out_dir, '2cb3e91815316dfb-14226d3bd5834d0d-00001e53.png')

    # --- 947ceb39 (512x512): titulos dos tutoriais na lista ---
    img = blank(512, 512, BANNER_CLEAR)
    tut_fill = (226, 228, 234, 127)
    tsh = (0.8, 1.0, 0, (0, 0, 0, 140))
    put_lines(img, ['Tutorial de Configuração', 'Padrão'], (56, 18, 294, 62), size=21,
              font='timesbi.ttf', stroke=0.7, fill=tut_fill, align='left', gap=1.0)
    put_lines(img, ['Tutorial de Configuração', 'Padrão (Dragon)'], (56, 98, 294, 145), size=21,
              font='timesbi.ttf', stroke=0.7, fill=tut_fill, align='left', gap=1.0)
    save_ui(img, out_dir, '947ceb3963b08080-cd05856b3a9be6f7-00002654.png')

    # --- 8b1bd7ab (512x256): atlas de titulos/rotulos de modo e resultado ---
    img = blank(512, 256, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    heads = [
        ((12, 3, 456, 27), 'ESTANDE DE TIRO SUBTERRÂNEO'),
        ((12, 35, 400, 58), 'SELECIONE A FASE DE DESAFIO'),
        ((12, 67, 342, 89), 'SELECIONE A FASE DE ATAQUE'),
        ((12, 99, 272, 121), 'SELECIONE O TUTORIAL'),
        ((12, 131, 415, 154), 'SELECIONE A FASE DE BATALHA LIVRE'),
    ]
    for box, txt in heads:
        put_item(img, txt, box, size=26, font='timesbi.ttf', stroke=1.2, align='left')
    # icone: seta laranja (chevron para cima)
    d.polygon([(16, 166), (26, 176), (22, 185), (16, 178), (10, 185), (6, 176)], fill=(196, 112, 44, 127))
    d.line([(16, 168), (23, 175)], fill=(240, 164, 80, 127), width=1)
    # luas (3 medalhas): laranja, prata, ouro
    for cx, col, hi in ((48, (170, 92, 40, 127), (226, 150, 76, 127)),
                        (80, (120, 126, 140, 127), (206, 212, 224, 127)),
                        (112, (150, 132, 62, 127), (226, 204, 118, 127))):
        d.ellipse([cx - 12, 164, cx + 12, 188], fill=(14, 16, 24, 127), outline=(0, 0, 0, 127))
        d.ellipse([cx - 10, 166, cx + 10, 186], fill=col)
        d.ellipse([cx - 2, 165, cx + 11, 186], fill=(16, 24, 48, 127))
        d.ellipse([cx - 7, 170, cx - 1, 176], fill=hi)

    def red_lbl(text, box):
        put_item(img, text, box, size=18, font='timesbi.ttf', stroke=0.8,
                 fill=(216, 96, 85, 127), shadow=(0.8, 0.9, 0, (0, 0, 0, 150)))
    red_lbl('ABATES', (133, 172, 192, 191))
    for ch, (x0, y0, x1, y1) in zip('0123456789', [
            (225, 176, 236, 192), (241, 176, 249, 192), (257, 176, 269, 192),
            (273, 176, 284, 192), (289, 176, 300, 192), (305, 176, 317, 192),
            (321, 176, 332, 192), (337, 176, 348, 192), (353, 176, 365, 192),
            (369, 176, 381, 192)]):
        red_lbl(ch, (x0, y0, x1, y1))
    put_item(img, 'EX', (385, 176, 414, 192), size=18, font='timesbi.ttf', stroke=0.8,
             fill=(246, 246, 246, 127), shadow=(0.8, 0.9, 0, (0, 0, 0, 150)))
    red_lbl('CONCLUÍDO', (5, 199, 80, 217))
    red_lbl('TAXA DE ABATES', (102, 198, 204, 216))
    for ch, (x0, y0, x1, y1) in zip('0123456789', [
            (245, 198, 258, 214), (271, 198, 280, 214), (293, 198, 306, 214),
            (317, 198, 330, 214), (341, 198, 354, 214), (365, 198, 378, 214),
            (390, 198, 402, 214), (413, 198, 426, 214), (437, 198, 450, 214),
            (462, 198, 474, 214)]):
        red_lbl(ch, (x0, y0, x1, y1))
    put_item(img, 'FASE', (6, 230, 73, 248), size=18, font='timesbi.ttf', stroke=0.8,
             fill=(246, 246, 246, 127), shadow=(0.8, 0.9, 0, (0, 0, 0, 150)))
    red_lbl('COMBO MÁX.', (101, 230, 222, 248))
    red_lbl('TAXA CRÍTICA', (229, 230, 342, 248))
    red_lbl('TEMPO GASTO', (357, 230, 476, 248))
    save_ui(img, out_dir, '8b1bd7abd1106459-aa113b6174eb87f3-00002253.png')

    # --- 6ed9d61c (512x512): objetivos "Derrote N inimigos!" (12 linhas, passo 40 px) ---
    img = blank(512, 512, BANNER_CLEAR)
    goal_n = [180, 190, 220, 230, 240, 260, 280, 320, 350, 256, 80, 1000]
    for i, n in enumerate(goal_n):
        sp = make_text('Derrote %d inimigos!' % n, 'timesi.ttf', 22.5,
                       fill=(255, 255, 255, 127), ss=5)
        paste(img, sp, 64, 15 + 40 * i)
    save_ui(img, out_dir, '6ed9d61c10fe14bc-4c627f09c26c6449-00002654.png')


def _dlg_line(img, text, box, size=21.0, fill=(255, 255, 255, 127)):
    """Linha de dialogo (Times italico) esticada na caixa original do atlas."""
    x0, y0, x1, y1 = box
    sp = make_text(text, 'timesi.ttf', size, fill=fill, ss=5)
    sp = fit_stretch(sp, x1 - x0, y1 - y0)
    paste(img, sp, x0, y0)


def _moon_medal(img, box, bright, base, dark):
    """Medalha de lua crescente (arte propria) no retangulo box."""
    x0, y0, x1, y1 = box
    S = 4
    W, H = (x1 - x0) * S, (y1 - y0) * S
    lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    cx, cy = W * 0.5, H * 0.5
    r = min(W, H) * 0.47
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=base + (127,), outline=dark + (127,))
    r2 = r * 0.78
    d.ellipse([cx - r2, cy - r2, cx + r2, cy + r2], fill=(16, 20, 34, 127), outline=dark + (127,))
    # lua crescente: disco claro menos um disco deslocado
    mr = r2 * 0.78
    mx, my = cx - r2 * 0.12, cy
    d.ellipse([mx - mr, my - mr, mx + mr, my + mr], fill=bright + (127,))
    ox = mx + mr * 0.52
    d.ellipse([ox - mr, my - mr, ox + mr, my + mr], fill=(16, 20, 34, 127))
    # estrelas
    for sx, sy, sr in ((cx + r2 * 0.42, cy - r2 * 0.35, r2 * 0.14),
                       (cx + r2 * 0.30, cy + r2 * 0.42, r2 * 0.10)):
        d.ellipse([sx - sr, sy - sr, sx + sr, sy + sr], fill=bright + (127,))
    lay = lay.resize((x1 - x0, y1 - y0), Image.LANCZOS)
    paste(img, lay, x0, y0)


def _rank_badge(img, letter, box, outline, size=34):
    x0, y0, x1, y1 = box
    sp = make_text(letter, 'timesbi.ttf', size,
                   grad=((246, 246, 250, 127), (128, 128, 138, 127)),
                   stroke=2.1, stroke_fill=outline + (127,),
                   shadow=(0.7, 0.9, 0.5, (0, 0, 0, 170)), ss=5)
    sp = fit_stretch(sp, x1 - x0, y1 - y0)
    paste(img, sp, x0, y0)


def make_pause_result_textures(out_dir):
    """Pausa, dialogo de confirmacao, resultado da fase e atlas de fontes."""
    # --- 2d436f22 (256x64): titulo PAUSA + brilho verde-agua ---
    img = blank(256, 64, BANNER_CLEAR)
    xs = np.arange(256, dtype=float)
    fade = np.clip(np.minimum(xs, 255.0 - xs) / 22.0, 0.0, 1.0)
    hprof = (0.35 + 0.65 * fade) * (0.72 + 0.28 * np.exp(-((xs - 128.0) / 75.0) ** 2))
    arr = np.zeros((64, 256, 4), dtype=np.uint8)
    for i, y in enumerate(range(58, 64)):
        vprof = (0.55, 0.95, 1.0, 1.0, 0.8, 0.45)[i]
        arr[y, :, 0] = 3
        arr[y, :, 1] = 138
        arr[y, :, 2] = 135
        arr[y, :, 3] = np.clip(105 * hprof * vprof, 0, 127).astype(np.uint8)
    img.alpha_composite(Image.fromarray(arr, 'RGBA'))
    put_item(img, 'PAUSA', (24, 10, 231, 54), size=60, font='timesbi.ttf', stroke=1.7,
             grad=((248, 248, 252, 127), (118, 120, 132, 127)),
             shadow=(1.2, 1.6, 0.8, (0, 0, 0, 190)), align='center')
    save_ui(img, out_dir, '2d436f22d27359c2-77cfde0fa95b5e5c-00001a13.png')

    # --- 18406156 (256x128): menu de pausa (SAIR / REINICIAR / VOLTAR AO MENU) ---
    img = blank(256, 128, BANNER_CLEAR)
    # barra azul de selecao (arte propria) na mesma faixa da original
    draw_blue_bar(img, 1, 100, 248, 125, bright=1.0)
    for box, txt in (((103, 7, 154, 25), 'SAIR'),
                     ((83, 39, 174, 57), 'REINICIAR'),
                     ((40, 71, 217, 89), 'VOLTAR AO MENU')):
        put_item(img, txt, box, size=23, font='timesbi.ttf', stroke=1.0, align='center')
    save_ui(img, out_dir, '184061562adad5b7-e010df1800fc5ed7-00001e13.png')

    # --- b1c27c5a (512x128): dialogo de confirmacao da pausa ---
    img = blank(512, 128, BANNER_CLEAR)
    _dlg_line(img, 'Repetir?', (213, 4, 301, 22))
    _dlg_line(img, 'Sim', (195, 30, 222, 43))
    _dlg_line(img, 'Não', (294, 30, 314, 43))
    _dlg_line(img, 'Voltar à seleção de fase?', (129, 52, 385, 70))
    save_ui(img, out_dir, 'b1c27c5a69c7aa2a-41b1a197de86b752-00001e54.png')

    # --- 7833f089 (256x64): titulo RESULTADO + linhas douradas + faixa cinza ---
    img = blank(256, 64, BANNER_CLEAR)
    d = ImageDraw.Draw(img)
    # bracket dourado sob o titulo (arte propria)
    gold_hline(d, 4, 105, 27)
    gold_hline(d, 5, 104, 38)
    d.rectangle([112, 27, 121, 29], fill=(236, 204, 118, 127))
    d.rectangle([112, 30, 121, 36], fill=(26, 42, 68, 127))
    d.rectangle([112, 30, 113, 36], fill=(196, 156, 74, 127))
    d.rectangle([120, 30, 121, 36], fill=(196, 156, 74, 127))
    # linha divisoria larga
    for y, c in ((43, (221, 210, 102, 127)), (44, (253, 231, 153, 127)),
                 (45, (253, 231, 153, 127)), (46, (130, 52, 6, 127))):
        d.line([(2, y), (254, y)], fill=c)
    # faixa cinza em degradê (arte propria)
    bar = np.zeros((12, 234, 4), dtype=np.uint8)
    for i in range(234):
        t = i / 233.0
        if i < 221:
            a = 120 * (1.0 - 0.55 * t)
        else:
            a = 120 * 0.45 * (1.0 - (i - 221) / 12.0)
        bar[:, i, 0] = int(208 - 132 * t)
        bar[:, i, 1] = int(212 - 124 * t)
        bar[:, i, 2] = int(220 - 112 * t)
        bar[:, i, 3] = int(max(0, a))
    img.alpha_composite(Image.fromarray(bar, 'RGBA'), (2, 49))
    put_item(img, 'RESULTADO', (2, 1, 220, 25), size=35, font='timesbi.ttf', stroke=1.4,
             align='left')
    save_ui(img, out_dir, '7833f089143c4ad-a945fca1e9a0f48-00001a13.png')

    # --- a8a7d987 (512x64): dialogo de resultado ---
    img = blank(512, 64, BANNER_CLEAR)
    _dlg_line(img, 'Repetir?', (116, 8, 205, 26))
    _dlg_line(img, 'Sim', (403, 10, 430, 23))
    _dlg_line(img, 'Voltar à seleção de personagem.', (15, 41, 302, 56))
    _dlg_line(img, 'Não', (405, 42, 426, 55))
    save_ui(img, out_dir, 'a8a7d98797015434-41b1a197de86b752-00001a54.png')

    # --- 183e7149 (256x256): atlas do resultado (glifos, digitos, palavras, ranks, luas) ---
    img = blank(256, 256, BANNER_CLEAR)
    g_grad = ((242, 242, 248, 127), (146, 146, 158, 127))
    g_stroke = (10, 10, 16, 127)

    def glyph(ch, box, grad=g_grad, stroke=0.8, stroke_fill=g_stroke, shadow=None, size=27):
        x0, y0, x1, y1 = box
        sp = make_text(ch, 'timesbi.ttf', size, grad=grad, stroke=stroke,
                       stroke_fill=stroke_fill, shadow=shadow, ss=5)
        sp = fit_stretch(sp, x1 - x0, y1 - y0)
        paste(img, sp, x0, y0)

    # linha 1: A..P (indices 0..15)
    row1 = 'ABCDEFGHIJKLMNOP'
    boxes1 = [(1, 3, 13, 18), (17, 4, 28, 18), (33, 3, 44, 18), (49, 4, 61, 18),
              (65, 4, 76, 18), (80, 4, 92, 18), (97, 3, 108, 18), (113, 4, 126, 18),
              (129, 4, 138, 18), (145, 4, 155, 18), (161, 4, 173, 18), (177, 4, 187, 18),
              (193, 4, 207, 18), (209, 4, 222, 18), (225, 3, 236, 18), (240, 4, 252, 18)]
    for ch, box in zip(row1, boxes1):
        glyph(ch, box)
    # linha 2: Q..Z (16..25) + acentos (26..31) - celulas 28 e 31 viram C-cedilha e A-til
    row2 = 'QRSTUVWXYZ'
    boxes2 = [(1, 25, 12, 43), (17, 26, 28, 40), (33, 25, 43, 40), (49, 26, 59, 40),
              (65, 26, 77, 40), (81, 26, 93, 40), (97, 26, 112, 40), (113, 26, 125, 40),
              (129, 26, 140, 40), (145, 26, 157, 40)]
    for ch, box in zip(row2, boxes2):
        glyph(ch, box, size=26)
    for ch, box in zip(('À', 'Á', 'Ç', 'Í', 'Ó', 'Ã'),
                       ((161, 22, 173, 40), (177, 22, 189, 40), (193, 23, 205, 43),
                        (209, 22, 218, 40), (225, 22, 236, 40), (241, 22, 252, 40))):
        glyph(ch, box, size=26)
    # linha 3: acentos e pontuacao (32..38; celula 38 vira O-circunflexo)
    for ch, box in zip(('É', '-', '.', "'", 'Â', 'Ú', 'Ô'),
                       ((1, 44, 12, 62), (16, 53, 23, 58), (32, 56, 38, 62),
                        (49, 47, 54, 55), (65, 44, 77, 62), (81, 44, 92, 62),
                        (97, 44, 110, 62))):
        glyph(ch, box, size=26)

    # digitos cinza: 1..9,0,:,% (celulas de 16 px)
    gray_grad = ((250, 250, 252, 127), (150, 150, 162, 127))
    dg = '1234567890'
    gray_boxes = [(2, 117, 13, 135), (17, 117, 32, 135), (34, 117, 47, 135),
                  (49, 117, 63, 135), (66, 117, 80, 135), (82, 117, 96, 135),
                  (98, 117, 111, 135), (113, 117, 128, 135), (130, 117, 144, 135),
                  (146, 117, 159, 135)]
    for ch, box in zip(dg, gray_boxes):
        glyph(ch, box, grad=gray_grad, stroke=0.6, stroke_fill=(8, 8, 12, 127), size=27)
    glyph(':', (163, 119, 172, 133), grad=gray_grad, stroke=0.6, stroke_fill=(8, 8, 12, 127), size=27)
    glyph('%', (177, 116, 192, 137), grad=gray_grad, stroke=0.6, stroke_fill=(8, 8, 12, 127), size=27)

    # digitos dourados grandes
    gold_grad = ((251, 206, 106, 127), (158, 104, 48, 127))
    gold_boxes = [(3, 141, 16, 166), (23, 141, 42, 166), (46, 141, 63, 166),
                  (68, 141, 85, 166), (90, 141, 108, 166), (112, 141, 130, 166),
                  (135, 141, 152, 166), (156, 141, 174, 166), (178, 141, 196, 166),
                  (200, 141, 218, 166)]
    for ch, box in zip(dg, gold_boxes):
        glyph(ch, box, grad=gold_grad, stroke=0.8, stroke_fill=(32, 20, 8, 127),
              shadow=(0.8, 1.0, 0.0, (0, 0, 0, 160)), size=35)

    # luas/medalhas
    _moon_medal(img, (177, 45, 201, 70), (238, 206, 110), (168, 128, 50), (80, 58, 22))
    _moon_medal(img, (203, 45, 227, 70), (232, 238, 248), (150, 162, 180), (66, 76, 96))
    _moon_medal(img, (229, 45, 253, 70), (232, 166, 98), (158, 96, 50), (82, 44, 24))

    # palavras grandes (arte propria, gradientes dourados)
    def word(text, box, grad, stroke=1.3, stroke_fill=(48, 32, 12, 127)):
        x0, y0, x1, y1 = box
        sp = make_text(text, 'timesbi.ttf', 34, grad=grad, stroke=stroke,
                       stroke_fill=stroke_fill, shadow=(1.0, 1.2, 0.0, (0, 0, 0, 170)), ss=5)
        sp = fit_stretch(sp, x1 - x0, y1 - y0)
        paste(img, sp, x0, y0)

    pale_gold = ((248, 236, 166, 127), (190, 164, 98, 127))
    copper = ((252, 230, 152, 127), (230, 160, 94, 127))
    amber = ((250, 216, 108, 127), (230, 146, 76, 127))
    word('CLASSIFICAÇÃO', (0, 67, 168, 88), pale_gold)
    word('PONTOS DE PERÍCIA', (0, 89, 191, 114), copper)
    word('OBTEVE!!', (1, 191, 73, 212), amber)
    word('CONCLUÍDO!', (1, 213, 133, 234), amber)
    word('NOVO RECORDE!!', (0, 235, 196, 256), amber)

    # selos de rank S A B / C D E (arte propria)
    _rank_badge(img, 'S', (171, 170, 195, 196), (198, 158, 62))
    _rank_badge(img, 'A', (198, 171, 223, 196), (120, 150, 198))
    _rank_badge(img, 'B', (228, 171, 251, 196), (190, 120, 68))
    _rank_badge(img, 'C', (171, 198, 195, 225), (182, 90, 58))
    _rank_badge(img, 'D', (197, 199, 223, 224), (152, 110, 192))
    _rank_badge(img, 'E', (227, 199, 251, 224), (92, 140, 198))
    save_ui(img, out_dir, '183e71490a7f96d-3861a150ffa13698-00002213.png')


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
    make_title_menu(out_dir)
    make_option_screen(out_dir)
    make_save_load(out_dir)
    make_prep_screen(out_dir)
    make_controls_screen(out_dir)
    make_ps_prompts(out_dir)
    make_extra_textures(out_dir)
    make_pause_result_textures(out_dir)
    files = sorted(f for f in os.listdir(out_dir) if f.endswith('.png'))
    print('pack pt-BR: %d texturas em %s' % (len(files), out_dir))
    for f in files:
        print('  ' + f)
    if args.Preview:
        write_previews(out_dir, args.Preview)
        print('previews em ' + args.Preview)


if __name__ == '__main__':
    main()
