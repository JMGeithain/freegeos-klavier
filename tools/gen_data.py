#!/usr/bin/env python3
"""Erzeugt Klavier/kdata.goh fuer Klavier (FreeGEOS):

  phaseStepTable        Phasenschritt (32 Bit) fuer die Noten 108..119
                        bei 11025 Hz
  frequencyTenthsTable  Frequenz in 1/10 Hz fuer die Noten 0..108 (Anzeige)
  sineTable256          sin * 4096, 256 Schritte (Wellentabellen, Tremolo)
  softClipTable         weiche Begrenzung (|x|/2 -> 0..127)
  attackHarmonics/      Teiltonstaerken je Instrument: Anschlag (hell)
  sustainHarmonics      und Klang danach; der Klang blendet dazwischen
  instrumentTable       Huellkurven und Eigenschaften je Instrument
  trebleClefPoints/     Violin- und Bassschluessel als Umriss (aus
  bassClefPoints        FreeSerif, GPL mit Schrift-Ausnahme), in
                        1/16 Linienabstand

Aufruf:  python3 gen_data.py"""
import math, os

here = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(here, '..', 'Klavier', 'kdata.goh')
RATE = 11025
SAMPLES_PER_CONTROL_STEP = 32
HARMONIC_COUNT = 24


def freq(n):
    return 440.0 * 2 ** ((n - 69) / 12)


inc = [round(freq(108 + i) * 2 ** 32 / RATE) for i in range(12)]
frequencyTenthsTable = [round(freq(n) * 10) for n in range(109)]
sineTable256 = [round(4096 * math.sin(2 * math.pi * i / 256)) for i in range(256)]
clip = [round(127 * math.tanh((2 * i) / 118.0)) for i in range(512)]


def coef(t):
    """Beiwert je Block: nach t Sekunden sind ~95 % des Weges geschafft"""
    if t <= 0:
        return 0
    return max(1, min(32767, round(32768 * (1 - math.exp(-SAMPLES_PER_CONTROL_STEP * 3 / (t * RATE))))))


def att(t):
    """Anstieg je Block (Q16 von 32767)"""
    return min(round(32767 * 65536 * SAMPLES_PER_CONTROL_STEP / (max(t, 0.0005) * RATE)), 32767 * 65536)


# ---------------------------------------------------------------- Instrumente
# Teiltoene: dict Teilton -> Staerke (0..255)
def spec(fn, n=HARMONIC_COUNT):
    return {h: fn(h) for h in range(1, n + 1)}


def pluck(p, k):
    return spec(lambda h: 255 * abs(math.sin(math.pi * h * p)) / h ** k / abs(math.sin(math.pi * p)))


def saw(k, n=HARMONIC_COUNT):
    return spec(lambda h: 255 / h ** k, n)


INSTR = [
    # name, GM, A, B, Anstieg, Abfall1, Stufe, Abfall2, Ausklang, Blende,
    #       Tastenstaffel, Anschlag->Laut, Anschlag->Hell, Schwebung (Cent),
    #       Tremolo (Tiefe %, Hz), Oktavlage, Pegel
    dict(name='Fl\\237gel', A=pluck(0.118, 0.85), B={1: 255, 2: 140, 3: 60, 4: 30, 5: 14, 6: 8, 7: 4},
         a=0.002, d1=0.35, lv=55, d2=7.0, rel=0.2, mo=1.4, ks=60, va=100, vb=80, det=0, trem=(0, 0), oct=0, gain=118),
    dict(name='E-Piano', A={1: 255, 2: 70, 3: 30, 7: 90, 8: 60, 9: 30}, B={1: 255, 2: 40, 3: 10},
         a=0.002, d1=0.6, lv=70, d2=5.0, rel=0.25, mo=0.45, ks=40, va=90, vb=90, det=0, trem=(18, 4.5), oct=0, gain=118),
    dict(name='Cembalo', A=pluck(0.09, 0.45), B=pluck(0.09, 0.9),
         a=0.001, d1=0.12, lv=70, d2=4.0, rel=0.07, mo=0.9, ks=70, va=12, vb=10, det=0, trem=(0, 0), oct=0, gain=100),
    dict(name='Kirchenorgel', A={1: 255, 2: 190, 3: 60, 4: 150, 6: 60, 8: 90, 12: 40, 16: 30},
         B={1: 255, 2: 190, 3: 60, 4: 150, 6: 60, 8: 90, 12: 40, 16: 30},
         a=0.06, d1=0, lv=100, d2=0, rel=0.15, mo=0, ks=0, va=0, vb=0, det=0, trem=(0, 0), oct=0, gain=92),
    dict(name='Jazz-Orgel', A={1: 200, 2: 255, 3: 200, 6: 210, 4: 30}, B={1: 200, 2: 255, 3: 200, 4: 30},
         a=0.004, d1=0, lv=100, d2=0, rel=0.03, mo=0.3, ks=0, va=0, vb=0, det=0, trem=(10, 6.5), oct=-12, gain=92),
    dict(name='Harmonium', A=saw(0.9, 16), B=saw(1.1, 14),
         a=0.09, d1=0, lv=100, d2=0, rel=0.12, mo=0.6, ks=0, va=30, vb=40, det=0, trem=(0, 0), oct=0, gain=88),
    dict(name='Akkordeon', A=spec(lambda h: 255 / h ** 0.8 if h % 2 or h < 6 else 120 / h ** 0.8, 16),
         B=spec(lambda h: 255 / h ** 0.8 if h % 2 or h < 6 else 120 / h ** 0.8, 16),
         a=0.04, d1=0, lv=100, d2=0, rel=0.08, mo=0, ks=0, va=40, vb=0, det=9, trem=(0, 0), oct=0, gain=90),
    dict(name='Celesta', A={1: 255, 2: 40, 4: 110, 6: 30, 9: 25}, B={1: 255, 2: 20},
         a=0.001, d1=0.2, lv=55, d2=2.5, rel=0.45, mo=0.35, ks=50, va=80, vb=60, det=0, trem=(0, 0), oct=12, gain=120),
    dict(name='Vibraphon', A={1: 255, 4: 120, 10: 40}, B={1: 255, 4: 25},
         a=0.002, d1=0.25, lv=70, d2=6.0, rel=0.7, mo=0.6, ks=30, va=85, vb=60, det=0, trem=(38, 5.5), oct=0, gain=118),
    dict(name='Spieluhr', A={1: 255, 3: 70, 5: 60, 8: 30}, B={1: 255, 3: 25},
         a=0.001, d1=0.1, lv=50, d2=1.6, rel=1.2, mo=0.3, ks=40, va=60, vb=40, det=0, trem=(0, 0), oct=12, gain=118),
    dict(name='Streicher', A=saw(1.0, 20), B=saw(1.25, 16),
         a=0.28, d1=0, lv=100, d2=0, rel=0.4, mo=1.2, ks=0, va=60, vb=60, det=6, trem=(0, 0), oct=0, gain=96),
    dict(name='Harfe', A=pluck(0.5, 1.1), B={1: 255, 2: 50, 3: 25, 4: 10},
         a=0.001, d1=0.06, lv=65, d2=3.0, rel=1.3, mo=0.35, ks=60, va=90, vb=70, det=0, trem=(0, 0), oct=0, gain=118),
]
for ins in INSTR:
    # Harfe: gezupft in der Mitte - nur ungerade Teiltoene waeren zu hohl
    if ins['name'] == 'Harfe':
        ins['A'] = spec(lambda h: 255 / h ** 1.3)
    for k in ('A', 'B'):
        for h, v in list(ins[k].items()):
            ins[k][h] = max(0, min(255, round(v)))


def harm_row(d):
    return [d.get(h, 0) for h in range(1, HARMONIC_COUNT + 1)]


# ---------------------------------------------------------------- Schluessel
def clef_points():
    from fontTools.ttLib import TTFont
    from fontTools.pens.basePen import BasePen
    font = TTFont('/usr/share/fonts/truetype/freefont/FreeSerif.ttf')
    cmap = font.getBestCmap()
    gs = font.getGlyphSet()
    SP = 170.0                                  # Linienabstand in Schrifteinheiten

    class Flat(BasePen):
        def __init__(self, gs):
            BasePen.__init__(self, gs)
            self.contours = []
            self.cur = None

        def _moveTo(self, p):
            self.cur = [p]

        def _lineTo(self, p):
            self.cur.append(p)

        def _curveToOne(self, p1, p2, p3):
            p0 = self.cur[-1]
            for i in range(1, 7):
                t = i / 6
                x = (1-t)**3*p0[0] + 3*(1-t)**2*t*p1[0] + 3*(1-t)*t*t*p2[0] + t**3*p3[0]
                y = (1-t)**3*p0[1] + 3*(1-t)**2*t*p1[1] + 3*(1-t)*t*t*p2[1] + t**3*p3[1]
                self.cur.append((x, y))

        def _qCurveToOne(self, p1, p2):
            p0 = self.cur[-1]
            for i in range(1, 5):
                t = i / 4
                x = (1-t)**2*p0[0] + 2*(1-t)*t*p1[0] + t*t*p2[0]
                y = (1-t)**2*p0[1] + 2*(1-t)*t*p1[1] + t*t*p2[1]
                self.cur.append((x, y))

        def _closePath(self):
            if self.cur:
                self.contours.append(self.cur)
            self.cur = None

    def rdp(pts, eps):
        if len(pts) < 3:
            return pts
        a, b = pts[0], pts[-1]
        dx, dy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(dx, dy) or 1
        dmax, idx = 0, 0
        for i in range(1, len(pts) - 1):
            d = abs(dy * (pts[i][0] - a[0]) - dx * (pts[i][1] - a[1])) / L
            if d > dmax:
                dmax, idx = d, i
        if dmax > eps:
            return rdp(pts[:idx + 1], eps)[:-1] + rdp(pts[idx:], eps)
        return [a, b]

    out = {}
    for cp, key in ((0x1D11E, 'G'), (0x1D122, 'F')):
        pen = Flat(gs)
        gs[cmap[cp]].draw(pen)
        cons = []
        for c in pen.contours:
            # Einheiten: 1/16 Linienabstand; y nach unten, 0 = unterste Linie
            q = [(round(x / SP * 16), round(-y / SP * 16)) for x, y in c]
            k = max(range(len(q)), key=lambda i: (q[i][0] - q[0][0]) ** 2 + (q[i][1] - q[0][1]) ** 2)
            q = rdp(q[:k + 1], 0.45)[:-1] + rdp(q[k:] + [q[0]], 0.45)[:-1]
            r = []
            for p in q:
                if not r or r[-1] != p:
                    r.append(p)
            if len(r) >= 3:
                cons.append(r)
        # ein einziger Umriss: Bruecken hin und zurueck heben sich beim
        # Gerade/Ungerade-Fuellen auf
        x0 = min(p[0] for c in cons for p in c)
        poly = []
        a0 = cons[0][0]
        for i, c in enumerate(cons):
            if i:
                poly.append(c[0])
            poly += c + [c[0]]
            if i:
                poly.append(a0)
        out[key] = [(x - x0, y) for x, y in poly]
    return out


clefs = clef_points()


def table(f, ctype, name, vals, per=12, w=6):
    f.write('static const %s %s[%d] = {\n' % (ctype, name, len(vals)))
    for i in range(0, len(vals), per):
        f.write('    ' + ', '.join(('%' + str(w) + 's') % v for v in vals[i:i + per]) + ',\n')
    f.write('};\n\n')


with open(OUT, 'w') as f:
    f.write('/* Erzeugt von tools/gen_data.py - nicht von Hand aendern. */\n\n')
    f.write('#define INSTRUMENT_COUNT %d\n#define HARMONIC_COUNT %d\n#define TREBLE_CLEF_POINT_COUNT %d\n#define BASS_CLEF_POINT_COUNT %d\n\n'
            % (len(INSTR), HARMONIC_COUNT, len(clefs['G']), len(clefs['F'])))
    table(f, 'dword', 'phaseStepTable', ['%dUL' % v for v in inc], 4, 12)
    table(f, 'word', 'frequencyTenthsTable', frequencyTenthsTable, 12, 5)
    table(f, 'sword', 'sineTable256', sineTable256, 12, 5)
    table(f, 'byte', 'softClipTable', clip, 16, 3)
    f.write('static const byte attackHarmonics[INSTRUMENT_COUNT][HARMONIC_COUNT] = {\n')
    for ins in INSTR:
        f.write('    { %s },\n' % ', '.join(str(v) for v in harm_row(ins['A'])))
    f.write('};\n\nstatic const byte sustainHarmonics[INSTRUMENT_COUNT][HARMONIC_COUNT] = {\n')
    for ins in INSTR:
        f.write('    { %s },\n' % ', '.join(str(v) for v in harm_row(ins['B'])))
    f.write('};\n\n')
    f.write('/* Anstieg, Abfall 1, Stufe, Abfall 2, Ausklang, Blende, Staffel,\n'
            ' * Anschlag->Laut, Anschlag->Hell, Schwebung, Tremolo-Tiefe,\n'
            ' * Tremolo-Schritt, Oktavlage, Pegel */\n')
    f.write('static const InstrumentDefinition instrumentTable[INSTRUMENT_COUNT] = {\n')
    for ins in INSTR:
        tdepth, trate = ins['trem']
        tstep = round(trate * SAMPLES_PER_CONTROL_STEP / RATE * 65536)     # 8.8 je Block auf 256 Schritte
        f.write('    { %dUL, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d },   /* %s */\n' % (
            att(ins['a']), coef(ins['d1']), ins['lv'], coef(ins['d2']), coef(ins['rel']),
            coef(ins['mo']), ins['ks'], ins['va'], ins['vb'], round(ins['det'] * 2.367),
            tdepth, tstep, ins['oct'], ins['gain'],
            ins['name'].replace('\\237', 'ue')))
    f.write('};\n\n')
    for key, name in (('G', 'trebleClefPoints'), ('F', 'bassClefPoints')):
        pts = clefs[key]
        f.write('static const sbyte %s[%d][2] = {\n' % (name, len(pts)))
        for i in range(0, len(pts), 8):
            f.write('    ' + ' '.join('{%4d,%4d},' % p for p in pts[i:i + 8]) + '\n')
        f.write('};\n\n')
    gm = [0] * 128
    for p in range(128):
        if p <= 3: v = 0
        elif p <= 5: v = 1
        elif p <= 7: v = 2
        elif p in (8, 9, 14): v = 7
        elif p == 10: v = 9
        elif p in (11, 12, 13): v = 8
        elif p in (16, 17, 18): v = 4
        elif p == 19: v = 3
        elif p == 20: v = 5
        elif p in (21, 22, 23): v = 6
        elif 24 <= p <= 31 or p == 46: v = 11
        elif 40 <= p <= 55: v = 10
        else: v = 0
        gm[p] = v
    table(f, 'byte', 'generalMidiMap', gm, 16, 2)
for k in clefs:
    xs = [p[0] for p in clefs[k]]; ys = [p[1] for p in clefs[k]]
    assert max(map(abs, xs + ys)) < 128, k
    print('Schluessel %s: %d Punkte, x %d..%d, y %d..%d' % (k, len(clefs[k]), min(xs), max(xs), min(ys), max(ys)))
print('kdata.goh geschrieben (%d Instrumente)' % len(INSTR))
