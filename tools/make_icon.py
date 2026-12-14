#!/usr/bin/env python3
"""Programmsymbol von Klavier: schwarzer Deckel mit Goldstreifen und
Achtelnote, roter Filz, Tastatur mit einer hellblau und einer blau
leuchtenden Taste, auf durchsichtigem Grund. In den 16 GEOS-Farben.

Erzeugt Klavier/kicon.goh (gross 64x40, normal 48x30, klein 32x20,
Werkzeug 15x15 - alle 4 Bit mit Maske), icon/klavier-64x40.pcx zum
Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf:  python3 make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,85),(255,255,85),(255,255,255)]
GEOS[13] = (255, 85, 255)
T = -1
BLACK, RED, LGRAY, DGRAY, LBLUE, LCYAN, YELLOW, WHITE = 0, 4, 7, 8, 9, 11, 14, 15


def rect(img, x0, y0, x1, y1, c):
    for y in range(max(0, y0), y1):
        for x in range(max(0, x0), x1):
            img[y][x] = c


def icon(W, H, w, h):
    """w x h = Groesse des Klaviers, mittig: schwarzer Deckel mit
    Goldstreifen und Note, roter Filz, Tastatur mit zwei leuchtenden Tasten"""
    img = [[T] * W for _ in range(H)]
    x0 = (W - w) // 2
    y0 = (H - h) // 2
    x1, y1 = x0 + w, y0 + h
    lid = max(3, round(h * 0.36))
    rect(img, x0, y0, x1, y0 + lid, BLACK)
    if h >= 18:
        # Goldstreifen und eine Achtelnote auf dem Deckel
        for x in range(x0 + 1, x1 - 1):
            img[y0 + lid - 2][x] = YELLOW
        nx = x0 + w // 2
        nh = lid - 4
        if nh >= 4:
            rect(img, nx - 2, y0 + nh - 1, nx + (1 if w < 40 else 2), y0 + nh + 1, WHITE)
            rect(img, nx + (0 if w < 40 else 1), y0 + 1, nx + (1 if w < 40 else 2), y0 + nh, WHITE)
            img[y0 + 2][nx + (1 if w < 40 else 2)] = WHITE
            if w >= 40:
                img[y0 + 3][nx + 3] = WHITE
    felt = 1 if h < 24 else 2
    rect(img, x0, y0 + lid, x1, y0 + lid + felt, RED)
    ky = y0 + lid + felt
    rect(img, x0, ky, x1, y1, WHITE)
    kw = 4 if w >= 40 else 3 if w >= 24 else 2
    n = w // kw
    kx0 = x0 + (w - n * kw) // 2
    lit_w = n // 2 - 1
    for i in range(n):
        x = kx0 + i * kw
        if i == lit_w:
            rect(img, x, ky, x + kw, y1, LCYAN)
        if kw >= 3:
            for y in range(ky, y1):
                img[y][x + kw - 1] = DGRAY
    pat = [1, 1, 0, 1, 1, 1, 0]
    bh = max(1, round((y1 - ky) * 0.6))
    for i in range(n - 1):
        if pat[i % 7]:
            bx = kx0 + (i + 1) * kw - 1
            bwid = 2 if kw >= 3 else 1
            c = LBLUE if i == lit_w + 1 else BLACK
            rect(img, bx - (bwid // 2), ky, bx - (bwid // 2) + bwid, ky + bh, c)
    # Rahmen links/rechts
    for y in range(y0, y1):
        img[y][x0] = BLACK
        img[y][x1 - 1] = BLACK
    return img


SIZES = [
    ('KLargeIconMoniker', 'large', 'icon', 64, 40, 56, 36),
    ('KSmallIconMoniker', 'standard', 'icon', 48, 30, 42, 28),
    ('KTinyIconMoniker', 'tiny', 'icon', 32, 20, 28, 18),
    ('KMiniIconMoniker', 'tiny', 'tool', 15, 15, 15, 13),
]


def bitmap(img):
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - Klavier-Symbol (Tastatur, durchsichtig) */\n\n']
imgs = []
for name, size, style, W, H, w, h in SIZES:
    img = icon(W, H, w, h)
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'Klavier', 'kicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([15 if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'klavier-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('kicon.goh, klavier-64x40.pcx und vorschau.png geschrieben')
