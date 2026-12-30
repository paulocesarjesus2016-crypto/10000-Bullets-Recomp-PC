# -*- coding: utf-8 -*-
"""Arte HD propria dos cards Clube, Club Orchidea e Estande (complementa paint_art.py)."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from paint_art import (W, H, K, C, layer, comp, rect, poly, ell, line, catmull, gpoly, soft,
                       leaf, soft_ellipse, fbm, vgrad_arr, base_from_arr, add_fbm, radial, finish,
                       paint_mansion)


def screen_layer(base, lay, amount=1.0):
    """Compoe camada RGBA em modo screen (luz aditiva) preservando alpha 0 do fundo."""
    b = np.asarray(base.convert('RGB'), np.float32) / 255.0
    la = np.asarray(lay, np.float32) / 255.0
    s = la[..., :3] * (la[..., 3:4] * amount)
    out = 1.0 - (1.0 - b) * (1.0 - np.clip(s, 0, 1))
    rgb = Image.fromarray(np.clip(out * 255.0, 0, 255).astype(np.uint8), 'RGB')
    base.paste(rgb.convert('RGBA'), (0, 0))


def floor_grid(lay, pts_v, ys, color, width=0.35):
    d = ImageDraw.Draw(lay)
    for xb, xt in pts_v:
        line(d, [(xb, ys[0]), (xt, ys[-1])], color, width)
    for y in ys:
        line(d, [(0, y), (216, y)], color, width)


# ===========================================================================
# CLUBE (hub Japao) - boate escura com lasers coloridos
# ===========================================================================
def paint_club():
    stops = [
        (0.00, (8, 9, 20)),
        (0.18, (16, 12, 32)),
        (0.45, (30, 18, 48)),
        (0.68, (26, 18, 42)),
        (0.84, (12, 12, 26)),
        (1.00, (5, 5, 12)),
    ]
    arr = add_fbm(vgrad_arr(stops), 6, 6, 301)
    base = base_from_arr(arr)

    # ---- teto escuro com vigas e luminarias pendentes ----
    gpoly(base, [(-2, -2), (218, -2), (218, 12), (150, 15), (60, 15), (-2, 12)],
          (5, 6, 14), (14, 12, 26), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    for x in (18, 54, 96, 138, 178):
        line(d, [(x, 0), (x + 2, 13)], (26, 24, 44, 255), 0.8)
    # lustres pendentes
    for (cx, cy, r) in ((22, 13, 4.2), (58, 17, 5.0), (98, 15, 5.6), (136, 17, 4.8), (176, 14, 4.0)):
        line(d, [(cx, 10), (cx, cy - r + 1)], (8, 8, 15, 255), 0.4)
        ell(d, cx - r, cy - r * 0.75, cx + r, cy + r * 0.75, (7, 8, 16, 255))
        ell(d, cx - r * 0.72, cy - r * 0.5, cx + r * 0.72, cy + r * 0.3, (32, 22, 42, 255))
    comp(base, lay, blur=0.35)

    # ---- painel de luzes ambar a esquerda (blocos de vidro) ----
    px0, py0, px1, py1 = 1.5, 15, 42, 86
    gpoly(base, [(px0, py0), (px1, py0), (px1, py1), (px0, py1)], (30, 18, 20), (16, 10, 16), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    cols, rows = 4, 7
    cw = (px1 - px0 - 4) / cols
    ch = (py1 - py0 - 4) / rows
    for r in range(rows):
        for c in range(cols):
            x = px0 + 2 + c * cw + 0.4
            y = py0 + 2 + r * ch + 0.4
            warm = 1.0 - 0.45 * (r / rows) - 0.15 * (c / cols)
            col = (int(255 * warm), int(168 * warm), int(70 * warm), 255)
            rect(d, x, y, x + cw - 0.8, y + ch - 0.8, col)
            rect(d, x + 0.5, y + 0.5, x + cw - 1.3, y + ch - 1.8, (int(255 * warm), int(200 * warm), int(110 * warm), 255))
    comp(base, lay, blur=0.55)
    lay = layer(); d = ImageDraw.Draw(lay)
    for c in range(cols + 1):
        x = px0 + 2 + c * cw
        line(d, [(x, py0 + 2), (x, py1 - 2)], (16, 10, 12, 255), 0.55)
    for r in range(rows + 1):
        y = py0 + 2 + r * ch
        line(d, [(px0 + 2, y), (px1 - 2, y)], (16, 10, 12, 255), 0.55)
    line(d, [(px0, py0), (px1, py0)], (40, 26, 20, 255), 0.8)
    line(d, [(px0, py1), (px1, py1)], (12, 9, 14, 255), 1.0)
    comp(base, lay, blur=0.25)
    soft_ellipse(base, -12, 10, 60, 100, (255, 150, 60), sigma=10, alpha=55)

    # ---- bar ao fundo: parede, prateleiras iluminadas, balcao ----
    gpoly(base, [(46, 22), (158, 22), (158, 84), (46, 84)], (24, 15, 30), (16, 11, 24), 'v')
    # prateleiras retroiluminadas
    for row, (ya, yb) in enumerate([(36, 46), (49, 59), (62, 72)]):
        gpoly(base, [(50, ya), (156, ya), (156, yb), (50, yb)], (255, 190, 96), (168, 86, 38), 'v')
        soft_ellipse(base, 48, ya - 3, 158, yb + 3, (255, 176, 84), sigma=3.0, alpha=70)
    # garrafas nas prateleiras (silhuetas escuras com brilho)
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(31)
    for row, (ya, yb) in enumerate([(36, 46), (49, 59), (62, 72)]):
        x = 52.0 + row * 1.4
        while x < 153:
            bw = rnd.uniform(1.5, 2.6)
            bh = rnd.uniform(5.5, (yb - ya) - 0.6)
            bot = yb - 0.5
            top = bot - bh
            body_col = rnd.choice([(46, 24, 18), (62, 34, 20), (34, 22, 28), (72, 40, 22), (30, 18, 14)])
            rect(d, x, top + bh * 0.3, x + bw, bot, body_col + (255,))
            rect(d, x + bw * 0.32, top, x + bw * 0.68, top + bh * 0.32, body_col + (255,))
            line(d, [(x + 0.45, top + bh * 0.35), (x + 0.45, bot - 0.5)], (255, 205, 130, 175), 0.28)
            x += bw + rnd.uniform(1.3, 3.4)
    # prateleiras/estrutura escura
    for y in (34, 47, 60, 73):
        line(d, [(48, y), (158, y)], (20, 12, 18, 255), 0.7)
    for x in (49, 76, 104, 131, 157):
        line(d, [(x, 30), (x, 76)], (22, 14, 20, 255), 0.55)
    comp(base, lay, blur=0.2)

    # balcao do bar
    gpoly(base, [(44, 76), (160, 76), (160, 82), (44, 82)], (96, 58, 34), (44, 26, 22), 'v')
    gpoly(base, [(44, 75.4), (160, 75.4), (160, 77.2), (44, 77.2)], (232, 170, 96), (150, 92, 48), 'v')
    gpoly(base, [(48, 82), (156, 82), (156, 94), (48, 94)], (28, 22, 38), (12, 12, 22), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    for x in range(56, 152, 12):
        line(d, [(x, 83), (x, 93)], (48, 40, 60, 235), 0.4)
    line(d, [(48, 83.2), (156, 83.2)], (120, 92, 90, 150), 0.35)
    comp(base, lay, blur=0.25)
    soft_ellipse(base, 54, 70, 152, 82, (255, 170, 84), sigma=4.0, alpha=60)

    # ---- janelas altas e frias a direita ----
    gpoly(base, [(160, 10), (213, 7), (213, 94), (160, 90)], (104, 150, 214), (196, 226, 250), 'v')
    gpoly(base, [(163, 14), (209, 11), (209, 88), (163, 86)], (150, 196, 240), (238, 246, 255), 'd1')
    lay = layer(); d = ImageDraw.Draw(lay)
    for x in (172, 185, 198, 209):
        line(d, [(x, 8), (x, 92)], (14, 16, 30, 255), 1.1)
    for y in (30, 58, 86):
        line(d, [(160, y), (213, y - 1.5)], (16, 18, 32, 255), 0.9)
    line(d, [(159, 8), (159, 94)], (8, 9, 18, 255), 1.6)
    comp(base, lay, blur=0.3)
    soft_ellipse(base, 152, 2, 222, 100, (150, 205, 255), sigma=10, alpha=70)
    # feixes de luz entrando das janelas
    lay = layer(); d = ImageDraw.Draw(lay)
    poly(d, [(214, 14), (214, 74), (120, 116), (96, 112)], (170, 210, 255, 28))
    poly(d, [(214, 30), (214, 88), (150, 110), (136, 106)], (170, 215, 255, 22))
    comp(base, lay, blur=3.0)

    # ---- piso escuro e reflexos ----
    gpoly(base, [(0, 92), (216, 88), (216, 136), (0, 136)], (20, 18, 42), (5, 5, 11), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    floor_grid(lay, [(x, 108 + (x - 108) * 0.55) for x in range(0, 217, 27)], (98, 106, 118, 133), (44, 42, 72, 110), 0.3)
    comp(base, lay, blur=0.4)
    # reflexo quente do bar
    soft_ellipse(base, 52, 92, 154, 130, (190, 110, 50), sigma=8, alpha=64)
    # reflexo frio das janelas
    lay = layer(); d = ImageDraw.Draw(lay)
    for x in (166, 176, 188, 200):
        poly(d, [(x, 90), (x + 6, 90), (x + 10, 133), (x - 6, 133)], (150, 205, 255, 40))
    comp(base, lay, blur=2.4)

    # ---- lasers: leque saindo do teto ----
    cols = [(0, 255, 255), (0, 220, 235), (255, 60, 210), (255, 120, 180), (130, 255, 140),
            (170, 90, 255), (0, 240, 200), (255, 40, 150), (90, 170, 255), (255, 90, 230),
            (0, 255, 220), (255, 150, 60)]
    origins = [(72, 14), (84, 9), (96, 16), (64, 20)]
    lay_glow = layer(); dg = ImageDraw.Draw(lay_glow)
    lay_core = layer(); dc = ImageDraw.Draw(lay_core)
    rnd = random.Random(77)
    targets = [(4, 110), (16, 92), (30, 118), (44, 100), (58, 126), (70, 104), (86, 122), (100, 112),
               (116, 126), (132, 108), (150, 120), (164, 100), (178, 124), (194, 106), (212, 118),
               (8, 70), (208, 64), (40, 84), (172, 82), (120, 96)]
    for i, (tx, ty) in enumerate(targets):
        ox, oy = origins[i % len(origins)]
        col = cols[i % len(cols)]
        col2 = (min(255, col[0] + 30), min(255, col[1] + 25), min(255, col[2] + 25))
        dg.line([(ox * K, oy * K), (tx * K, ty * K)], fill=col + (175,), width=int(3.4 * K))
        dc.line([(ox * K, oy * K), (tx * K, ty * K)], fill=col2 + (245,), width=int(0.95 * K))
    lay_glow = lay_glow.filter(ImageFilter.GaussianBlur(3.0 * K))
    lay_core = lay_core.filter(ImageFilter.GaussianBlur(0.35 * K))
    screen_layer(base, lay_glow, 0.85)
    screen_layer(base, lay_core, 1.0)
    # brilho das fontes
    lay = layer(); d = ImageDraw.Draw(lay)
    for (ox, oy) in origins:
        ell(d, ox - 4, oy - 3, ox + 4, oy + 3, (255, 240, 255, 130))
    comp(base, lay, blur=3.5)
    # reflexos verticais dos lasers no piso
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(90)
    for i in range(34):
        x = rnd.uniform(8, 208); y0 = rnd.uniform(97, 108); y1 = y0 + rnd.uniform(10, 26)
        col = cols[rnd.randrange(len(cols))]
        line(d, [(x, y0), (x + rnd.uniform(-3, 3), y1)], col + (70,), rnd.uniform(0.6, 1.4))
    lay = lay.filter(ImageFilter.GaussianBlur(0.9 * K))
    screen_layer(base, lay, 0.55)

    # ---- silhuetas em primeiro plano: mesas e garrafas ----
    lay = layer(); d = ImageDraw.Draw(lay)
    # mesa redonda canto inferior esquerdo
    ell(d, -18, 104, 46, 124, (7, 6, 12, 255))
    ell(d, -14, 102, 40, 118, (28, 18, 34, 235))
    ell(d, -10, 101, 34, 111, (62, 36, 58, 190))
    ell(d, 10, 120, 18, 138, (5, 5, 10, 255))
    # garrafas no canto esquerdo
    for (x, bot, w, h, col) in [(-2, 108, 7, 34, (8, 8, 14)), (7, 104, 5.5, 30, (12, 10, 18)),
                                 (14, 107, 4.5, 22, (10, 9, 16)), (20, 106, 4, 18, (14, 12, 20))]:
        rect(d, x, bot - h * 0.68, x + w, bot, col + (255,))
        poly(d, [(x + w * 0.2, bot - h * 0.68), (x + w * 0.45, bot - h), (x + w * 0.62, bot - h), (x + w * 0.82, bot - h * 0.68)], col + (255,))
        rect(d, x + w * 0.42, bot - h - 2, x + w * 0.65, bot - h, col + (255,))
        line(d, [(x + w * 0.2, bot - h * 0.5), (x + w * 0.2, bot - 2)], (120, 190, 230, 120), 0.3)
    # mesa redonda canto inferior direito
    ell(d, 172, 110, 232, 130, (6, 5, 11, 255))
    ell(d, 176, 108, 226, 124, (24, 16, 32, 240))
    ell(d, 182, 107, 220, 117, (56, 34, 58, 170))
    ell(d, 198, 124, 206, 140, (5, 5, 10, 255))
    for (x, bot, w, h, col) in [(188, 112, 7, 32, (7, 7, 13)), (197, 110, 5.5, 26, (11, 10, 18)),
                                 (204, 113, 4.5, 18, (9, 8, 15))]:
        rect(d, x, bot - h * 0.68, x + w, bot, col + (255,))
        poly(d, [(x + w * 0.2, bot - h * 0.68), (x + w * 0.45, bot - h), (x + w * 0.62, bot - h), (x + w * 0.82, bot - h * 0.68)], col + (255,))
        rect(d, x + w * 0.42, bot - h - 2, x + w * 0.65, bot - h, col + (255,))
        line(d, [(x + w * 0.2, bot - h * 0.5), (x + w * 0.2, bot - 2)], (255, 90, 190, 130), 0.3)
    comp(base, lay, blur=0.3)

    # mesa no meio do salao
    lay = layer(); d = ImageDraw.Draw(lay)
    for (mx, my, mw) in ((46, 104, 7), (118, 102, 8), (148, 106, 6)):
        ell(d, mx, my + 4, mx + mw * 2, my + 8, (5, 5, 10, 230))
        rect(d, mx + mw - 0.7, my + 6, mx + mw + 0.7, my + 18, (5, 5, 10, 230))
        ell(d, mx, my, mx + mw * 2, my + 5, (30, 22, 44, 240))
        ell(d, mx + 1, my, mx + mw * 2 - 1, my + 2.6, (88, 64, 96, 170))
    comp(base, lay, blur=0.45)

    # vinheta/atmosfera
    soft_ellipse(base, 4, 84, 90, 136, (4, 4, 10), sigma=8, alpha=80)
    soft_ellipse(base, 150, 88, 225, 138, (4, 4, 10), sigma=8, alpha=80)
    im = finish(base, seed=301, bloom=0.42, bloom_thr=165, soft=0.6, grain=3.0, vignette=0.42, contrast=1.06, sat=1.10)
    return im


# ===========================================================================
# CLUB ORCHIDEA - bar intimista vintage em tons sepia/ambar
# ===========================================================================
def paint_cluborch():
    stops = [
        (0.00, (206, 178, 136)),
        (0.16, (168, 132, 90)),
        (0.40, (104, 70, 44)),
        (0.66, (76, 44, 28)),
        (0.86, (48, 26, 18)),
        (1.00, (18, 10, 8)),
    ]
    arr = add_fbm(vgrad_arr(stops), 7, 6, 401)
    base = base_from_arr(arr)

    # ---- teto claro com luzes embutidas ----
    gpoly(base, [(-2, -2), (218, -2), (218, 22), (176, 26), (40, 25), (-2, 30)],
          (238, 218, 180), (182, 148, 104), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    poly(d, [(0, 0), (216, 0), (216, 18), (170, 22), (44, 21), (0, 26)], (120, 90, 58, 90))
    comp(base, lay, blur=2.2)
    # sancas/molduras do teto
    lay = layer(); d = ImageDraw.Draw(lay)
    line(d, [(0, 24), (44, 21), (170, 21), (216, 17)], (92, 62, 38, 220), 0.9)
    line(d, [(0, 25.2), (44, 22.2), (170, 22.2), (216, 18.2)], (246, 226, 186, 190), 0.4)
    for (lx, ly, lw) in ((36, 10, 14), (104, 7, 18), (168, 10, 14)):
        soft_ellipse(base, lx - lw * 0.3, ly - 1.2, lx + lw * 0.3, ly + 1.2, (255, 238, 196), sigma=0.6, alpha=240)
    comp(base, lay, blur=0.2)

    # ---- parede de fundo: espelhos/paineis e prateleiras retroiluminadas ----
    gpoly(base, [(0, 26), (150, 24), (150, 78), (0, 78)], (150, 108, 68), (76, 46, 28), 'v')
    # paineis/molduras claras
    for (xa, xb) in ((4, 40), (44, 84), (88, 126), (130, 150)):
        gpoly(base, [(xa, 28), (xb, 27), (xb, 60), (xa, 62)], (116, 78, 46), (58, 34, 22), 'v')
        lay = layer(); d = ImageDraw.Draw(lay)
        line(d, [(xa, 28), (xb, 27), (xb, 60), (xa, 62), (xa, 28)], (188, 140, 86, 220), 0.6)
        line(d, [(xa + 1.4, 29.4), (xb - 1.4, 28.4), (xb - 1.4, 58.4), (xa + 1.4, 60.4), (xa + 1.4, 29.4)], (54, 32, 20, 200), 0.4)
        comp(base, lay, blur=0.2)

    # prateleiras de garrafas (lado esquerdo, atras do balcao)
    for (ya, yb) in ((33, 42), (45, 54), (57, 66)):
        gpoly(base, [(2, ya), (84, ya - 1.5), (84, yb), (2, yb + 0.5)], (226, 158, 84), (110, 60, 30), 'v')
        soft_ellipse(base, 0, ya - 3, 86, yb + 3, (244, 164, 82), sigma=3.2, alpha=64)
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(41)
    for (ya, yb) in ((33, 42), (45, 54), (57, 66)):
        x = 3.0
        while x < 82:
            bw = rnd.uniform(1.5, 2.4); bh = rnd.uniform(5.0, (yb - ya) - 0.4)
            bot = yb; top = bot - bh
            bc = rnd.choice([(50, 26, 16), (72, 38, 20), (38, 22, 16), (86, 44, 22), (30, 18, 14)])
            rect(d, x, top + bh * 0.32, x + bw, bot, bc + (255,))
            rect(d, x + bw * 0.34, top, x + bw * 0.66, top + bh * 0.34, bc + (255,))
            line(d, [(x + 0.45, top + bh * 0.36), (x + 0.45, bot - 0.4)], (255, 214, 150, 170), 0.26)
            x += bw + rnd.uniform(1.2, 2.8)
    comp(base, lay, blur=0.2)
    gpoly(base, [(0, 64), (86, 63), (86, 70), (0, 72)], (78, 42, 24), (40, 22, 14), 'v')

    # ---- balcao comprido de cobre a esquerda, em perspectiva ----
    # frente do balcao (madeira escura)
    gpoly(base, [(-2, 88), (88, 66), (88, 84), (-2, 122)], (84, 42, 24), (30, 16, 12), 'v')
    # tampo de cobre
    gpoly(base, [(-2, 82), (88, 62), (92, 67), (-2, 94)], (214, 140, 76), (132, 74, 38), 'd1')
    gpoly(base, [(-2, 82), (88, 62), (89, 63.2), (-2, 84.2)], (255, 208, 140), (212, 146, 84), 'h')
    # brilho vertical do cobre
    lay = layer(); d = ImageDraw.Draw(lay)
    for t in (0.2, 0.45, 0.7):
        x = 88 * t; y = 62 + (1 - t) * 20
        line(d, [(x - 1, y + 2), (x - 8, y + 22)], (255, 210, 142, 130), 0.5)
    # paineis do balcao
    for t in (0.18, 0.38, 0.58, 0.78):
        x = 88 * t
        yt = 66 + (1 - t) * 22; yb = 84 + (1 - t) * 38
        line(d, [(x, yt + 2), (x - 1, yb)], (150, 86, 44, 160), 0.45)
    comp(base, lay, blur=0.35)
    # rodape/base do balcao
    gpoly(base, [(-2, 116), (64, 90), (64, 96), (-2, 126)], (26, 14, 10), (10, 7, 7), 'v')
    # reflexos no tampo
    soft_ellipse(base, 8, 64, 86, 90, (255, 190, 110), sigma=4.5, alpha=70)

    # ---- tapete vermelho estampado a direita ----
    carpet = [(92, 92), (170, 70), (204, 80), (230, 136), (60, 136)]
    gpoly(base, carpet, (122, 30, 28), (54, 12, 14), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(53)
    # padrao geometrico do tapete em perspectiva
    for i in range(70):
        u = rnd.random(); v = rnd.random()
        # interp entre bordas
        xl = 92 + (60 - 92) * v; xr = 170 + (230 - 170) * v
        x = xl + (xr - xl) * u
        y = 92 + (136 - 92) * v - (1 - u) * 22 * (1 - v)
        if (i % 3) == 0:
            col = (196, 132, 68, 120)
        else:
            col = (66, 18, 22, 150)
        r = 1.6 + 2.4 * v
        poly(d, [(x, y - r), (x + r * 1.6, y), (x, y + r), (x - r * 1.6, y)], col)
    for k in range(4):
        yy = 86 + k * 8
        line(d, [(92 + k * 6, yy + 6), (190 - k * 3, yy - 2)], (220, 160, 82, 70), 0.4)
    comp(base, lay, blur=0.45)
    # borda dourada do tapete
    lay = layer(); d = ImageDraw.Draw(lay)
    line(d, [(92, 92), (170, 70), (204, 80), (230, 136)], (186, 128, 62, 210), 0.8)
    comp(base, lay, blur=0.3)

    # ---- coluna/portal escuro a direita ----
    gpoly(base, [(196, 0), (218, 0), (218, 136), (188, 136)], (44, 26, 18), (14, 9, 8), 'h')
    gpoly(base, [(196, 0), (204, 0), (194, 136), (188, 136)], (92, 58, 34), (38, 22, 15), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    line(d, [(196, 0), (188, 136)], (162, 110, 64, 180), 0.5)
    line(d, [(206, 0), (198, 136)], (24, 14, 10, 230), 0.6)
    comp(base, lay, blur=0.35)
    # batente/portal entre parede e coluna
    gpoly(base, [(150, 24), (176, 22), (176, 84), (150, 82)], (74, 44, 28), (36, 21, 14), 'v')
    soft_ellipse(base, 160, 30, 180, 84, (255, 214, 150), sigma=5, alpha=55)

    # ---- lustres escuros de metal pendurados ----
    for (cx, cy, rw, rh, drop) in ((30, 32, 14, 7, 18), (86, 27, 17, 8, 14), (140, 32, 13, 6.5, 18), (16, 46, 10, 5, 22)):
        lay = layer(); d = ImageDraw.Draw(lay)
        line(d, [(cx, drop - 2), (cx, cy - rh)], (16, 10, 8, 255), 0.5)
        # cupula/abraçadeira
        poly(d, [(cx - rw, cy), (cx - rw * 0.55, cy - rh), (cx + rw * 0.55, cy - rh), (cx + rw, cy)], (22, 14, 10, 255))
        poly(d, [(cx - rw, cy), (cx - rw * 0.6, cy + rh * 0.45), (cx + rw * 0.6, cy + rh * 0.45), (cx + rw, cy)], (46, 30, 18, 255))
        ell(d, cx - rw * 0.45, cy + rh * 0.2, cx + rw * 0.45, cy + rh * 0.8, (255, 206, 130, 245))
        line(d, [(cx - rw * 0.9, cy - 0.5), (cx + rw * 0.9, cy - 0.5)], (150, 104, 60, 200), 0.35)
        comp(base, lay, blur=0.4)
        soft_ellipse(base, cx - rw, cy, cx + rw, cy + rh * 2.2, (255, 186, 104), sigma=3.0, alpha=85)

    # ---- mesas e banquetas no tapete ----
    lay = layer(); d = ImageDraw.Draw(lay)
    # banquetas estofadas
    for (bx, by, bw) in ((104, 90, 9), (132, 84, 8), (158, 86, 7.5), (118, 104, 10), (152, 102, 9)):
        ell(d, bx - bw * 0.5, by - 2.6, bx + bw * 0.5, by + 2.6, (42, 22, 16, 255))
        ell(d, bx - bw * 0.46, by - 3.2, bx + bw * 0.46, by + 1.4, (108, 54, 36, 255))
        ell(d, bx - bw * 0.3, by - 3.0, bx + bw * 0.2, by - 0.6, (162, 92, 56, 180))
        line(d, [(bx, by + 2.4), (bx, by + 12)], (22, 12, 9, 255), 0.8)
    # mesas pequenas redondas
    for (tx, ty, tr) in ((128, 80, 9), (168, 88, 8)):
        line(d, [(tx, ty + 1), (tx, ty + 15)], (20, 11, 8, 255), 0.9)
        ell(d, tx - tr, ty - 2.4, tx + tr, ty + 2.6, (34, 18, 12, 255))
        ell(d, tx - tr, ty - 3.2, tx + tr, ty + 1.3, (150, 92, 50, 255))
        ell(d, tx - tr * 0.7, ty - 3.0, tx + tr * 0.2, ty - 0.9, (226, 160, 92, 190))
        # copos/taças
        rect(d, tx - 1.6, ty - 6.2, tx - 0.4, ty - 3.0, (236, 206, 150, 220))
        line(d, [(tx - 1.0, ty - 3.0), (tx - 1.0, ty - 1.4)], (236, 206, 150, 200), 0.3)
        rect(d, tx + 2.2, ty - 5.2, tx + 3.2, ty - 3.0, (250, 190, 110, 210))
    comp(base, lay, blur=0.35)

    # ---- luz/atmosfera ----
    soft_ellipse(base, -30, -20, 90, 70, (255, 230, 178), sigma=14, alpha=85)
    soft_ellipse(base, 60, 50, 180, 100, (255, 180, 96), sigma=10, alpha=60)
    soft_ellipse(base, 60, 104, 220, 140, (10, 6, 6), sigma=8, alpha=85)
    im = finish(base, seed=401, bloom=0.34, bloom_thr=170, soft=0.7, grain=3.8, vignette=0.40, contrast=1.05, sat=0.96)
    # leve tom sepia
    a = np.asarray(im, np.float32)
    a[..., 0] = np.clip(a[..., 0] * 1.03 + 4, 0, 255)
    a[..., 1] = np.clip(a[..., 1] * 1.00 + 1, 0, 255)
    a[..., 2] = np.clip(a[..., 2] * 0.93, 0, 255)
    return Image.fromarray(a.astype(np.uint8), 'RGB')


# ===========================================================================
# ESTANDE (Range) - estande de tiro subterraneo em concreto
# ===========================================================================
def paint_range():
    stops = [
        (0.00, (30, 36, 38)),
        (0.14, (58, 66, 66)),
        (0.40, (76, 86, 84)),
        (0.62, (58, 66, 64)),
        (0.84, (44, 48, 46)),
        (1.00, (18, 20, 20)),
    ]
    arr = add_fbm(vgrad_arr(stops), 8, 7, 501)
    base = base_from_arr(arr)

    # ---- teto baixo de concreto com faixas de luz ----
    gpoly(base, [(-2, -2), (218, -2), (218, 22), (150, 26), (40, 24), (-2, 30)],
          (36, 42, 44), (74, 82, 80), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    # vigas do teto em perspectiva
    for x in range(-10, 230, 28):
        line(d, [(x, 0), (x + 10, 26)], (22, 26, 28, 230), 0.7)
    comp(base, lay, blur=0.45)
    # luminarias fluorescentes retangulares
    lamps = [(12, 13, 26, 3.2), (46, 10, 30, 3.4), (88, 8, 34, 3.6), (134, 10, 28, 3.2), (170, 12, 24, 2.8),
             (22, 22, 22, 2.4), (64, 20, 26, 2.6), (108, 19, 28, 2.6)]
    lay = layer(); d = ImageDraw.Draw(lay)
    for (x, y, w, h) in lamps:
        rect(d, x, y, x + w, y + h, (228, 240, 236, 255))
    comp(base, lay, blur=0.55)
    lay = layer(); d = ImageDraw.Draw(lay)
    for (x, y, w, h) in lamps:
        rect(d, x + 1, y + 0.5, x + w - 1, y + h - 0.5, (255, 255, 250, 255))
    comp(base, lay, blur=0.35)
    for (x, y, w, h) in lamps:
        soft_ellipse(base, x - 8, y - 5, x + w + 8, y + h + 8, (188, 226, 214), sigma=4.0, alpha=50)

    # ---- parede de fundo / corredores ----
    gpoly(base, [(0, 30), (112, 26), (112, 96), (0, 92)], (66, 74, 72), (42, 48, 48), 'v')
    # corredor a direita (perspectiva)
    gpoly(base, [(112, 30), (160, 38), (160, 92), (112, 96)], (82, 92, 88), (50, 58, 56), 'h')
    gpoly(base, [(130, 44), (160, 50), (160, 88), (130, 90)], (40, 46, 44), (22, 26, 26), 'h')
    gpoly(base, [(138, 52), (160, 55), (160, 86), (138, 88)], (96, 112, 102), (62, 74, 68), 'h')
    # porta iluminada ao fundo do corredor
    gpoly(base, [(150, 58), (160, 58), (160, 88), (150, 88)], (150, 176, 160), (74, 96, 86), 'v')
    soft_ellipse(base, 142, 52, 172, 94, (156, 200, 176), sigma=5.0, alpha=70)
    # teto do corredor
    gpoly(base, [(112, 26), (160, 34), (160, 40), (112, 31)], (34, 40, 40), (20, 24, 24), 'v')

    # ---- piso de concreto em perspectiva ----
    gpoly(base, [(0, 84), (112, 84), (216, 88), (216, 136), (0, 136)], (92, 102, 96), (40, 44, 42), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    # juntas do piso convergindo para o fundo
    for k in range(-2, 12):
        xb = k * 20
        line(d, [(xb, 136), (70 + k * 7, 84)], (34, 40, 38, 190), 0.4)
    for yy in (92, 100, 110, 122):
        line(d, [(0, yy), (216, yy + 1)], (36, 42, 40, 170), 0.4)
    comp(base, lay, blur=0.5)
    # luz refletida no piso
    soft_ellipse(base, 40, 90, 190, 118, (170, 194, 178), sigma=9, alpha=48)
    # manchas/umidade
    soft_ellipse(base, -10, 104, 70, 138, (24, 28, 26), sigma=9, alpha=90)
    soft_ellipse(base, 150, 100, 225, 138, (20, 24, 24), sigma=9, alpha=100)

    # ---- raias de tiro a esquerda: bancadas, alvos, trilhos ----
    # teto/trilhos das raias
    lay = layer(); d = ImageDraw.Draw(lay)
    for k, (ya, yb) in enumerate([(34, 40), (46, 50), (58, 62)]):
        line(d, [(0, ya), (92, yb - 6)], (26, 30, 30, 230), 0.7)
        line(d, [(0, ya + 0.7), (92, yb - 5.3)], (108, 118, 110, 150), 0.3)
    # colunas/divisorias das raias
    for (x0, x1, yt, yb) in [(8, 3, 34, 88), (30, 26, 36, 86), (52, 49, 38, 85), (72, 70, 40, 84)]:
        gpoly(base, [(x0, yt), (x0 + 3.4, yt), (x1 + 3.4, yb), (x1, yb)], (94, 104, 98), (44, 50, 48), 'v')
        line(d, [(x0, yt), (x1, yb)], (154, 164, 154, 190), 0.45)
    # alvos silhueta pendurados (escuros), em varias profundidades
    targets = [(14, 48, 7, 18), (34, 52, 6, 16), (55, 54, 5.5, 15), (75, 56, 5, 13.5),
               (8, 66, 5.5, 14), (24, 62, 5, 13), (43, 64, 4.6, 12), (64, 65, 4.2, 11)]
    lay = layer(); d = ImageDraw.Draw(lay)
    for (tx, ty, tw, th) in targets:
        # cabo
        line(d, [(tx + tw * 0.5, ty - 10), (tx + tw * 0.5, ty)], (20, 24, 24, 200), 0.3)
        # cabeca e tronco (silhueta de alvo)
        ell(d, tx + tw * 0.2, ty, tx + tw * 0.8, ty + tw * 0.75, (16, 19, 20, 255))
        poly(d, [(tx + tw * 0.16, ty + tw * 0.62), (tx + tw * 0.84, ty + tw * 0.62), (tx + tw, ty + th), (tx, ty + th)], (16, 19, 20, 255))
        line(d, [(tx + tw * 0.22, ty + tw * 0.2), (tx + tw * 0.22, ty + th - 0.6)], (92, 104, 100, 120), 0.26)
        # anel claro do alvo
        ell(d, tx + tw * 0.36, ty + tw * 0.98, tx + tw * 0.64, ty + tw * 1.36, (128, 138, 128, 130))
    comp(base, lay, blur=0.3)
    # linha de tiro / bancada
    gpoly(base, [(0, 84), (72, 82), (72, 91), (0, 98)], (102, 86, 64), (54, 42, 30), 'v')
    gpoly(base, [(0, 82.4), (72, 81), (72, 83.4), (0, 86)], (152, 132, 100), (92, 76, 52), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    for x in (14, 34, 54):
        line(d, [(x, 85), (x - 2, 97)], (38, 30, 22, 200), 0.5)
    # divisoria de madeira entre cabines
    gpoly(base, [(30, 80), (33, 79), (36, 98), (33, 100)], (132, 112, 84), (64, 50, 36), 'v')
    comp(base, lay, blur=0.35)

    # ---- pilar central de concreto ----
    gpoly(base, [(88, 20), (109, 20), (109, 100), (88, 98)], (120, 130, 124), (60, 68, 64), 'h')
    gpoly(base, [(88, 20), (92, 20), (92, 98), (88, 98)], (152, 162, 154), (84, 94, 88), 'v')
    gpoly(base, [(105, 20), (109, 20), (109, 100), (105, 100)], (48, 54, 52), (26, 30, 30), 'v')
    # marcas/estriacoes do concreto
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(61)
    for i in range(40):
        x = rnd.uniform(89, 108); y = rnd.uniform(22, 97); ln = rnd.uniform(1.5, 6)
        line(d, [(x, y), (x + rnd.uniform(-0.6, 0.6), y + ln)], (36, 42, 40, rnd.randint(30, 90)), 0.22)
    for yy in (36, 62, 82):
        line(d, [(88, yy), (109, yy - 1)], (44, 50, 48, 140), 0.3)
    comp(base, lay, blur=0.3)
    # sombra do pilar
    soft_ellipse(base, 86, 92, 118, 108, (18, 22, 22), sigma=4.0, alpha=110)

    # ---- mesa de madeira no primeiro plano esquerdo + arma ----
    gpoly(base, [(-4, 104), (58, 96), (78, 118), (72, 130), (-4, 138)], (146, 116, 78), (64, 46, 30), 'd1')
    gpoly(base, [(-4, 104), (58, 96), (60, 98.6), (-4, 107)], (206, 172, 122), (132, 102, 66), 'h')
    gpoly(base, [(72, 130), (78, 118), (80, 136), (74, 136)], (46, 34, 24), (22, 16, 12), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    # veios da madeira
    rnd = random.Random(67)
    for i in range(18):
        y = 107 + i * 1.5 + rnd.uniform(-0.5, 0.5)
        line(d, [(0, y), (56 + i * 0.9, y - 8 - i * 0.2)], (82, 60, 40, rnd.randint(60, 130)), 0.3)
    comp(base, lay, blur=0.35)
    # folhas/papeis sobre a mesa
    lay = layer(); d = ImageDraw.Draw(lay)
    poly(d, [(10, 112), (34, 107), (42, 112), (18, 118)], (212, 204, 180, 240))
    poly(d, [(18, 118), (42, 112), (43, 113.4), (19, 119.6)], (120, 112, 96, 220))
    poly(d, [(26, 110), (46, 106), (52, 110), (32, 114)], (188, 180, 158, 230))
    # pistola escura sobre os papeis
    gpoly(base, [(24, 108.6), (44, 104.6), (45.6, 106.2), (31, 109.4), (26, 114), (22, 113)], (42, 44, 46), (14, 15, 17), 'v')
    gpoly(base, [(31, 109.2), (35, 108.4), (37, 112.4), (33, 113.2)], (34, 36, 38), (10, 11, 13), 'v')
    line(d, [(24.4, 108.4), (44, 104.4)], (132, 140, 140, 190), 0.32)
    # municoes
    for (mx, my) in ((48, 113), (51, 112), (54, 113.6)):
        rect(d, mx, my, mx + 1.1, my + 3, (168, 136, 72, 230))
        rect(d, mx, my, mx + 1.1, my + 0.9, (214, 184, 112, 240))
    comp(base, lay, blur=0.25)

    # ---- tubulacoes e barras de ferro escuras a direita ----
    lay = layer(); d = ImageDraw.Draw(lay)
    for (x0, x1, w, col) in [(188, 184, 2.6, (12, 15, 16)), (196, 193, 2.0, (16, 20, 20)), (204, 202, 2.8, (10, 13, 14)), (212, 211, 2.2, (14, 18, 18))]:
        line(d, [(x0, -2), (x1, 136)], col + (255,), w)
        line(d, [(x0 - w * 0.28, -2), (x1 - w * 0.28, 136)], (74, 84, 80, 130), 0.3)
    # travessas horizontais
    for yy in (18, 50, 84, 112):
        line(d, [(180, yy), (218, yy + 2)], (10, 13, 14, 255), 1.5)
        line(d, [(180, yy - 0.5), (218, yy + 1.5)], (70, 80, 76, 130), 0.28)
    # ganchos/cabos
    line(d, [(178, 4), (186, 40), (182, 82)], (12, 15, 16, 255), 0.9)
    comp(base, lay, blur=0.45)
    # barriga da parede direita entre corredor e barras
    gpoly(base, [(160, 32), (186, 20), (186, 136), (160, 92)], (50, 58, 56), (26, 30, 30), 'v')
    soft_ellipse(base, 158, 24, 190, 100, (90, 104, 98), sigma=6, alpha=45)

    # ---- degrade frio/umido e luz ----
    soft_ellipse(base, -20, -16, 120, 50, (196, 224, 212), sigma=12, alpha=42)
    a = np.asarray(base.convert('RGB'), np.float32)
    # puxa levemente para o verde-acinzentado frio
    a[..., 0] *= 0.94
    a[..., 2] *= 0.97
    base = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    im = finish(base, seed=501, bloom=0.30, bloom_thr=178, soft=0.6, grain=4.2, vignette=0.38, contrast=1.05, sat=0.80)
    return im


def render_all(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    out = {}
    for name, fn in (('mansion', paint_mansion), ('club', paint_club), ('cluborch', paint_cluborch), ('range', paint_range)):
        im = fn()
        out[name] = im
        im.save(os.path.join(out_dir, name + '.png'))
        print(name, im.size)
    # folha de contato 2x2
    sheet = Image.new('RGB', (864, 532), (20, 20, 26))
    for i, name in enumerate(('cluborch', 'range', 'mansion', 'club')):
        sheet.paste(out[name].resize((432, 266), Image.LANCZOS), ((i % 2) * 432, (i // 2) * 266))
    sheet.save(os.path.join(out_dir, 'sheet.png'))
    return out


if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    render_all(os.path.join(here, 'cards'))
