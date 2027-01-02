# Klavier für FreeGEOS

**Hilfe neu gesetzt (2. Januar 2027):** Inhaltsverzeichnis mit eingerückten blauen Pfeilen, Schrift und Abstände wie in den Originalhilfen. Die Taste F1 und das Fragezeichen öffnen sie wie bisher. Am Programm ändert sich nichts, es genügt, `fertig/KLAVH.000` nach `USERDATA\HELP` zu kopieren. Der Text steht in `hilfe/klavier.txt`, gebaut wird mit
`python3 tools/hilfe.py hilfe/klavier.txt "Klavier Hilfe" fertig/KLAVH.000`.

**Version 1.0.6 (29. Dezember 2026):** Die Wiedergabe läuft wieder im richtigen Tempo: Der Vollbild-Bildpuffer aus 1.0.5 ist raus. Stattdessen werden geänderte weiße Tasten nur in ihren sichtbaren Teilen neu gefüllt, die schwarzen Nachbartasten werden gar nicht erst übermalt – so flackert die Tastatur nicht und nichts bremst das Abspielen.

**Version 1.0.5 (29. Dezember 2026):** Beim MIDI-Abspielen flackert auch die Tastatur nicht mehr: Geänderte Tasten (und Notenzeile/Stimmen-Lampen) werden erst in eine HugeBitmap gemalt und dann nur als Ausschnitt am Stück ausgegeben, statt jede Taste direkt auf dem Bildschirm zu füllen. Das Blau der Wiedergabe aus 1.0.4 bleibt.

**Version 1.0.4 (29. Dezember 2026):** Beim MIDI-Abspielen flackert die Stimmen-Übersicht nicht mehr (nur die geänderte Lampe wird neu gezeichnet statt der ganzen Leiste), und die Tasten leuchten bei der Wiedergabe echt blau statt in Stimmenfarben (Kanal 1 war grün). Die Stimmenfarben bleiben an den Lampen der Übersicht.

Mehrstimmiges Tasteninstrument für FreeGEOS (PC/GEOS 2.x und neuer):
zwölf Klänge von Flügel über Cembalo bis Kirchenorgel, eine große Tastatur,
die mit dem Fenster mitwächst – bis zum ganzen Bildschirm –, darüber eine
Notenzeile mit Violin- und Bassschlüssel, Akkord- und Notennamen.
Gedrückte Tasten leuchten farbig. Aufnahmen lassen sich als MIDI-Datei
speichern, MIDI-Dateien laden und abspielen.

![Tastatur](bilder/tastatur.png)

*(Bilder aus dem Prüfstand; in FreeGEOS mit URW Sans und URW Roman)*

[Alle 88 Tasten, Vollbild, Regenbogenfarben](bilder/88-tasten-vollbild.png) ·
[Wiedergabe einer MIDI-Datei](bilder/wiedergabe.png) ·
[16 Farben](bilder/16farben.png)

## Installation

`klavier.geo` (oder die Fehlerprüf-Version `klavierec.geo`) aus dem Ordner
`fertig` bzw. aus dem Download *klavier-geo* unter Actions → *Bauen* in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
**Klavier** öffnen. Nur **eine** der beiden Fassungen darf in `WORLD`
liegen (gleicher Token `KLAV`); die Hilfedatei `fertig/KLAVH.000`
(„Klavier Hilfe“) gehört nach `USERDATA\HELP`. Für den vollen Klang braucht FreeGEOS eine Soundkarte mit
Sample-Wiedergabe (DOSBox: Sound Blaster 16) und genug Rechenzeit (DOSBox
`cycles=max`). Ohne sie spielen FM-Synthesizer oder PC-Lautsprecher die
passenden General-MIDI-Klänge (Menü *Klang*).

## Klänge

Flügel, E-Piano, Cembalo, Kirchenorgel, Jazz-Orgel, Harmonium, Akkordeon,
Celesta, Vibraphon, Spieluhr, Streicher, Harfe – zum Anhören als WAV in
`tools/klaenge` (vom Prüfstand gerechnet, genau wie in FreeGEOS; dazu ein
Dreiklang und die Kirchenorgel mit Hall).

Jeder Ton blendet von einer hellen Anschlag-Wellenform in den eigentlichen
Klang (Hammer, Zupfen, Perkussion), mit eigener Hüllkurve: Flügel und Harfe
verklingen, hohe Töne schneller als tiefe; Orgeln halten; Streicher setzen
weich ein; Vibraphon und E-Piano mit Tremolo, Akkordeon und Streicher mit
Schwebung. Wie fest man anschlägt, macht Klavier und E-Piano lauter und
heller; Orgel und Cembalo kennen – wie die echten – keine Anschlagsdynamik.

## Bedienung

| | |
|---|---|
| **Maus** | Taste anklicken; weiter vorn angeschlagen = lauter. Mit gedrückter Maustaste über die Tasten gleiten. |
| **Computertastatur** | untere Reihe `Y S X D C V G B H N J M , L . Ö -` = c … e′, obere Reihe `Q 2 W 3 E R 5 T 6 Z 7 U I 9 O 0 P Ü` = c′ … f″. Der hellrote Streifen über den Tasten zeigt, wo sie gerade liegt. |
| **Leertaste** | Haltepedal (solange gedrückt) |
| **Pfeil ← / →** | Computertastatur eine Oktave tiefer/höher – die sichtbare Tastatur wandert mit |
| **Pfeil ↑ / ↓** | voriger/nächster Klang |
| **Esc** | alles aus (auch Aufnahme/Wiedergabe) |
| **F11** | Vollbild ein/aus · **F1** Hilfe |

**Bedienleiste:** *Klang*, *Pedal*, dann drei Bildknöpfe – Aufnahme
(roter Punkt), Abspielen/Pause (Dreieck; während der Wiedergabe zwei
Balken, ein Klick hält an, der nächste spielt an derselben Stelle weiter)
und Stopp (Quadrat, zurück zum Anfang) – und *Tempo %* (25–200 % für die
Wiedergabe, auch während sie läuft). Tasten: **F5** Abspielen/Pause,
**F6** Stopp, **F7** Aufnahme.

![Knöpfe](icon/knoepfe.png)

**Menü Datei:** *MIDI-Datei öffnen …* (startet gleich die Wiedergabe; ein
Programmwechsel in der Datei wählt den passenden Klang), *Aufnahme als
MIDI-Datei speichern …*, *Info über Klavier*.
**Klang:** Hall (ohne, Zimmer, Saal, Kirche), Lautstärke, Anschlag der
Computertastatur (weich, mittel, kräftig), Soundkarte oder FM-Synthesizer.
**Ansicht:** Vollbild, Tastatur (2, 3, 4, 5 Oktaven oder alle 88 Tasten),
Notenzeile, Akkord- und Notennamen, Stimmen-Übersicht, *Alle Stimmen
einschalten*, Leuchtfarbe (blau – oder Regenbogen: jeder Ton seine Farbe), 16 Farben oder Echtfarben.

## Notenzeile

Klaviersystem mit Violin- und Bassschlüssel; alle klingenden Töne stehen als
farbige Notenköpfe darin (Kreuze gestaffelt, Sekunden versetzt, Hilfslinien;
sehr hohe und tiefe Töne mit 8 bzw. 15 für die Oktavierung). Rechts daneben:
der Akkord (C-Dur, a-Moll, G7, Cmaj7, Am7, sus4, vermindert, übermäßig …,
mit Umkehrung wie *C-Dur/E*), bei zwei Tönen das Intervall, bei einem Ton
sein Name und die Frequenz – darunter alle Notennamen in deutscher
Schreibweise (c, cis, … h; C, c, c′, c″ …).

## Stimmen-Übersicht

*Ansicht → Stimmen-Übersicht (MIDI)* blendet unter dem Deckel je MIDI-Kanal
des Lieds eine Kachel ein: eine Lampe in der Farbe der Stimme (hell, solange
die Stimme gerade spielt), die Kanalnummer und der Name – der Spurname aus
der Datei, sonst das General-MIDI-Instrument (deutsch, z. B. „3 Cembalo“).
Ein **Klick auf die Kachel schaltet die Stimme stumm** (grau, durchgestrichen,
„aus“), ein zweiter wieder ein; *Alle Stimmen einschalten* hebt alle auf.
Bei der Wiedergabe leuchten Tasten und Notenköpfe blau; die Farbe ihrer
Stimme (Kanal 1 grün, dann orange, violett, türkis, rot, gelb,
blauviolett, braun) zeigt die Lampe der Kachel.
Gespielt werden alle Stimmen mit dem gewählten Klang; das Schlagzeug
(Kanal 10) bleibt weg.

![Stimmen-Übersicht](bilder/stimmen.png)

## MIDI

- **Aufnahme** nimmt Maus, Computertastatur und Pedal auf (Anschlag
  eingeschlossen); die Stille vor dem ersten Ton fällt weg.
- **Speichern** schreibt eine Standard-MIDI-Datei, Format 0, 480 Ticks je
  Viertel, 120 Schläge je Minute, mit den Kanälen und GM-Programmen – lesbar in
  jedem Notenprogramm und Sequencer. Dateiname 8.3, `.MID` wird angehängt.
- **Öffnen** liest Format 0 und 1 (alle Spuren zusammengeführt) mit
  Tempowechseln und SMPTE-Zeit; Schlagzeug (Kanal 10) wird ausgelassen,
  bis zu 7000 Ereignisse.

Einstellungen stehen beim nächsten Start wieder da (GEOS.INI, Abschnitt
`[Klavier]`).

## Technik

- **Klangerzeugung im Prozess-Thread:** bis zu 10 Stimmen; je Stimme zwei
  Wellentabellen (Anschlag/Klang, 256 Werte, zur Laufzeit aus Teiltönen
  gerechnet), je Tonlage nur so viele Teiltöne, wie unter die halbe
  Abtastrate passen (kein Klirren in der Höhe). Je 32 Abtastwerte werden
  Hüllkurve, Blende und Tremolo neu bestimmt; Mischung in 32 Bit, Hall aus
  zwei gedämpften Kammfiltern, weiche Begrenzung. Ausgabe 8 Bit, 11025 Hz
  über `SoundPlayToSampleStream`, ~70 ms Vorlauf wie bei GeoSynthy.
- **Spielfläche:** ein `VisContent`, der so groß ist wie die Ansicht
  (`VCNA_SAME_WIDTH/HEIGHT_AS_VIEW`); alles wird aus der aktuellen Größe
  berechnet. Beim Spielen werden nur die geänderten Tasten, die
  Notenzeile und die geänderte Stimmen-Lampe neu gezeichnet. Schlüssel als Umrisse (aus der Schrift
  FreeSerif), mit `GrFillPolygon` in jeder Größe scharf.
- **Wiedergabe** im UI-Thread mit 1/60-s-Takt; Lied und Aufnahme in einem
  verschiebbaren Speicherblock, Laden/Speichern im Prozess-Thread.
- Tabellen von `tools/gen_data.py` nach `Klavier/kdata.goh`, Symbol von
  `tools/make_icon.py` (großes Symbol als `icon/klavier-64x40.pcx` für den
  Icon-Editor), Knopfbilder von `tools/make_buttons.py` nach
  `Klavier/kbutton.goh`. Quelltext im GEOS-Zeichensatz in ASCII-Schreibweise; alle
  gezeichneten Texte und Meldungen liegen in `StringsUI` (ResEdit).
- „Info über Klavier“ im Menü Datei mit Möllerjaner-Logo. Hilfe als eigene
  FreeGEOS-Hilfe „Klavier Hilfe“, Quelle in `hilfe/klavier.txt`.
- Kennung `KLAV`, Hersteller-ID 16506.

## Bauen

GitHub baut bei jedem Hochladen automatisch (Actions → *Bauen*). Von Hand
mit dem FreeGEOS-SDK:

```
copy Klavier %LOCAL_ROOT%\Appl\Klavier
cd %LOCAL_ROOT%\Appl\Klavier
mkmf
pmake depend
pmake klavierec.geo
pmake klavier.geo
```

## Prüfstand

`test/` übersetzt den C-Teil mit gcc gegen nachgebildete GEOS-Funktionen:
Tonhöhe aller Klänge, Mehrstimmigkeit, Hüllkurven, Anschlag, Pedal,
Stimmenteilen, Übersteuerung, Hall, FM-Ersatz, Computertastatur, Maus,
Akkordnamen, Aufnahme → MIDI-Datei → Laden → Wiedergabe, Format 1 mit
Tempowechsel, halbes Tempo, kaputte Dateien – und malt die Ansichten als PNG.
`midi_check.py` macht die Gegenprobe mit der MIDI-Bibliothek *mido*.

```
cd test
mkdir -p out && python3 midi_check.py erzeuge
python3 mkharness.py && gcc -o harness main.c -lm && ./harness
python3 midi_check.py pruefe && python3 render.py
```

2026 © Johannes Möller, Syhra – Apache-Lizenz 2.0

## Echte GeoWrite-Hilfe (25. Dezember 2026)

Aus `hilfe/klavier.txt` wurde die compilierte Hilfedatei `fertig/KLAVH.000` („Klavier Hilfe“) erzeugt (mit `tools/hilfe.py`). Sie gehört nach `USERDATA\HELP`; F1 bzw. das Fragezeichen öffnet sie.  Nur eine Sprachfassung mit demselben Langnamen darf dort liegen.

## Version 1.0.1 (25. Dezember 2026)

F1 löst die Hilfe nicht mehr selbst aus (`HelpSendHelpNotification` aus dem beweglichen DrawCode-Segment konnte nach dem Verschieben von Ressourcen mit KR-09 abstürzen, wie bei GeoWeihnacht 1.3). F1 geht jetzt wie eine unbekannte Taste an die Oberfläche weiter, die sie über `ATTR_GEN_HELP_FILE` („Klavier Hilfe“) und `ATTR_GEN_HELP_CONTEXT "TOC"` am Hauptfenster öffnet – derselbe Weg wie der Fragezeichen-Knopf, kein Doppel-Öffnen. In Basebox geprüft (F1 und Fragezeichen öffnen das Inhaltsverzeichnis, Thema und Schließen gehen, Kernfunktion läuft; Screenshot `bilder/hilfe.png`, Rot/Blau der Aufnahme korrigiert).

## Version 1.0.2 (27. Dezember 2026)

Sprechende Variablennamen im ganzen Programm, Verhalten unverändert:
aus `sInstr`, `nEv`, `keyState`, `W`/`H`, `sp`, `VcStart`, `RdByte`,
`GArea`, `Pct`, `NoteClr` u. a. wurden `currentInstrument`,
`songEventCount`, `heldKeySources`, `surfaceWidth`/`surfaceHeight`,
`staffLineSpacing`, `StartSynthVoice`, `ReadMidiByte`, `SetAreaColor`,
`PercentOf`, `ReleaseNote`; Konstanten, Strukturfelder, erzeugte
Tabellen (`instrumentTable`, `sineTable256`, …) und die lokalen Namen
je Funktion sind ebenfalls ausgeschrieben, mehrdeutige Variablen
aufgeteilt. Ressourcen-, Objekt-, Nachrichten- und Token-Namen sowie
alle sichtbaren Texte bleiben gleich; die Hilfe-/F1-Fassung aus 1.0.1
ist unverändert enthalten. Regeln und Glossar stehen in
`ARCHITEKTUR.md`. Gebaut (NC und EC, 0 Warnungen), Prüfstand und
Basebox-Test bestanden.
