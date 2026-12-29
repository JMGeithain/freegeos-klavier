##############################################################################
#
#  PROJEKT:   Klavier 1.0.3 fuer FreeGEOS
#  DATEI:     klavier.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     klavier.app
longname "Klavier"

# Kennung KLAV mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "KLAV"
tokenid    16506

type   appl, process, single
class  KProcessClass
appobj KApp

heapspace 4000
stack     6000

library geos
library ui
library ansic
library sound

resource AppResource  ui-object
resource Interface    ui-object
# Die Spielflaeche laeuft im UI-Thread; der Prozess-Thread mischt den Klang
# und kann beim Uebergeben an die Soundkarte kurz blockieren.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource StringsUI    lmem read-only shared
resource DrawCode     code read-only shared
resource StaffCode    code read-only shared
resource SynthCode    code read-only shared
resource MidiCode     code read-only shared

export KContentClass
export KPianoClass