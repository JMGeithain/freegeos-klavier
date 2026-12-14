#!/usr/bin/env python3
"""Malt die Zeichenprotokolle des Pruefstands von Klavier (out/*.log) als PNG."""
import glob, os
from PIL import Image, ImageDraw, ImageFont
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
FONTS = {
    (False, False): '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',
    (True, False): '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',
    (True, True): '/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf',
    (False, True): '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Italic.ttf',
}
GEOSCH = {0x80: 'Ä', 0x85: 'Ö', 0x86: 'Ü', 0x8a: 'ä', 0x9a: 'ö', 0x9f: 'ü', 0xa7: 'ß'}
def col(a):
    f, r, g, b = map(int, a)
    return GEOS[r] if f == 0 else (r, g, b)
for path in sorted(glob.glob(os.path.join(os.path.dirname(__file__) or '.', 'out', '*.log'))):
    lines = open(path, encoding='latin-1').read().split('\n')
    W, H = map(int, lines[0].split()[1:3])
    im = Image.new('RGB', (W, H), GEOS[0]); d = ImageDraw.Draw(im)
    area = line = text = (0, 0, 0); lw = 1; size = 12; bold = ital = False
    for l in lines[1:]:
        if not l: continue
        p = l.split(); c = p[0]; a = p[1:]
        if c == 'AREA': area = col(a)
        elif c == 'LCOL': line = col(a)
        elif c == 'TCOL': text = col(a)
        elif c == 'LW': lw = max(1, int(a[0]))
        elif c == 'FONT': size = int(a[0])
        elif c == 'STYLE':
            st, rs = int(a[0]), int(a[1])
            bold = (bold or bool(st & 0x20)) and not (rs & 0x20)
            ital = (ital or bool(st & 0x10)) and not (rs & 0x10)
        elif c == 'FRECT':
            x0, y0, x1, y1 = map(int, a)
            if x1 > x0 and y1 > y0: d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=area)
        elif c == 'FELL': x0,y0,x1,y1 = map(int,a); d.ellipse([x0,y0,x1-1,y1-1], fill=area)
        elif c == 'DELL': x0,y0,x1,y1 = map(int,a); d.ellipse([x0,y0,x1,y1], outline=line)
        elif c == 'LINE': x0,y0,x1,y1 = map(int,a); d.line([x0,y0,x1,y1], fill=line, width=lw)
        elif c == 'FPOLY':
            n = int(a[0]); pts = [(int(a[1+2*i]), int(a[2+2*i])) for i in range(n)]
            # Gerade/Ungerade-Fuellung: einzeln per Maske (XOR)
            m = Image.new('1', (W, H), 0)
            md = ImageDraw.Draw(m)
            md.polygon(pts, fill=1)
            im.paste(area, mask=m)
        elif c == 'TEXT':
            x, y = int(a[0]), int(a[1]); s = l.split(' ', 3)[3]
            f = ImageFont.truetype(FONTS[(bold, ital)], max(6, int(size * 0.95)))
            d.text((x, y), s.translate(GEOSCH), font=f, fill=text)
    out = path[:-4] + '.png'
    if W < 700: im = im.resize((W * 2, H * 2), Image.NEAREST)
    im.save(out)
    print(out)
