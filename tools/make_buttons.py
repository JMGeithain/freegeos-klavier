#!/usr/bin/env python3
"""Knopfbilder der Bedienleiste von Klavier: Aufnahme (roter Punkt),
Abspielen (gruenes Dreieck), Pause (zwei blaue Balken), Stopp (graues
Quadrat). 24 x 18 Punkte, 16 GEOS-Farben mit Maske (durchsichtig).

Erzeugt Klavier/kbutton.goh und icon/knoepfe.png (Vorschau).
Aufruf:  python3 make_buttons.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
T = -1
W, H = 24, 18


def blank():
    return [[T] * W for _ in range(H)]


def rec():
    img = blank()
    cx, cy, r = 11.5, 8.5, 6.6
    for y in range(H):
        for x in range(W):
            d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5
            if d <= r - 1.2:
                img[y][x] = 12              # hellrot
            elif d <= r:
                img[y][x] = 4               # dunkelroter Rand
    for x, y in ((9, 5), (10, 5), (9, 6)):
        img[y][x] = 15                      # Glanzpunkt
    return img


def play():
    img = blank()
    x0, x1, y0, y1 = 7, 18, 2, 15           # Dreieck nach rechts
    for y in range(y0, y1 + 1):
        half = (y1 - y0) / 2
        dy = abs(y - (y0 + half)) / half    # 0 in der Mitte, 1 oben/unten
        xe = x0 + (x1 - x0) * (1 - dy)
        for x in range(x0, int(xe) + 1):
            edge = x == x0 or x >= int(xe) or y in (y0, y1)
            img[y][x] = 2 if edge else 10   # dunkelgruener Rand, gruen
    return img


def pause():
    img = blank()
    for bx in (7, 13):
        for y in range(3, 15):
            for x in range(bx, bx + 4):
                edge = x in (bx, bx + 3) or y in (3, 14)
                img[y][x] = 1 if edge else 9
    return img


def stop():
    img = blank()
    for y in range(3, 15):
        for x in range(6, 18):
            edge = x in (6, 17) or y in (3, 14)
            img[y][x] = 0 if edge else 8
    return img


def bitmap(img):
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


BUTTONS = [('KRecMoniker', rec), ('KPlayMoniker', play),
           ('KPauseMoniker', pause), ('KStopMoniker', stop)]
parts = ['/* Erzeugt von tools/make_buttons.py - Knopfbilder der Bedienleiste\n'
         ' * (Aufnahme, Abspielen, Pause, Stopp), 24 x 18, 4 Bit mit Maske. */\n\n']
imgs = []
for name, fn in BUTTONS:
    img = fn()
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = tiny;\n    style = tool;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'Klavier', 'kbutton.goh'), 'w') as f:
    f.write(''.join(parts))

prev = Image.new('RGB', (len(imgs) * (W * 4 + 16) + 16, H * 4 + 16), (170, 170, 170))
for i, img in enumerate(imgs):
    im = Image.new('RGB', (W, H), (170, 170, 170))
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    prev.paste(im.resize((W * 4, H * 4), Image.NEAREST), (16 + i * (W * 4 + 16), 8))
prev.save(os.path.join(here, '..', 'icon', 'knoepfe.png'))
print('kbutton.goh und knoepfe.png geschrieben')
