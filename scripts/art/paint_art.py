# -*- coding: utf-8 -*-
"""Arte HD propria (desenhada do zero em codigo) dos 4 cards de destino.
Coordenadas em espaco 216x133 (o mesmo do recorte original); render interno 8x
(1728x1064) e saida final 864x532 (4x do card 256x256)."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

FW, FH = 864, 532
SS = 2
W, H = FW * SS, FH * SS
K = 8  # 216 * 8 = 1728


def C(pts):
    return [(x * K, y * K) for x, y in pts]


def layer():
    return Image.new('RGBA', (W, H), (0, 0, 0, 0))


def comp(base, lay, blur=0.0):
    if blur > 0:
        lay = lay.filter(ImageFilter.GaussianBlur(blur * K))
    base.alpha_composite(lay)


def rect(d, x0, y0, x1, y1, fill):
    d.rectangle([x0 * K, y0 * K, x1 * K - 1, y1 * K - 1], fill=fill)


def poly(d, pts, fill):
    d.polygon(C(pts), fill=fill)


def ell(d, x0, y0, x1, y1, fill):
    d.ellipse([x0 * K, y0 * K, x1 * K - 1, y1 * K - 1], fill=fill)


def line(d, pts, fill, width=1.0):
    d.line(C(pts), fill=fill, width=max(1, int(round(width * K))))


def catmull(points, steps=10, closed=True):
    pts = list(points)
    n = len(pts)
    if n < 3:
        return pts
    out = []
    rng = range(n) if closed else range(n - 1)
    for i in rng:
        p0 = pts[(i - 1) % n] if closed else pts[max(0, i - 1)]
        p1 = pts[i % n]
        p2 = pts[(i + 1) % n] if closed else pts[min(n - 1, i + 1)]
        p3 = pts[(i + 2) % n] if closed else pts[min(n - 1, i + 2)]
        for s in range(steps):
            t = s / float(steps)
            t2 = t * t
            t3 = t2 * t
            x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
            y = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
            out.append((x, y))
    if not closed:
        out.append(pts[-1])
    return out


def gpoly(base, pts, c0, c1, axis='v', sigma=0.0, alpha=255):
    """Preenche poligono com gradiente linear entre c0 e c1 (coords 216x133)."""
    px = [(x * K, y * K) for x, y in pts]
    xs = [p[0] for p in px]; ys = [p[1] for p in px]
    pad = int(max(4, sigma * K * 3))
    x0 = max(0, int(math.floor(min(xs))) - pad)
    y0 = max(0, int(math.floor(min(ys))) - pad)
    x1 = min(W, int(math.ceil(max(xs))) + pad)
    y1 = min(H, int(math.ceil(max(ys))) + pad)
    bw, bh = x1 - x0, y1 - y0
    if bw <= 0 or bh <= 0:
        return
    mask = Image.new('L', (bw, bh), 0)
    ImageDraw.Draw(mask).polygon([(p[0] - x0, p[1] - y0) for p in px], fill=alpha)
    if sigma > 0:
        mask = mask.filter(ImageFilter.GaussianBlur(sigma * K))
    yy, xx = np.mgrid[0:bh, 0:bw].astype(np.float32)
    if axis == 'v':
        t = yy / max(1, bh - 1)
    elif axis == 'h':
        t = xx / max(1, bw - 1)
    elif axis == 'd1':
        t = (xx / max(1, bw - 1) + yy / max(1, bh - 1)) * 0.5
    else:
        t = (xx / max(1, bw - 1) - yy / max(1, bh - 1) + 1.0) * 0.5
    c0 = np.array(c0, np.float32); c1 = np.array(c1, np.float32)
    col = c0[None, None, :] + (c1 - c0)[None, None, :] * t[..., None]
    a = np.asarray(mask, np.float32)[..., None] / 255.0
    lay = Image.fromarray(np.dstack([np.clip(col, 0, 255), a * 255.0]).astype(np.uint8), 'RGBA')
    base.alpha_composite(lay, (x0, y0))


def soft(base, pts, color, sigma=3.0, alpha=255, smooth=True):
    """Poligono suave (Catmull-Rom) com preenchimento solido e desfoque."""
    pts = catmull(pts, 10, True) if smooth else pts
    lay = layer(); d = ImageDraw.Draw(lay)
    poly(d, pts, tuple(color) + (alpha,) if len(color) == 3 else color)
    comp(base, lay, blur=sigma)


def leaf(d, x, y, ang, ln, wd, color, bend=0.25, seg=7):
    ca, sa = math.cos(ang), math.sin(ang)
    left = []; right = []
    for i in range(seg + 1):
        t = i / float(seg)
        # eixo levemente curvo
        px = x + ca * ln * t - sa * (bend * ln * math.sin(math.pi * t))
        py = y + sa * ln * t + ca * (bend * ln * math.sin(math.pi * t))
        w = wd * math.sin(math.pi * (t ** 0.78)) * (0.82 + 0.18 * (1 - t))
        nx, ny = -sa, ca
        left.append((px + nx * w, py + ny * w))
        right.append((px - nx * w, py - ny * w))
    pts = left + right[::-1]
    poly(d, pts, color)


def soft_ellipse(base, x0, y0, x1, y1, color, sigma=3.0, alpha=255):
    lay = layer(); d = ImageDraw.Draw(lay)
    ell(d, x0, y0, x1, y1, tuple(color) + (alpha,) if len(color) == 3 else color)
    comp(base, lay, blur=sigma)


def fbm(w, h, cells=6, octaves=4, seed=0, persistence=0.55):
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w), np.float32)
    amp = 1.0
    tot = 0.0
    c = cells
    for _ in range(octaves):
        g = rng.random((max(2, int(c * h / max(w, 1)) + 1), max(2, int(c) + 1))).astype(np.float32)
        im = Image.fromarray((g * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        out += amp * (np.asarray(im, dtype=np.float32) / 255.0)
        tot += amp
        amp *= persistence
        c *= 2
    return out / tot


def vgrad_arr(stops, w=W, h=H):
    """stops: [(pos0..1, (r,g,b)), ...] -> float array h,w,3"""
    arr = np.zeros((h, w, 3), np.float32)
    ys = np.linspace(0.0, 1.0, h, dtype=np.float32)
    for i in range(len(stops) - 1):
        p0, c0 = stops[i]
        p1, c1 = stops[i + 1]
        m = (ys >= p0) & (ys <= p1)
        if not m.any():
            continue
        t = (ys[m] - p0) / max(1e-6, p1 - p0)
        for k in range(3):
            arr[m, :, k] = (c0[k] + (c1[k] - c0[k]) * t[:, None])
    arr[ys < stops[0][0]] = stops[0][1]
    arr[ys > stops[-1][0]] = stops[-1][1]
    return arr


def base_from_arr(arr):
    im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGB')
    return im.resize((W, H), Image.BICUBIC).convert('RGBA')


def add_fbm(arr, amp=12.0, cells=8, seed=1, octaves=4):
    n = fbm(arr.shape[1], arr.shape[0], cells, octaves, seed) - 0.5
    return arr + n[..., None] * amp


def radial(arr, cx, cy, rx, ry, color, strength=1.0, power=1.6, mode='add'):
    """centro/raios em coords 216x133."""
    h, w = arr.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    x = xx * (216.0 / w)
    y = yy * (133.0 / h)
    d = np.sqrt(((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2)
    f = np.exp(-np.clip(d, 0, 10) ** power)
    col = np.array(color, np.float32)
    if mode == 'add':
        arr += f[..., None] * col[None, None, :] * strength
    elif mode == 'screen':
        s = np.clip(f[..., None] * col[None, None, :] * strength, 0, 255) / 255.0
        a = np.clip(arr / 255.0, 0, 1)
        arr[:] = (1 - (1 - a) * (1 - s)) * 255.0
    return arr


def finish(base_rgba, seed=0, bloom=0.18, bloom_thr=185, soft=0.35, grain=3.2, vignette=0.30, contrast=1.04, sat=1.0):
    im = base_rgba.convert('RGB').resize((FW, FH), Image.LANCZOS)
    arr = np.asarray(im, dtype=np.float32).copy()
    # bloom
    if bloom > 0:
        lum = arr.max(axis=2)
        m = np.clip((lum - bloom_thr) / (255.0 - bloom_thr), 0, 1)
        br = Image.fromarray((arr * m[..., None]).astype(np.uint8), 'RGB').filter(ImageFilter.GaussianBlur(14))
        b = np.asarray(br, dtype=np.float32)
        arr = 255.0 - (255.0 - arr) * (255.0 - b * bloom) / 255.0
    # soft focus leve
    if soft > 0:
        bl = np.asarray(Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGB').filter(ImageFilter.GaussianBlur(soft)), dtype=np.float32)
        arr = arr * 0.72 + bl * 0.28
    # contraste/saturacao
    if contrast != 1.0:
        arr = (arr - 127.5) * contrast + 127.5
    if sat != 1.0:
        g = arr.mean(axis=2, keepdims=True)
        arr = g + (arr - g) * sat
    # vinheta
    if vignette > 0:
        h, w = arr.shape[:2]
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
        dx = (xx / (w - 1) - 0.5) * 2
        dy = (yy / (h - 1) - 0.5) * 2
        r2 = dx * dx * 0.85 + dy * dy * 0.85
        arr *= (1.0 - vignette * np.clip(r2, 0, 1.4) ** 1.4)[..., None]
    # grao
    if grain > 0:
        rng = np.random.default_rng(seed)
        arr += rng.normal(0, grain, (FH, FW, 1)).astype(np.float32)
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGB')


# ===========================================================================
# MANSION - sala de estar de villa italiana ao entardecer
# ===========================================================================
def paint_mansion():
    stops = [
        (0.00, (224, 214, 191)),
        (0.16, (206, 194, 170)),
        (0.36, (150, 136, 113)),
        (0.62, (90, 72, 55)),
        (0.84, (78, 62, 47)),
        (1.00, (26, 21, 17)),
    ]
    arr = add_fbm(vgrad_arr(stops), 7, 6, 101)
    base = base_from_arr(arr)

    # ---- teto e paredes ----
    gpoly(base, [(-2, -2), (218, -2), (218, 20), (180, 24), (60, 24), (34, 14), (-2, 24)],
          (238, 231, 214), (213, 204, 184), 'v')
    gpoly(base, [(-2, 14), (60, 16), (60, 86), (-2, 98)], (238, 230, 210), (196, 185, 163), 'h')
    # sombra suave sob o teto
    lay = layer(); d = ImageDraw.Draw(lay)
    poly(d, [(0, 21), (62, 22), (180, 22), (216, 20), (216, 25), (180, 27), (62, 27), (0, 26)], (118, 104, 86, 95))
    comp(base, lay, blur=1.8)
    # alcova: parede verde-acinzentada e colunas
    gpoly(base, [(58, 20), (180, 20), (180, 85), (58, 85)], (188, 187, 164), (146, 151, 132), 'v')
    gpoly(base, [(58, 19), (180, 19), (180, 27), (58, 27)], (213, 207, 185), (178, 174, 152), 'v')
    # colunas com gradiente e brilho lateral
    gpoly(base, [(58, 25), (69, 25), (69, 83), (58, 83)], (178, 181, 158), (134, 142, 124), 'h')
    gpoly(base, [(164, 25), (179, 25), (179, 85), (164, 85)], (176, 178, 156), (131, 139, 121), 'h')
    gpoly(base, [(58, 25), (61.5, 25), (61.5, 83), (58, 83)], (208, 205, 182), (176, 175, 154), 'v')
    gpoly(base, [(164, 25), (167.5, 25), (167.5, 85), (164, 85)], (205, 203, 180), (172, 172, 151), 'v')

    # interior de madeira da alcova
    gpoly(base, [(69, 28), (164, 28), (164, 85), (69, 85)], (76, 54, 39), (48, 34, 26), 'v')
    gpoly(base, [(69, 25), (164, 25), (164, 31), (69, 31)], (184, 172, 147), (156, 145, 123), 'v')
    # paineis de madeira
    gpoly(base, [(82, 30), (110, 30), (110, 78), (82, 78)], (132, 89, 56), (92, 59, 38), 'v')
    gpoly(base, [(82, 30), (110, 30), (110, 35), (82, 35)], (162, 112, 72), (128, 87, 55), 'v')
    line(d=None, pts=[], fill=(0, 0, 0, 0)) if False else None
    gpoly(base, [(110, 30), (146, 30), (146, 63), (110, 63)], (46, 36, 31), (24, 19, 17), 'v')
    gpoly(base, [(146, 30), (164, 30), (164, 80), (146, 80)], (143, 95, 60), (101, 64, 41), 'v')
    gpoly(base, [(146, 30), (164, 30), (164, 36), (146, 36)], (170, 117, 75), (138, 92, 58), 'v')
    # luz do teto da alcova
    soft_ellipse(base, 107, 27, 122, 32, (255, 240, 200), sigma=1.6, alpha=170)
    soft_ellipse(base, 108, 25, 121, 29, (255, 250, 228), sigma=0.5, alpha=240)

    # ---- piso, patamar e escada ----
    gpoly(base, [(46, 88), (202, 88), (220, 108), (220, 136), (40, 136)], (204, 189, 166), (138, 121, 100), 'v')
    # patamar elevado com luz
    gpoly(base, [(94, 81), (192, 81), (208, 98), (74, 98)], (236, 223, 200), (176, 160, 139), 'v')
    gpoly(base, [(74, 98), (208, 98), (208, 103), (68, 103)], (114, 96, 77), (62, 48, 37), 'v')
    # degraus suaves
    steps = [(146, 187, 83.5, 90), (137, 195, 90, 96.5), (128, 201, 96.5, 103.5), (119, 206, 103.5, 111)]
    for i, (x0, x1, yt, yb) in enumerate(steps):
        gpoly(base, [(x0, yt), (x1, yt), (x1 + 5, yb), (x0 - 4, yb)], (238, 225, 202), (190, 174, 152), 'v')
        gpoly(base, [(x0 - 4, yb), (x1 + 5, yb), (x1 + 7, yb + 1.6), (x0 - 5, yb + 1.6)], (126, 108, 88), (82, 67, 52), 'v')
    # brilho central do piso e reflexos
    soft_ellipse(base, 80, 99, 198, 122, (248, 232, 204), sigma=5.0, alpha=110)
    soft_ellipse(base, 88, 100, 170, 112, (255, 242, 218), sigma=2.0, alpha=90)
    # juntas do piso
    lay = layer(); d = ImageDraw.Draw(lay)
    for k in range(-3, 6):
        xb = 100 + k * 17
        line(d, [(xb, 113), (xb + (xb - 140) * 0.22, 134)], (106, 91, 74, 125), 0.35)
    for yy in (116, 121, 126, 130):
        line(d, [(64, yy), (218, yy - 1)], (104, 90, 73, 105), 0.35)
    comp(base, lay, blur=0.25)
    # sombra do patamar
    soft(base, [(68, 99), (212, 99), (214, 107), (64, 107)], (46, 34, 26), sigma=2.6, alpha=125, smooth=False)

    # ---- escada esquerda: corrimao e balaustres ----
    lay = layer(); d = ImageDraw.Draw(lay)
    line(d, [(-2, 34), (26, 49), (68, 49)], (86, 56, 32, 255), 1.45)
    line(d, [(-2, 33), (26, 48), (68, 48)], (174, 128, 80, 255), 0.42)
    line(d, [(-2, 50), (20, 63), (46, 68)], (116, 100, 82, 255), 0.7)
    for x, y0 in [(4, 37), (10, 40), (16, 43), (22, 46), (29, 49), (35, 49), (41, 49), (47, 49), (53, 49), (59, 49), (65, 49)]:
        line(d, [(x, y0 + 0.6), (x, 83)], (44, 34, 27, 255), 0.62)
        line(d, [(x + 0.3, y0 + 0.8), (x + 0.3, 83)], (128, 107, 86, 135), 0.2)
    # portal na parede esquerda
    gpoly(base, [(43, 27), (54, 27), (54, 57), (43, 57)], (146, 124, 96), (92, 74, 54), 'v')
    gpoly(base, [(45, 30), (52, 30), (52, 55), (45, 55)], (66, 49, 36), (101, 82, 62), 'v')
    comp(base, lay, blur=0.18)
    soft_ellipse(base, 40, 24, 58, 31, (92, 76, 58), sigma=1.5, alpha=110)

    # ---- cristaleira e painel bar ----
    gpoly(base, [(68, 33), (97, 33), (97, 83), (68, 83)], (43, 33, 27), (19, 15, 13), 'v')
    gpoly(base, [(68, 33), (70, 33), (70, 83), (68, 83)], (96, 72, 53), (58, 44, 33), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    for yy in (40, 48, 56, 64, 72):
        line(d, [(69, yy), (96, yy)], (96, 75, 56, 255), 0.45)
        line(d, [(69, yy + 0.55), (96, yy + 0.55)], (20, 15, 12, 255), 0.4)
    for (x, y, w, h, colr) in [(73, 43.5, 4, 6, (106, 68, 41)), (79, 41.5, 3, 8, (166, 130, 88)), (86, 42.5, 5, 7, (82, 56, 39)), (73, 51.5, 5, 7, (136, 94, 56)), (81, 50.5, 3, 8, (72, 50, 35)), (88, 52.5, 4, 6, (156, 114, 71)), (74, 60.5, 4, 6, (84, 57, 38)), (82, 59.5, 5, 7, (148, 104, 62)), (89, 61.5, 3, 5, (112, 76, 48))]:
        rect(d, x, y, x + w, y + h, colr + (255,))
        rect(d, x, y, x + 0.7, y + h, tuple(min(255, c + 35) for c in colr) + (255,))
    comp(base, lay, blur=0.15)
    # painel/balcao central
    gpoly(base, [(93, 55), (166, 55), (166, 60), (93, 60)], (132, 94, 62), (78, 53, 36), 'v')
    gpoly(base, [(93, 55), (166, 55), (166, 56.6), (93, 56.6)], (212, 165, 113), (152, 109, 72), 'v')
    gpoly(base, [(95, 60), (164, 60), (164, 84), (95, 84)], (76, 52, 36), (38, 27, 21), 'v')
    gpoly(base, [(99, 63), (160, 63), (160, 80), (99, 80)], (54, 38, 28), (31, 23, 18), 'v')
    lay = layer(); d = ImageDraw.Draw(lay)
    for yy in (67, 71, 75):
        line(d, [(100, yy), (159, yy)], (92, 64, 43, 235), 0.45)
        line(d, [(100, yy + 0.6), (159, yy + 0.6)], (26, 18, 14, 235), 0.45)
    line(d, [(96, 58.5), (163, 58.5)], (190, 143, 96, 210), 0.35)
    comp(base, lay, blur=0.2)
    soft(base, [(95, 82), (164, 82), (166, 86), (93, 86)], (24, 17, 13), sigma=1.5, alpha=150, smooth=False)

    # ---- planta do canto esquerdo da alcova ----
    lay = layer(); d = ImageDraw.Draw(lay)
    gpoly(base, [(53, 59), (61, 59), (59.5, 68), (54.5, 68)], (82, 62, 44), (38, 29, 22), 'h')
    rnd = random.Random(7)
    for i in range(26):
        ang = rnd.uniform(-2.45, 2.45)
        ln = rnd.uniform(6, 13)
        bx, by = 57 + rnd.uniform(-2, 2), 59 + rnd.uniform(-1.5, 1)
        g = rnd.randint(30, 72)
        colr = (rnd.randint(18, 42), g, rnd.randint(20, 42), 245)
        leaf(d, bx, by, ang, ln, rnd.uniform(1.3, 2.6), colr, bend=rnd.uniform(-0.25, 0.25))
    comp(base, lay, blur=0.25)

    # ---- folhagens escuras no primeiro plano esquerdo ----
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(11)
    for i in range(52):
        x0 = rnd.uniform(-8, 27); y0 = rnd.uniform(84, 136)
        ang = rnd.uniform(-2.9, -1.0) if rnd.random() < 0.55 else rnd.uniform(-0.3, 0.8)
        ln = rnd.uniform(8, 22); wd = rnd.uniform(2.0, 5.0)
        c = rnd.randint(9, 27)
        colr = (c, c + rnd.randint(2, 7), c - rnd.randint(0, 3), rnd.randint(195, 255))
        leaf(d, x0, y0, ang, ln, wd, colr, bend=rnd.uniform(-0.3, 0.3))
    line(d, [(2, 135), (9, 112), (18, 98)], (17, 17, 14, 255), 1.6)
    comp(base, lay, blur=0.5)

    # ---- folhagens grandes do primeiro plano direito ----
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(23)
    for i in range(44):
        x0 = rnd.uniform(184, 222); y0 = rnd.uniform(-4, 98)
        ang = rnd.uniform(1.5, 2.9) if rnd.random() < 0.72 else rnd.uniform(-0.4, 0.7)
        ln = rnd.uniform(10, 27); wd = rnd.uniform(2.8, 6.2)
        c = rnd.randint(7, 24)
        colr = (c, c + rnd.randint(2, 8), c - rnd.randint(0, 3), rnd.randint(205, 255))
        leaf(d, x0, y0, ang, ln, wd, colr, bend=rnd.uniform(-0.3, 0.3))
    line(d, [(205, -2), (202, 40), (207, 92)], (13, 15, 12, 255), 2.0)
    comp(base, lay, blur=0.65)
    # planta pequena no canto inferior direito
    lay = layer(); d = ImageDraw.Draw(lay)
    rnd = random.Random(29)
    for i in range(22):
        x0 = rnd.uniform(190, 215); y0 = rnd.uniform(96, 116)
        ang = rnd.uniform(-2.6, -1.1) if rnd.random() < 0.65 else rnd.uniform(0.2, 1.4)
        ln = rnd.uniform(5, 13); wd = rnd.uniform(1.4, 3.1)
        c = rnd.randint(18, 42)
        leaf(d, x0, y0, ang, ln, wd, (c, c + 13, c - 2, 238), bend=rnd.uniform(-0.25, 0.25))
    comp(base, lay, blur=0.45)

    # ---- poltrona e sofa em primeiro plano ----
    # poltrona escura ao fundo
    soft(base, [(33, 87), (43, 73), (57, 74), (62, 87), (60, 108), (39, 112), (32, 99)], (20, 16, 14), sigma=2.2, alpha=150)
    gpoly(base, catmull([(34, 88), (42, 74), (56, 75), (61, 87), (59, 106), (40, 110), (33, 99)], 10, True), (62, 47, 37), (30, 23, 19), 'v')
    gpoly(base, catmull([(38, 81), (46, 76), (55, 79), (57, 88), (42, 89)], 10, True), (82, 64, 49), (48, 37, 29), 'v')
    # braco/assento escuro
    gpoly(base, catmull([(55, 93), (80, 96), (86, 110), (83, 124), (60, 127), (51, 112)], 10, True), (62, 47, 37), (30, 23, 19), 'v')
    gpoly(base, catmull([(56, 94), (80, 97), (82, 105), (57, 103)], 10, True), (82, 65, 50), (48, 37, 29), 'v')
    # sombra do sofa no piso
    soft(base, [(8, 104), (84, 101), (92, 128), (22, 133), (4, 120)], (24, 18, 14), sigma=3.2, alpha=165)
    # almofada/sofa bege com forma suave e gradiente
    sofa_pts = catmull([(15, 96), (40, 88), (60, 95), (82, 112), (80, 127), (56, 129), (26, 129), (9, 113)], 12, True)
    gpoly(base, sofa_pts, (208, 189, 154), (132, 112, 84), 'd1')
    # luz superior do sofa
    gpoly(base, catmull([(16, 96), (40, 89), (56, 94), (35, 101), (13, 103)], 10, True), (238, 222, 190), (195, 174, 140), 'v')
    gpoly(base, catmull([(15, 103), (34, 98), (58, 108), (79, 120), (72, 127), (30, 121)], 10, True), (214, 195, 161), (164, 143, 112), 'v')
    # dobras suaves
    lay = layer(); d = ImageDraw.Draw(lay)
    line(d, [(25, 101), (34, 113), (42, 128)], (112, 92, 67, 150), 0.55)
    line(d, [(45, 98), (55, 112), (60, 126)], (116, 96, 71, 125), 0.5)
    line(d, [(14, 108), (26, 121), (32, 130)], (98, 80, 59, 125), 0.5)
    line(d, [(52, 108), (68, 119), (76, 125)], (235, 221, 193, 125), 0.5)
    comp(base, lay, blur=0.55)
    soft_ellipse(base, 58, 95, 88, 112, (118, 96, 70), sigma=2.0, alpha=80)

    # ---- barra preta do recorte inferior ----
    rect_layer = layer(); d = ImageDraw.Draw(rect_layer)
    rect(d, 0, 128.5, 216, 133, (8, 7, 7, 255))
    comp(base, rect_layer)

    # ---- luz/atmosfera ----
    soft_ellipse(base, -22, -14, 72, 56, (255, 247, 224), sigma=13, alpha=95)
    soft_ellipse(base, 82, 94, 180, 122, (255, 238, 204), sigma=7, alpha=70)
    soft_ellipse(base, 108, 18, 124, 30, (255, 244, 212), sigma=2.2, alpha=80)
    im = finish(base, seed=101, bloom=0.26, bloom_thr=188, soft=0.55, grain=3.2, vignette=0.32, contrast=1.04, sat=0.94)
    return im
