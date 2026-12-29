/* Pruefstand fuer Klavier: Tonhoehen, Mehrstimmigkeit, Huellkurven, Pedal,
 * alle Klaenge, Hall, Bedienung, Akkordnamen, MIDI schreiben/lesen/spielen,
 * Bilder in mehreren Groessen */
#include <math.h>
#include <stdlib.h>
#include "harness_gen.c"

FILE *LOG;
dword mockTime = 1000;
int mockMax, fmNotes, dlgCount, mockWinW = 616, mockWinH = 300;
char mockSelName[64], mockSaveName[64];
unsigned char capBuf[11025 * 200];
long capN, capMax = sizeof capBuf;
static int fails;

#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* wie in FreeGEOS: die eigenen Grenzen des Inhalts bleiben leer,
 * die Groesse kommt nur vom Fenster */
static void resize(int w, int h)
{
    static int opened;
    mockWinW = w;
    mockWinH = h;
    if (!opened++) KContentClass_MSG_META_CONTENT_VIEW_WIN_OPENED(w, h, 0);
    else KContentClass_MSG_META_CONTENT_VIEW_SIZE_CHANGED(w, h, 0);
}

static void snap(const char *name)
{
    char p[256];
    sprintf(p, "out/%s.log", name);
    fclose(LOG);
    LOG = fopen(p, "w");
    fprintf(LOG, "SIZE %d %d\n", mockWinW, mockWinH);
    KPianoClass_MSG_VIS_DRAW(1);
    fclose(LOG);
    LOG = fopen("/dev/null", "w");
}

/* Zeit laufen lassen: je Tick Pumpe und Wiedergabe */
static void run(dword ticks)
{
    dword i;
    for (i = 0; i < ticks; i++) {
        mockTime++;
        if (pumpTimerPending) KProcessClass_MSG_KP_PUMP();
        if (sequenceTimerHandle) KContentClass_MSG_KL_TICK();
    }
}

static void quiet(void)
{
    KProcessClass_MSG_KP_ALL_OFF();
    run(600);
}

static void wav(const char *name, long from, long to)
{
    char p[256];
    FILE *f;
    long n = to - from;
    unsigned int v;
    sprintf(p, "out/%s.wav", name);
    f = fopen(p, "wb");
    fwrite("RIFF", 1, 4, f); v = 36 + n; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    { unsigned short a[2] = { 1, 1 }; fwrite(a, 2, 2, f); }
    v = 11025; fwrite(&v, 4, 1, f); fwrite(&v, 4, 1, f);
    { unsigned short a[2] = { 1, 8 }; fwrite(a, 2, 2, f); }
    fwrite("data", 1, 4, f); v = n; fwrite(&v, 4, 1, f);
    fwrite(capBuf + from, 1, n, f);
    fclose(f);
}

static double rms(long from, long to)
{
    double s = 0;
    long i;
    if (to <= from) return 0;
    for (i = from; i < to; i++) s += (capBuf[i] - 128.0) * (capBuf[i] - 128.0);
    return sqrt(s / (to - from));
}

static long clipped(long from, long to)
{
    long i, c = 0;
    for (i = from; i < to; i++) if (capBuf[i] <= 1 || capBuf[i] >= 255) c++;
    return c;
}

/* Staerke einer Frequenz (Goertzel, mit Fenster) */
static double goertzel(long from, long to, double f)
{
    double w = 2 * M_PI * f / 11025, c = 2 * cos(w), s0, s1 = 0, s2 = 0;
    long i, n = to - from;
    for (i = 0; i < n; i++) {
        double win = 0.5 - 0.5 * cos(2 * M_PI * i / n);
        s0 = (capBuf[from + i] - 128.0) * win + c * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return sqrt(s1 * s1 + s2 * s2 - c * s1 * s2) / n;
}

static void note(byte n, byte v)
{
    KProcessClass_MSG_KP_NOTE(n, v);
}

static int voicesOn(void)
{
    int i, c = 0;
    for (i = 0; i < MAX_SYNTH_VOICES; i++) if (synthVoices[i].active) c++;
    return c;
}

static void key(word ch, word flags)
{
    KContentClass_MSG_META_KBD_CHAR(ch, flags, 0);
}

static void mouse(int what, int x, int y)
{
    MouseReturnParams r;
    if (what == 0) KPianoClass_MSG_META_START_SELECT(x, y, 0, &r);
    else if (what == 1) KPianoClass_MSG_META_PTR(x, y, 0, &r);
    else KPianoClass_MSG_META_END_SELECT(x, y, 0, &r);
}

/* Mitte der weissen Taste n (Bildschirmpunkte) */
static int whiteMid(byte n)
{
    word i = WhiteKeyNumber(n) - WhiteKeyNumber(lowestVisibleNote);
    return (WhiteKeyX(i) + WhiteKeyX(i + 1)) / 2;
}

static void chooseInstrument(int instrumentIndex)
{
    KContentClass_MSG_KL_SET_INSTRUMENT(instrumentIndex);
}

static const char *instrumentNames[INSTRUMENT_COUNT] = {
    "00-fluegel", "01-e-piano", "02-cembalo", "03-kirchenorgel", "04-jazz-orgel",
    "05-harmonium", "06-akkordeon", "07-celesta", "08-vibraphon", "09-spieluhr",
    "10-streicher", "11-harfe"
};

static void chord(const byte *n, int c, const char *want)
{
    char buf[64];
    int i;
    memset(heldKeySources, 0, sizeof heldKeySources);
    for (i = 0; i < c; i++) heldKeySources[n[i]] = SOURCE_KEYBOARD;
    {
        byte nl[24];
        word cnt = 0, k;
        for (k = 0; k < 128; k++) if (heldKeySources[k]) nl[cnt++] = (byte) k;
        BuildChordName(buf, nl, cnt);
    }
    printf("  Akkord: %-16s (Soll %s)\n", buf, want);
    CHECK(strcmp(buf, want) == 0, "Akkordname %s statt %s", buf, want);
    memset(heldKeySources, 0, sizeof heldKeySources);
}

/* MIDI-Datei Format 1 mit zwei Spuren, Tempowechsel, laufendem Status,
 * Schlagzeug (wird ausgelassen) und Programmwechsel Kirchenorgel */
static void writeMulti(void)
{
    static const byte f[] = {
        'M','T','h','d', 0,0,0,6, 0,1, 0,2, 0,96,
        'M','T','r','k', 0,0,0,19,
        0x00, 0xff,0x51,0x03, 0x07,0xa1,0x20,           /* 500000 */
        0x81,0x40, 0xff,0x51,0x03, 0x03,0xd0,0x90,      /* nach 192: 250000 */
        0x00, 0xff,0x2f,0x00,
        'M','T','r','k', 0,0,0,46,
        0x00, 0xc0, 19,                                 /* Kirchenorgel */
        0x00, 0x90, 60, 100,
        0x00, 0x99, 36, 100,                            /* Schlagzeug */
        0x60, 0x90, 60, 0,                              /* aus (Anschlag 0) */
        0x60, 64, 90,                                   /* laufender Status */
        0x00, 0xb0, 64, 127,                            /* Pedal */
        0x60, 0x80, 64, 0,
        0x00, 0xb0, 64, 0,
        0x60, 0x90, 67, 80,
        0x60, 0x80, 67, 0,
        0x00, 0xff,0x2f,0x00,
    };
    FILE *o = fopen("out/MULTI.MID", "wb");
    fwrite(f, 1, sizeof f, o);
    fclose(o);
    o = fopen("out/KAPUTT.MID", "wb");
    fwrite("MThd\0\0\0\6\0\0\0\1", 1, 12, o);
    fclose(o);
}

int main(void)
{
    long a, b;
    int i, k;
    double f, r1, r2;

    LOG = fopen("/dev/null", "w");
    ReadSettings();
    InitializeSound();
    /* Spielflaeche meldet die Groesse der Ansicht */
    resize(700, 360);
    CHECK(KPianoClass_MSG_VIS_RECALC_SIZE() == MAKE_SIZE_DWORD(700, 360), "Groesse der Spielflaeche");
    resize(616, 300);

    /* ---- Tonhoehe aller Klaenge (A4), Oktavlage beachtet ---- */
    for (i = 0; i < INSTRUMENT_COUNT; i++) {
        double want = 440.0 * pow(2, instrumentTable[i].octaveShiftSemitones / 12.0), g0, g1;
        chooseInstrument(i);
        capN = 0;
        note(69, 100);
        run(60);
        g0 = goertzel(3000, 9000, want);
        g1 = goertzel(3000, 9000, want * 1.0595);
        printf("%-16s A4: %.0f Hz  Staerke %.1f (Nachbar %.1f)\n", instrumentNames[i], want, g0, g1);
        CHECK(g0 > 4 * g1 && g0 > 1, "%s: Grundton fehlt", instrumentNames[i]);
        note(69, 0);
        quiet();
    }

    /* ---- Mehrstimmig: C-Dur-Dreiklang auf dem Fluegel ---- */
    chooseInstrument(0);
    capN = 0;
    note(60, 100); note(64, 100); note(67, 100);
    run(60);
    CHECK(voicesOn() == 3, "3 Stimmen (%d)", voicesOn());
    {
        double c = goertzel(2000, 8000, 261.63), e = goertzel(2000, 8000, 329.63);
        double g = goertzel(2000, 8000, 392.0), x = goertzel(2000, 8000, 300.0);
        printf("Dreiklang: c %.1f  e %.1f  g %.1f  (300 Hz: %.1f)\n", c, e, g, x);
        CHECK(c > 5 * x && e > 5 * x && g > 5 * x, "Dreiklang nicht dreistimmig");
    }
    wav("dreiklang", 0, capN);
    note(60, 0); note(64, 0); note(67, 0);
    quiet();

    /* ---- Huellkurven: Fluegel verklingt, Orgel haelt ---- */
    capN = 0;
    note(57, 110);
    run(240);                                   /* 4 s halten */
    r1 = rms(1100, 3300);
    r2 = rms(capN - 4400, capN - 2200);
    printf("Fluegel gehalten: Anfang %.1f, nach 3,6 s %.1f\n", r1, r2);
    CHECK(r2 < r1 * 0.6 && r2 > 1, "Fluegel soll langsam verklingen");
    a = capN;
    note(57, 0);
    run(60);
    printf("Fluegel losgelassen: nach 0,5 s %.2f\n", rms(a + 5000, a + 6000));
    CHECK(rms(a + 5000, a + 6000) < r2 * 0.3, "Daempfer");
    quiet();
    chooseInstrument(3);
    capN = 0;
    note(57, 110);
    run(240);
    r1 = rms(2200, 4400);
    r2 = rms(capN - 4400, capN - 2200);
    printf("Kirchenorgel gehalten: %.1f -> %.1f\n", r1, r2);
    CHECK(fabs(r2 / r1 - 1) < 0.1, "Orgel soll gleich laut bleiben");
    note(57, 0);
    quiet();

    /* ---- Anschlag: leise / laut ---- */
    chooseInstrument(0);
    capN = 0; note(60, 30); run(30); r1 = rms(500, 3000); note(60, 0); quiet();
    capN = 0; note(60, 127); run(30); r2 = rms(500, 3000); note(60, 0); quiet();
    printf("Anschlag 30: %.1f, Anschlag 127: %.1f\n", r1, r2);
    CHECK(r2 > 2.5 * r1 && r2 < 8 * r1, "Anschlagdynamik");
    chooseInstrument(3);
    capN = 0; note(60, 30); run(30); r1 = rms(1500, 3000); note(60, 0); quiet();
    capN = 0; note(60, 127); run(30); r2 = rms(1500, 3000); note(60, 0); quiet();
    CHECK(fabs(r1 / r2 - 1) < 0.05, "Orgel ohne Anschlagdynamik (%.1f / %.1f)", r1, r2);

    /* ---- Haltepedal ---- */
    chooseInstrument(0);
    capN = 0;
    note(62, 100);
    run(10);
    KProcessClass_MSG_KP_PEDAL(1);
    note(62, 0);
    run(60);
    r1 = rms(capN - 2000, capN);
    printf("Pedal: 1 s nach dem Loslassen %.1f", r1);
    CHECK(r1 > 5, "Pedal haelt den Ton");
    KProcessClass_MSG_KP_PEDAL(0);
    run(60);
    printf(", nach Pedal los %.2f\n", rms(capN - 2000, capN));
    CHECK(rms(capN - 2000, capN) < r1 * 0.2, "Pedal los daempft");
    quiet();

    /* ---- 14 Toene: Stimmen werden geteilt, nichts uebersteuert stark ---- */
    capN = 0;
    for (k = 0; k < 14; k++) { note(48 + 2 * k, 120); run(2); }
    run(60);
    printf("14 Toene: %d Stimmen klingen, uebersteuert %.1f %%\n", voicesOn(),
           100.0 * clipped(0, capN) / capN);
    CHECK(voicesOn() == MAX_SYNTH_VOICES, "Stimmenzahl");
    CHECK(clipped(0, capN) < capN / 30, "zu stark uebersteuert");
    for (k = 0; k < 14; k++) note(48 + 2 * k, 0);
    quiet();

    /* ---- alle Klaenge: Melodie und Akkord, Pegel, WAV ---- */
    for (i = 0; i < INSTRUMENT_COUNT; i++) {
        static const byte mel[] = { 60, 62, 64, 65, 67, 69, 71, 72 };
        double r;
        chooseInstrument(i);
        capN = 0;
        for (k = 0; k < 8; k++) {
            note(mel[k], 90);
            run(14);
            note(mel[k], 0);
            run(2);
        }
        note(48, 100); note(55, 100); note(64, 100); note(72, 100);
        run(90);
        note(48, 0); note(55, 0); note(64, 0); note(72, 0);
        run(150);
        r = rms(0, capN);
        printf("%-16s Pegel %5.1f  uebersteuert %4.2f %%\n", instrumentNames[i], r,
               100.0 * clipped(0, capN) / capN);
        wav(instrumentNames[i], 0, capN);
        CHECK(r > 6, "%s zu leise", instrumentNames[i]);
        CHECK(clipped(0, capN) < capN / 40, "%s uebersteuert", instrumentNames[i]);
        quiet();
    }

    /* ---- Hall ---- */
    chooseInstrument(3);
    KProcessClass_MSG_KP_SET_HALL(0);
    capN = 0; note(60, 100); run(30); note(60, 0); run(60);
    r1 = rms(5500 + 2500, 5500 + 4000);
    quiet();
    KProcessClass_MSG_KP_SET_HALL(3);
    capN = 0; note(60, 100); run(30); note(60, 0); run(60);
    r2 = rms(5500 + 2500, 5500 + 4000);
    printf("Ausklang ohne Hall %.2f, Kirche %.2f\n", r1, r2);
    CHECK(r2 > 3 * r1 + 1, "Hall hoerbar");
    wav("kirche", 0, capN);
    quiet();
    KProcessClass_MSG_KP_SET_HALL(1);

    /* ---- FM-Ersatz ---- */
    KProcessClass_MSG_KP_SET_OUTPUT(OUTPUT_SYNTHESIZER);
    fmNotes = 0;
    note(60, 100); note(64, 100); note(67, 100);
    CHECK(fmNotes == 3, "FM: drei Toene (%d)", fmNotes);
    KProcessClass_MSG_KP_PEDAL(1);
    note(60, 0);
    CHECK(fmVoiceNote[0] == 60, "FM: Pedal haelt");
    KProcessClass_MSG_KP_PEDAL(0);
    CHECK(fmVoiceNote[0] == NO_NOTE, "FM: Pedal los");
    KProcessClass_MSG_KP_ALL_OFF();
    KProcessClass_MSG_KP_SET_OUTPUT(OUTPUT_DIGITAL);
    chooseInstrument(0);

    /* ---- Computertastatur ---- */
    resize(616, 300);
    key('y', CF_FIRST_PRESS);
    CHECK(heldKeySources[48] == SOURCE_KEYBOARD && synthVoices[0].active && synthVoices[0].note == 48, "Y = c (48)");
    key('e', CF_FIRST_PRESS);
    CHECK(heldKeySources[64], "E = e' (64)");
    key('e', CF_REPEAT_PRESS);
    key('E', CF_RELEASE);
    CHECK(!heldKeySources[64], "E los");
    key(0x9a, CF_FIRST_PRESS);
    CHECK(heldKeySources[63], "oe = dis' (63)");
    key(0x9a, CF_RELEASE);
    key(' ', CF_FIRST_PRESS);
    CHECK(pedalStateSent && pedalDown, "Leertaste = Pedal");
    key('Y', CF_RELEASE);
    CHECK(!heldKeySources[48] && synthVoices[0].active && synthVoices[0].envelopeStage != 3, "mit Pedal klingt c weiter");
    key(' ', CF_RELEASE);
    CHECK(!pedalStateSent && synthVoices[0].envelopeStage == 3, "Pedal los");
    key(VC_RIGHT | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(keyboardBaseNote == 60, "Spiellage hoch");
    key('y', CF_FIRST_PRESS);
    CHECK(heldKeySources[60], "Y nach Spiellage hoch = c'");
    key('y', CF_RELEASE);
    key(VC_LEFT | (CS_CONTROL << 8), CF_FIRST_PRESS);
    key(VC_DOWN | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(currentInstrument == 1, "Pfeil runter = naechster Klang");
    key(VC_UP | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(currentInstrument == 0, "Pfeil hoch = voriger Klang");
    key(VC_F11 | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(mockMax == 1, "F11 = Vollbild");
    key(VC_F11 | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(mockMax == 0, "F11 = zurueck");
    quiet();

    /* ---- Maus: Tasten, Anschlag, Gleiten ---- */
    printf("Tastatur 616x300: Tasten %d..%d, %d weisse, oben %d, unten %d, schwarz %dx%d\n",
           lowestVisibleNote, highestVisibleNote, whiteKeyCount, keyboardTop, keyboardBottom, blackKeyWidth, blackKeyHeight);
    mouse(0, whiteMid(60), keyboardBottom - 8);
    CHECK(heldKeySources[60] == SOURCE_MOUSE, "Klick c'");
    k = synthVoices[0].attackLevel;
    mouse(2, whiteMid(60), keyboardBottom - 8);
    mouse(0, whiteMid(60), keyboardTop + blackKeyHeight + 3);
    CHECK(heldKeySources[60] && synthVoices[0].attackLevel < k, "hinten angeschlagen = leiser (%d / %d)", synthVoices[0].attackLevel, k);
    mouse(1, whiteMid(62), keyboardTop + blackKeyHeight + 3);
    CHECK(!heldKeySources[60] && heldKeySources[62], "gleiten auf d'");
    mouse(1, WhiteKeyX(WhiteKeyNumber(60) - WhiteKeyNumber(lowestVisibleNote) + 1), keyboardTop + 10);
    CHECK(heldKeySources[61], "schwarze Taste cis'");
    snap("maus-cis");
    mouse(2, 0, 0);
    CHECK(!heldKeySources[61] && !heldKeySources[62], "Maus los");
    quiet();

    /* ---- Akkord- und Intervallnamen ---- */
    { byte n[] = { 60, 64, 67 }; chord(n, 3, "C-Dur"); }
    { byte n[] = { 57, 60, 64 }; chord(n, 3, "a-Moll"); }
    { byte n[] = { 52, 60, 67 }; chord(n, 3, "C-Dur/E"); }
    { byte n[] = { 55, 59, 62, 65 }; chord(n, 4, "G7"); }
    { byte n[] = { 60, 63, 66 }; chord(n, 3, "c vermindert"); }
    { byte n[] = { 61, 65, 68 }; chord(n, 3, "Des-Dur"); }
    { byte n[] = { 49, 58, 61, 64, 67 }; chord(n, 5, "Cisdim7"); }
    { byte n[] = { 54, 57, 60, 64 }; chord(n, 4, "Fism7b5"); }
    { byte n[] = { 54, 57, 61 }; chord(n, 3, "fis-Moll"); }
    { byte n[] = { 60, 64, 67, 71 }; chord(n, 4, "Cmaj7"); }
    { byte n[] = { 48, 60, 64, 67, 72 }; chord(n, 5, "C-Dur"); }
    { byte n[] = { 60, 67 }; chord(n, 2, "Quinte"); }
    { byte n[] = { 60, 72 }; chord(n, 2, "Oktave"); }
    { byte n[] = { 60, 76 }; chord(n, 2, "gro\247e Terz + Okt."); }
    { byte n[] = { 69 }; chord(n, 1, "a'"); }
    { byte n[] = { 21 }; chord(n, 1, "A2"); }
    { byte n[] = { 36 }; chord(n, 1, "C"); }
    { byte n[] = { 108 }; chord(n, 1, "c'''''"); }

    /* ---- Aufnahme ---- */
    KContentClass_MSG_KL_RECORD();
    CHECK(songMode == SONG_RECORDING, "Aufnahme laeuft");
    run(30);                                    /* Stille vor dem ersten Ton faellt weg */
    key('c', CF_FIRST_PRESS);  run(30);
    key('c', CF_RELEASE);      run(6);
    key('b', CF_FIRST_PRESS);  run(30);
    key(' ', CF_FIRST_PRESS);
    key('b', CF_RELEASE);      run(30);
    key(' ', CF_RELEASE);
    mouse(0, whiteMid(72), keyboardBottom - 8); run(30);
    snap("aufnahme");
    KContentClass_MSG_KL_STOP();
    CHECK(songMode == SONG_IDLE, "Aufnahme aus");
    printf("Aufnahme: %d Ereignisse\n", songEventCount);
    CHECK(usedChannelMask == 1 && channelProgram[0] == 0, "Aufnahme auf Kanal 1 (%04x)", usedChannelMask);
    CHECK(songEventCount == 8, "8 Ereignisse (%d)", songEventCount);
    mouse(2, whiteMid(72), keyboardBottom - 8);
    CHECK(songEventCount == 8, "nach Stopp nichts mehr aufnehmen");
    {
        SongEvent *e = (SongEvent *) MemLock(songHandle);
        CHECK(e[0].timeMs == 0 && e[0].eventType == EVENT_NOTE_ON && e[0].dataByte1 == 52, "1. Ereignis e");
        CHECK(e[1].eventType == EVENT_NOTE_OFF && e[1].timeMs == 500, "e los nach 500 ms (%u)", (unsigned) e[1].timeMs);
        CHECK(e[3].eventType == EVENT_PEDAL && e[3].dataByte1 == 1, "Pedal aufgenommen");
        CHECK(e[7].eventType == EVENT_NOTE_OFF && e[7].dataByte1 == 72, "beim Stopp losgelassen");
        MemUnlock(songHandle);
    }
    /* ---- speichern ---- */
    remove("out/TEST.MID");
    strcpy(mockSaveName, "TEST");
    KProcessClass_MSG_KP_SAVE_MIDI();
    {
        FILE *o = fopen("out/TEST.MID", "rb");
        long n = 0;
        CHECK(o != 0, "TEST.MID geschrieben");
        if (o) { fseek(o, 0, SEEK_END); n = ftell(o); fclose(o); }
        printf("TEST.MID: %ld Bytes\n", n);
    }
    /* ---- wieder laden und abspielen ---- */
    ClearSong();
    strcpy(mockSelName, "TEST.MID");
    KProcessClass_MSG_KP_OPEN_MIDI();
    CHECK(songMode == SONG_PLAYING, "nach dem Laden wird gespielt");
    CHECK(songEventCount == 8, "8 Ereignisse gelesen (%d)", songEventCount);
    {
        SongEvent *e = (SongEvent *) MemLock(songHandle);
        CHECK(e[1].timeMs >= 499 && e[1].timeMs <= 501, "Zeit nach Speichern/Laden (%u)", (unsigned) e[1].timeMs);
        CHECK(e[3].eventType == EVENT_PEDAL && e[3].dataByte1 == 1, "Pedal gelesen");
        MemUnlock(songHandle);
    }
    capN = 0;
    run(20);
    CHECK(heldKeySources[52] == SOURCE_SONG, "Wiedergabe: e klingt");
    key(VC_F5 | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(songMode == SONG_PAUSED, "F5 = Pause");
    key(VC_F5 | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(songMode == SONG_PLAYING, "F5 = weiter");
    run(2);
    snap("wiedergabe");
    run(60);
    CHECK(pedalStateSent, "Wiedergabe: Pedal");
    run(200);
    CHECK(songMode == SONG_IDLE, "Wiedergabe zu Ende");
    for (i = 0; i < 128; i++) CHECK(!heldKeySources[i], "Taste %d haengt", i);
    CHECK(!pedalStateSent, "Pedal am Ende los");
    printf("Wiedergabe: %ld Abtastwerte, Pegel %.1f\n", capN, rms(0, capN));
    CHECK(rms(0, capN) > 5, "Wiedergabe hoerbar");
    quiet();

    /* ---- Format 1, Tempowechsel, Programmwechsel ---- */
    writeMulti();
    strcpy(mockSelName, "MULTI.MID");
    KProcessClass_MSG_KP_OPEN_MIDI();
    printf("MULTI.MID: %d Ereignisse, Klang %d\n", songEventCount, currentInstrument);
    CHECK(currentInstrument == 3, "Programmwechsel -> Kirchenorgel");
    {
        static const struct { dword timeMs; byte eventType, dataByte1; } want[] = {
            /* 96 Ticks = 500 ms, nach Tick 192 nur noch 250 ms */
            { 0, EVENT_NOTE_ON, 60 }, { 500, EVENT_NOTE_OFF, 60 }, { 1000, EVENT_NOTE_ON, 64 },
            { 1000, EVENT_PEDAL, 1 }, { 1250, EVENT_NOTE_OFF, 64 }, { 1250, EVENT_PEDAL, 0 },
            { 1500, EVENT_NOTE_ON, 67 }, { 1750, EVENT_NOTE_OFF, 67 },
        };
        SongEvent *e = (SongEvent *) MemLock(songHandle);
        CHECK(songEventCount == 8, "MULTI: 8 Ereignisse (%d)", songEventCount);
        for (i = 0; i < 8 && i < songEventCount; i++) {
            CHECK(e[i].timeMs == want[i].timeMs && e[i].eventType == want[i].eventType && e[i].dataByte1 == want[i].dataByte1,
                  "MULTI %d: %u %02x %d (Soll %u %02x %d)", i, (unsigned) e[i].timeMs, e[i].eventType,
                  e[i].dataByte1, (unsigned) want[i].timeMs, want[i].eventType, want[i].dataByte1);
        }
        MemUnlock(songHandle);
    }
    /* Tempo 50 % */
    KContentClass_MSG_KL_SET_TEMPO(MakeWWFixed(50));
    KContentClass_MSG_KL_STOP();                /* Abspielen = von vorn */
    KContentClass_MSG_KL_PLAY();
    run(50);                                    /* 0,83 s bei halbem Tempo = 417 ms */
    CHECK(heldKeySources[60], "halbes Tempo: c' klingt noch");
    run(30);                                    /* 1,33 s = 667 ms */
    CHECK(!heldKeySources[60] && !heldKeySources[64], "halbes Tempo: Pause");
    run(50);                                    /* 2,17 s = 1083 ms */
    CHECK(heldKeySources[64], "halbes Tempo: jetzt e'");
    KContentClass_MSG_KL_SET_TEMPO(MakeWWFixed(100));
    KContentClass_MSG_KL_STOP();
    for (i = 0; i < 128; i++) CHECK(!heldKeySources[i], "Stopp: Taste %d haengt", i);
    quiet();
    /* mit mido erzeugte Datei (midi_check.py erzeuge) */
    {
        FILE *o = fopen("out/MIDO.MID", "rb");
        if (o) {
            fclose(o);
            strcpy(mockSelName, "MIDO.MID");
            KProcessClass_MSG_KP_OPEN_MIDI();
            CHECK(currentInstrument == 2, "MIDO: Programm 6 -> Cembalo (%d)", currentInstrument);
            /* Stimmen: Kanal 3 (Cembalo, ohne Spurnamen) und Kanal 2 (Bass) */
            printf("MIDO: Kanaele %04x, Namen '%s' '%s', Programme %d %d\n", usedChannelMask,
                   channelName[1], channelName[2], channelProgram[1], channelProgram[2]);
            CHECK(usedChannelMask == 0x0006, "MIDO: Kanaele 2 und 3 (%04x)", usedChannelMask);
            CHECK(strcmp(channelName[1], "Bass") == 0 && channelProgram[1] == 32, "MIDO: Bass");
            CHECK(channelName[2][0] == 0 && channelProgram[2] == 6, "MIDO: Kanal 3 ohne Namen, Cembalo");
            {
                char lb[48];
                BuildVoiceLabel(lb, 2);
                CHECK(strcmp(lb, "3 Cembalo") == 0, "Kachelname '%s'", lb);
                BuildVoiceLabel(lb, 1);
                CHECK(strcmp(lb, "2 Bass") == 0, "Kachelname '%s'", lb);
            }
            /* Uebersicht einblenden, Wiedergabe laeuft */
            KContentClass_MSG_KL_SET_SHOW(SHOW_STAFF | SHOW_NAMES | SHOW_VOICES);
            run(20);
            CHECK(channelNoteCount[1] == 1 && channelNoteCount[2] == 1, "beide Stimmen klingen (%d %d)", channelNoteCount[1], channelNoteCount[2]);
            CHECK(songNoteChannel[36] == 1 && songNoteChannel[60] == 2, "Tasten kennen ihre Stimme");
            CHECK(LitKeyColor(36, FALSE) == COLOR_CHANNEL + 1 && LitKeyColor(60, FALSE) == COLOR_CHANNEL + 2, "Stimmenfarben");
            snap("stimmen");
            /* Klick auf die Kachel "2 Bass" (erste Kachel) schaltet sie stumm */
            {
                sword x0, y0, x1, y1;
                VoiceTileRect(0, &x0, &y0, &x1, &y1);
                mouse(0, (x0 + x1) / 2, (y0 + y1) / 2);
                mouse(2, (x0 + x1) / 2, (y0 + y1) / 2);
            }
            CHECK(mutedChannelMask == 0x0002 && !heldKeySources[36], "Bass stumm, Ton aus");
            CHECK(heldKeySources[60] || heldKeySources[64], "Cembalo spielt weiter");
            run(100);
            for (i = 30; i < 48; i++) CHECK(!heldKeySources[i], "stummer Bass spielt Taste %d", i);
            snap("stimmen-bass-aus");
            /* Pause und weiter */
            KContentClass_MSG_KL_PLAY();
            CHECK(songMode == SONG_PAUSED, "Pause");
            for (i = 0; i < 128; i++) CHECK(!heldKeySources[i], "Pause: Taste %d haengt", i);
            k = playbackEventIndex;
            run(120);
            CHECK(playbackEventIndex == k && playButtonShowsPause == FALSE, "in der Pause steht alles");
            snap("pause");
            KContentClass_MSG_KL_PLAY();
            CHECK(songMode == SONG_PLAYING && playButtonShowsPause, "weiter");
            run(40);
            CHECK(playbackEventIndex > k, "spielt weiter ab der Stelle");
            /* Alle Stimmen einschalten */
            KContentClass_MSG_KL_ALL_VOICES();
            CHECK(mutedChannelMask == 0, "alle Stimmen an");
            /* gespeichert werden die Kanaele mit */
            KContentClass_MSG_KL_STOP();
            CHECK(songMode == SONG_IDLE && !playButtonShowsPause, "Stopp");
            remove("out/KANAL.MID");
            strcpy(mockSaveName, "KANAL.MID");
            KProcessClass_MSG_KP_SAVE_MIDI();
            strcpy(mockSelName, "KANAL.MID");
            KProcessClass_MSG_KP_OPEN_MIDI();
            CHECK(usedChannelMask == 0x0006 && channelProgram[1] == 32 && channelProgram[2] == 6,
                  "KANAL.MID: Kanaele und Programme (%04x %d %d)", usedChannelMask, channelProgram[1], channelProgram[2]);
            KContentClass_MSG_KL_SET_SHOW(SHOW_STAFF | SHOW_NAMES);
            KContentClass_MSG_KL_STOP();
            strcpy(mockSelName, "MIDO.MID");
            KProcessClass_MSG_KP_OPEN_MIDI();
            KContentClass_MSG_KL_STOP();
            o = fopen("out/mido_events.txt", "w");
            {
                SongEvent *e = (SongEvent *) MemLock(songHandle);
                for (i = 0; i < songEventCount; i++) fprintf(o, "%u 0x%02x %d\n", (unsigned) e[i].timeMs, e[i].eventType, e[i].dataByte1);
                MemUnlock(songHandle);
            }
            fclose(o);
            quiet();
        }
    }
    /* beliebige weitere Datei (out/EXTRA.MID, nicht im Repo) */
    {
        FILE *o = fopen("out/EXTRA.MID", "rb");
        if (o) {
            fclose(o);
            dlgCount = 0;
            strcpy(mockSelName, "EXTRA.MID");
            KProcessClass_MSG_KP_OPEN_MIDI();
            printf("EXTRA.MID: %d Ereignisse, %u s, Klang %d, Meldungen %d\n", songEventCount,
                   songEventCount ? (unsigned) (((SongEvent *) memTab[songHandle])[songEventCount - 1].timeMs / 1000) : 0, currentInstrument, dlgCount);
            CHECK(songEventCount > 0 && songMode == SONG_PLAYING, "EXTRA.MID spielt");
            run(600);
            snap("extra");
            KContentClass_MSG_KL_STOP();
            o = fopen("out/extra_events.txt", "w");
            {
                SongEvent *e = (SongEvent *) MemLock(songHandle);
                for (i = 0; i < songEventCount; i++) fprintf(o, "%u 0x%02x %d\n", (unsigned) e[i].timeMs, e[i].eventType, e[i].dataByte1);
                MemUnlock(songHandle);
            }
            fclose(o);
            quiet();
        }
    }
    /* kaputte Datei */
    dlgCount = 0;
    strcpy(mockSelName, "KAPUTT.MID");
    KProcessClass_MSG_KP_OPEN_MIDI();
    CHECK(dlgCount == 1 && songEventCount == 0 && songMode == SONG_IDLE, "kaputte Datei gemeldet");
    strcpy(mockSelName, "GIBTSNICHT.MID");
    KProcessClass_MSG_KP_OPEN_MIDI();
    CHECK(dlgCount == 2, "fehlende Datei gemeldet");
    KProcessClass_MSG_KP_SAVE_MIDI();
    CHECK(dlgCount == 3, "ohne Aufnahme: Hinweis");

    /* ---- Bilder ---- */
    chooseInstrument(0);
    resize(616, 300);
    memset(heldKeySources, 0, sizeof heldKeySources);
    heldKeySources[60] = heldKeySources[64] = heldKeySources[67] = SOURCE_MOUSE;
    heldKeySources[48] = SOURCE_KEYBOARD;
    snap("c-dur");
    trueColorActive = 0;
    snap("c-dur-16farben");
    trueColorActive = 1;
    memset(heldKeySources, 0, sizeof heldKeySources);
    heldKeySources[55] = heldKeySources[59] = heldKeySources[62] = heldKeySources[65] = SOURCE_SONG;
    heldKeySources[43] = SOURCE_SONG;
    snap("g7-wiedergabe");
    /* grosser Bildschirm, alle 88 Tasten, Regenbogen */
    KContentClass_MSG_KL_SET_RANGE(RANGE_88_KEYS);
    KContentClass_MSG_KL_SET_LIGHT(LIGHT_RAINBOW);
    resize(1272, 860);
    memset(heldKeySources, 0, sizeof heldKeySources);
    heldKeySources[21] = heldKeySources[36] = heldKeySources[61] = heldKeySources[63] = heldKeySources[66] = SOURCE_KEYBOARD;
    heldKeySources[70] = heldKeySources[97] = heldKeySources[108] = SOURCE_SONG;
    snap("88-tasten-vollbild");
    mouse(0, whiteMid(60), keyboardBottom - 20);
    CHECK(heldKeySources[60] & SOURCE_MOUSE, "88 Tasten: c'");
    mouse(2, 0, 0);
    KContentClass_MSG_KL_SET_LIGHT(LIGHT_BY_SOURCE);
    /* 2 Oktaven gross, ohne Notennamen */
    KContentClass_MSG_KL_SET_RANGE(RANGE_2_OCTAVES);
    resize(1000, 560);
    memset(heldKeySources, 0, sizeof heldKeySources);
    heldKeySources[57] = heldKeySources[60] = heldKeySources[64] = SOURCE_MOUSE;
    snap("2-oktaven");
    CHECK(lowestVisibleNote == 48 && highestVisibleNote == 72, "2 Oktaven: c..c'' (%d..%d)", lowestVisibleNote, highestVisibleNote);
    key(VC_RIGHT | (CS_CONTROL << 8), CF_FIRST_PRESS);
    CHECK(lowestVisibleNote == 60 && highestVisibleNote == 84, "2 Oktaven folgen der Spiellage (%d..%d)", lowestVisibleNote, highestVisibleNote);
    key(VC_LEFT | (CS_CONTROL << 8), CF_FIRST_PRESS);
    KContentClass_MSG_KL_SET_SHOW(SHOW_STAFF);
    snap("ohne-namen");
    KContentClass_MSG_KL_SET_SHOW(0);
    resize(500, 200);
    snap("nur-tastatur");
    KContentClass_MSG_KL_SET_SHOW(SHOW_STAFF | SHOW_NAMES);
    KContentClass_MSG_KL_SET_RANGE(RANGE_4_OCTAVES);
    /* kleinstes Fenster */
    resize(300, 140);
    snap("klein");
    resize(616, 300);
    memset(heldKeySources, 0, sizeof heldKeySources);
    heldKeySources[60] = heldKeySources[61] = heldKeySources[62] = heldKeySources[63] = SOURCE_KEYBOARD;
    snap("cluster");

    printf(fails ? "\n%d FEHLER\n" : "\nalles in Ordnung\n", fails);
    return fails != 0;
}
