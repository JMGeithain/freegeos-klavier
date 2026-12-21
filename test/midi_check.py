#!/usr/bin/env python3
"""Gegenprobe mit der MIDI-Bibliothek mido.

  python3 midi_check.py erzeuge   schreibt out/MIDO.MID (Format 1, drei Spuren,
                                  Tempowechsel, SysEx, Tonhoehenrad, Druck,
                                  Schlagzeug, Cembalo)
  python3 midi_check.py pruefe    liest out/TEST.MID (vom Klavier geschrieben)
                                  und vergleicht out/mido_events.txt (vom
                                  Klavier gelesen) mit mido"""
import sys, mido

if sys.argv[1] == 'erzeuge':
    mf = mido.MidiFile(type=1, ticks_per_beat=384)
    t0 = mido.MidiTrack(); mf.tracks.append(t0)
    t0.append(mido.MetaMessage('track_name', name='Tempo'))
    t0.append(mido.MetaMessage('set_tempo', tempo=600000, time=0))
    t0.append(mido.MetaMessage('time_signature', numerator=3, denominator=4, time=0))
    t0.append(mido.MetaMessage('set_tempo', tempo=400000, time=768))
    t1 = mido.MidiTrack(); mf.tracks.append(t1)
    t1.append(mido.Message('sysex', data=[0x7e, 0x7f, 9, 1], time=0))
    t1.append(mido.Message('program_change', program=6, channel=2, time=0))
    t1.append(mido.Message('control_change', control=7, value=100, channel=2, time=0))
    seq = [(60, 384), (64, 384), (67, 384), (72, 384), (67, 192), (64, 192)]
    for n, d in seq:
        t1.append(mido.Message('note_on', note=n, velocity=90, channel=2, time=0))
        t1.append(mido.Message('pitchwheel', pitch=100, channel=2, time=10))
        t1.append(mido.Message('aftertouch', value=40, channel=2, time=10))
        t1.append(mido.Message('polytouch', note=n, value=30, channel=2, time=10))
        t1.append(mido.Message('note_off', note=n, velocity=0, channel=2, time=d - 30))
    t1.append(mido.Message('control_change', control=64, value=127, channel=2, time=0))
    t1.append(mido.Message('note_on', note=48, velocity=70, channel=2, time=0))
    t1.append(mido.Message('note_on', note=48, velocity=0, channel=2, time=200))
    t1.append(mido.Message('control_change', control=64, value=0, channel=2, time=184))
    t3 = mido.MidiTrack(); mf.tracks.append(t3)
    t3.append(mido.MetaMessage('track_name', name='Bass   '))
    t3.append(mido.Message('program_change', program=32, channel=1, time=0))
    for i, n in enumerate((36, 43, 36, 43, 41, 36)):
        t3.append(mido.Message('note_on', note=n, velocity=80, channel=1, time=0 if i == 0 else 4))
        t3.append(mido.Message('note_off', note=n, channel=1, time=380))
    t2 = mido.MidiTrack(); mf.tracks.append(t2)
    for i in range(6):
        t2.append(mido.Message('note_on', note=36, velocity=100, channel=9, time=0 if i == 0 else 300))
        t2.append(mido.Message('note_off', note=36, channel=9, time=84))
    mf.save('out/MIDO.MID')
    print('out/MIDO.MID geschrieben')
    sys.exit(0)

fails = 0
# 1. vom Klavier geschrieben
mf = mido.MidiFile('out/TEST.MID')
print('TEST.MID: Typ %d, %d Ticks je Viertel, %.3f s' % (mf.type, mf.ticks_per_beat, mf.length))
t = 0.0
got = []
for m in mf:
    t += m.time
    if m.type in ('note_on', 'note_off', 'control_change', 'program_change'):
        got.append((round(t * 1000), m.type, getattr(m, 'note', getattr(m, 'control', getattr(m, 'program', None)))))
print('  ', got)
want_types = ['program_change', 'note_on', 'note_off', 'note_on', 'control_change', 'note_off', 'control_change', 'note_on', 'note_off']
if [g[1] for g in got] != want_types:
    print('FEHLER: Reihenfolge'); fails += 1
if abs(got[2][0] - 500) > 2:
    print('FEHLER: Zeit e los', got[2]); fails += 1

# 2. vom Klavier gelesen
def compare(name, events):
    global fails
    mf = mido.MidiFile('out/' + name)
    want = []
    t = 0.0
    for m in mf:
        t += m.time
        if getattr(m, 'channel', None) == 9:
            continue
        ms = int(t * 1000 + 1e-6)
        if m.type == 'note_on' and m.velocity:
            want.append((ms, 0x90, m.note))
        elif m.type in ('note_on', 'note_off'):
            want.append((ms, 0x80, m.note))
        elif m.type == 'control_change' and m.control == 64:
            want.append((ms, 0xb0, 1 if m.value >= 64 else 0))
    got = [tuple(int(x, 0) for x in l.split()) for l in open('out/' + events)]
    print('%s: mido %d Ereignisse, Klavier %d' % (name, len(want), len(got)))
    if len(want) != len(got):
        print('FEHLER: Anzahl'); fails += 1
    # gleichzeitige Ereignisse duerfen anders sortiert sein
    w = sorted(want); g = sorted(got)
    bad = 0
    for a, b in zip(w, g):
        if a[1:] != b[1:] or abs(a[0] - b[0]) > 2:
            bad += 1
            if bad <= 5: print('FEHLER:', a, b)
    fails += bad

compare('MIDO.MID', 'mido_events.txt')
import os
if os.path.exists('out/EXTRA.MID'):
    compare('EXTRA.MID', 'extra_events.txt')
print('alles in Ordnung' if not fails else '%d FEHLER' % fails)
sys.exit(fails != 0)
