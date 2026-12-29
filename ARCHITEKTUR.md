# Klavier – Architektur und Namensgebung

Stand: Version 1.0.6 (29. Dezember 2026). Diese Datei erklärt, wie
`Klavier/klavier.goc` aufgebaut ist und nach welchen Regeln die Namen
seit 1.0.2 gewählt sind, damit spätere Runden dasselbe Schema benutzen.

## Aufbau

Alles steht in einer Datei, in dieser Reihenfolge:

1. **Konstanten und Datenstrukturen** – Menü-Auswahlwerte,
   Klangerzeugungs-Maße, `InstrumentDefinition` (Klangbeschreibung),
   `SongEvent` (ein Ereignis des Lieds) und die erzeugten Tabellen aus
   `Klavier/kdata.goh` (von `tools/gen_data.py` erzeugt, nicht von Hand
   ändern).
2. **Klassen** – `KProcessClass` (Prozess-Thread: Klang und Dateien),
   `KContentClass` und `KPianoClass` (Oberfläche, UI-Thread) mit ihren
   `MSG_...`-Nachrichten.
3. **Ressourcen** – Programmsymbol, Texte (`StringsUI`), die komplette
   Oberfläche als `@object`-Beschreibungen. Ressourcen-, Objekt-,
   Klassen- und Nachrichtennamen werden **nicht** umbenannt; sie sind
   die Schnittstelle zu GEOS (Token `KLAV`, Hersteller-ID 16506).
4. **Gemeinsamer Zustand** – Einstellungen (`currentInstrument`,
   `volumePercent`, …), das Lied in einem verschiebbaren Speicherblock
   (`songHandle`, `songEventCount`) und die MIDI-Kanäle
   (`usedChannelMask`, `channelProgram`, `channelName`).
5. **Klangerzeugung** (Prozess-Thread, Segment `SynthCode`) – bis zu
   `MAX_SYNTH_VOICES` Stimmen (`synthVoices`), Wellentabellen je
   Tonlage, Hall, Sample-Stream (`PumpSampleStream`) und FM-Ersatz
   (`StartFmNote` u. a.).
6. **MIDI-Dateien** (Prozess-Thread, Segment `MidiCode`) –
   `ParseMidiFile` und `WriteMidiFile` mit gepuffertem Lesen/Schreiben
   (`ReadMidiByte`, `WriteMidiByte`, …).
7. **Prozess-Start/-Ende und Einstellungen** (GEOS.INI, Abschnitt
   `[Klavier]`).
8. **Zeichnen** (UI-Thread, Segmente `DrawCode`/`StaffCode`) – Deckel,
   Stimmen-Übersicht, Notenzeile, Filzstreifen, Tastatur. Alle Maße
   rechnet `ComputeLayout` aus `surfaceWidth`/`surfaceHeight`; beim
   Spielen malt `FlushDirtyDrawing` nur die geänderten Tasten, weiße
   seit 1.0.6 nur in ihren sichtbaren Teilen (`PaintWhite` mit
   `avoidBlackKeys`), damit die Nachbar-Schwarzen nicht übermalt
   werden und nichts flackert – ohne Bild-Puffer, der in 1.0.5 als
   24-Bit-HugeBitmap der ganzen Fläche die Wiedergabe ausbremste.
9. **Spiellogik** (UI-Thread) – Töne (`PressNote`/`ReleaseNote`),
   Pedal, Aufnahme/Wiedergabe (`SequenceTick`), Maus und
   Computertastatur (`HandleKeyboardKey`, `KeyAtPoint`).

Der Ablauf beginnt bei `MSG_GEN_PROCESS_OPEN_APPLICATION` (Start),
`MSG_VIS_DRAW` (Zeichnen) und `MSG_KP_NOTE` (Ton an/aus). Noten sind
überall MIDI-Nummern (60 = c′, 69 = a′), Anschlagstärke 0..127,
0 = aus. Die Hilfe löst allein die Oberfläche aus
(`ATTR_GEN_HELP_FILE` „Klavier Hilfe“, `ATTR_GEN_HELP_CONTEXT "TOC"`);
F1 wird nur weitergereicht, nie selbst ausgelöst.

## Namensregeln (seit 1.0.2)

- **Sprechende Namen statt Kürzel**, auf Englisch wie der übrige Code:
  `currentInstrument` statt `sInstr`, `heldKeySources` statt
  `keyState`, `songEventCount` statt `nEv`, `surfaceWidth`/
  `surfaceHeight` statt `W`/`H`, `staffLineSpacing` statt `sp`.
- **Konstanten** sagen ihre Bedeutung: `MAX_SYNTH_VOICES`,
  `SAMPLES_PER_CONTROL_STEP`, `RANGE_88_KEYS`, `EVENT_NOTE_ON`,
  `SOURCE_KEYBOARD`, `COLOR_WHITE_KEY` statt `NVOICE`, `BLOCK`,
  `RG_88`, `EV_ON`, `SRC_KBD`, `CL_WKEY`.
- **Felder** der Strukturen sind ausgeschrieben:
  `InstrumentDefinition.attackStep/decayStep/sustainLevelPercent/…`,
  `SongEvent.timeMs/eventType/dataByte1..3`,
  `SynthVoice.active/keyDown/envelopeStage/phase/phaseStep/…`.
  Die drei `dataByte`-Felder behalten bewusst neutrale Namen, weil ihre
  Bedeutung vom Ereignistyp abhängt (Note, Pedal oder Tempo-Byte); die
  Erklärung steht an der Struktur.
- **Funktionen** sagen, was sie tun: `StartSynthVoice` statt
  `VcStart`, `ReadMidiByte`/`WriteMidiByte` statt `RdByte`/`WrByte`,
  `SetAreaColor` statt `GArea`, `PercentOf` statt `Pct`,
  `ReleaseNote` statt `NoteClr`, `KeyboardCharToNote` statt
  `CharToNote`.
- **Lokale Variablen** heißen nach ihrer Rolle in dieser Funktion:
  `note`, `velocity`, `channel`, `writePosition`, `fontSize`,
  `left`/`right`, `nameLength`/`writeIndex`. Wo eine alte Variable
  mehrere Bedeutungen hatte (`k` in `ParseMidiFile`, `BuildChordName`,
  `PaintStaff`; `n` in der Maus-Methode), ist sie in getrennte
  Variablen mit je einer Bedeutung aufgeteilt.
- **Kurze Schleifen- und Koordinatennamen bleiben**: `i`, `j` in engen
  Schleifen und `x`, `y` für Punkte.
- **Erzeugte Tabellen** heißen wie ihre Bedeutung:
  `phaseStepTable`, `frequencyTenthsTable`, `sineTable256`,
  `softClipTable`, `attackHarmonics`/`sustainHarmonics`,
  `instrumentTable`, `trebleClefPoints`/`bassClefPoints`,
  `generalMidiMap`. `tools/gen_data.py` erzeugt sie unter denselben
  Namen; die Werte sind unverändert.
- **Nicht umbenannt**: Ressourcen-, Objekt-, Klassen-, Nachrichten- und
  Token-Namen, sichtbare Texte, GEOS.INI-Schlüssel und das
  Dateiformat. Die Umbenennung ändert kein Verhalten.

## Glossar der wichtigsten Namen

| Name | Bedeutung |
|---|---|
| `currentInstrument` | gewählter Klang 0..11 |
| `keyboardBaseNote` | MIDI-Note der Taste Y (immer ein c) |
| `heldKeySources[note]` | wer eine Taste hält (Maus/Tastatur/Wiedergabe) |
| `songHandle` / `songEventCount` | Lied-Block und Zahl seiner Ereignisse |
| `usedChannelMask` / `mutedChannelMask` | benutzte / stumme MIDI-Kanäle |
| `synthVoices` | die klingenden Stimmen der Klangerzeugung |
| `attackWaveTable` / `sustainWaveTable` | helle Anschlag- und Klang-Wellentabelle |
| `reverbLevel`, `reverbCombBuffer1/2` | Hallstufe und Hall-Verzögerungen |
| `sampleStreamHandle`, `samplesSent` | Soundkarten-Stream und sein Zähler |
| `fmVoiceCount`, `fmVoiceNote` | FM-Ersatzstimmen ohne Soundkarte |
| `surfaceWidth/Height`, `keyboardTop/Bottom` | Maße der Spielfläche und Tastatur |
| `staffLineSpacing`, `trebleBottomLineY`, `bassTopLineY` | Notenzeilen-Geometrie |
| `dirtyKeyBits`, `staffNeedsRedraw` | was `FlushDirtyDrawing` neu malen muss |
| `playbackEventIndex`, `playbackBaseTimeMs` | Wiedergabe-Position und Zeitbasis |
