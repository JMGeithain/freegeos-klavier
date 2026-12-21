/* Pruefstand: GEOS-Typen und -Funktionen fuer gcc nachgebildet.
 * Zeichenbefehle werden als Text protokolliert (render.py malt sie),
 * Dateien landen wirklich auf der Platte (Ordner out/). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint8_t byte; typedef int8_t sbyte;
typedef uint16_t word; typedef int16_t sword;
typedef uint32_t dword; typedef int32_t sdword;
typedef int Boolean;
#define TRUE 1
#define FALSE 0
typedef const char *optr;
typedef word MemHandle; typedef word GStateHandle; typedef word TimerHandle;
typedef word FileHandle; typedef word DiskHandle;
typedef dword WWFixedAsDWord;
#define NullHandle 0
#define MakeWWFixed(x) ((WWFixedAsDWord) ((x) * 65536L))
typedef struct { sword P_x, P_y; } Point;
typedef struct { word flags; } MouseReturnParams;
#define MRF_PROCESSED 0x8000
#define MAKE_SIZE_DWORD(w, h) (((dword) (h) << 16) | (word) (w))
#define VOF_GEOMETRY_INVALID 0x80
#define VOF_IMAGE_INVALID 0x20
#define VUM_DELAYED_VIA_UI_QUEUE 3
#define INTERFACE_THREAD_DEF_STACK_SIZE 2000
#define CF_INDEX 0
#define CF_RGB 2
#define ODD_EVEN 0
#define TS_BOLD 0x20
#define TS_ITALIC 0x10
#define FID_DTC_URW_SANS 0x1200
#define FID_DTC_URW_ROMAN 0x1000
#define CS_CONTROL 0xff
#define CS_BSW 0
#define C_SPACE ' '
#define VC_RIGHT 0x92
#define VC_LEFT 0x93
#define VC_UP 0x90
#define VC_DOWN 0x91
#define VC_F1 0x80
#define VC_F11 0x8a
#define VC_F5 0x84
#define VC_F6 0x85
#define VC_F7 0x86
#define VC_ESCAPE 0x9b
#define HT_NORMAL_HELP 0
#define TIMER_EVENT_ONE_SHOT 4
#define TIMER_EVENT_CONTINUAL 6
#define MSG_KP_PUMP 1
#define MSG_KL_TICK 2
#define C_BLACK 0
#define ConstructOptr(h, c) 0
#define GeodeGetProcessHandle() 0
#define VUM_DELAYED_VIA_UI_QUEUE 3

/* Klang */
typedef word SoundDriverCapability;
typedef word SupportedEnvelopeFormat;
typedef struct { word SFD_manufact; word SFD_format; word SFD_rate; byte SFD_playFlags; } SampleFormatDescription;
#define DACPF_CATENATE 0x80
#define MANUFACTURER_ID_GEOWORKS 0
#define SOUND_ERROR_NO_ERRORS 0
#define SP_STANDARD 30
#define SSDTT_MSEC 8
#define IT_STANDARD_TABLE 0
typedef enum { IP_ACOUSTIC_GRAND_PIANO = 0, IP_ELECTRIC_PIANO_1 = 4, IP_HARPSICHORD = 6,
    IP_CELESTA = 8, IP_MUSIC_BOX = 10, IP_VIBRAPHONE = 11, IP_DRAWBAR_ORGAN = 16,
    IP_CHURCH_ORGAN = 19, IP_REED_ORGAN = 20, IP_ACCORDION = 21, IP_ORCHESTRAL_HARP = 46,
    IP_STRING_ENSEMBLE_1 = 48 } InstrumentPatch;
#define DYNAMIC_FF 0xd000

extern FILE *LOG;
extern dword mockTime;
extern int mockMax, fmNotes, dlgCount;
extern char mockSelName[64], mockSaveName[64];

static inline void GrSetAreaColor(GStateHandle g, int f, word r, word gg, word b) { fprintf(LOG, "AREA %d %d %d %d\n", f, r, gg, b); }
static inline void GrSetTextColor(GStateHandle g, int f, word r, word gg, word b) { fprintf(LOG, "TCOL %d %d %d %d\n", f, r, gg, b); }
static inline void GrSetLineColor(GStateHandle g, int f, word r, word gg, word b) { fprintf(LOG, "LCOL %d %d %d %d\n", f, r, gg, b); }
static word curFont = 12, curFontId;
static inline void GrSetFont(GStateHandle g, word id, WWFixedAsDWord sz) { curFont = sz >> 16; curFontId = id; fprintf(LOG, "FONT %d %d\n", curFont, id); }
static inline void GrSetTextStyle(GStateHandle g, word set, word reset) { fprintf(LOG, "STYLE %d %d\n", set, reset); }
static inline void GrFillRect(GStateHandle g, sword l, sword t, sword r, sword b) { fprintf(LOG, "FRECT %d %d %d %d\n", l, t, r, b); }
static inline void GrFillEllipse(GStateHandle g, sword l, sword t, sword r, sword b) { fprintf(LOG, "FELL %d %d %d %d\n", l, t, r, b); }
static inline void GrDrawEllipse(GStateHandle g, sword l, sword t, sword r, sword b) { fprintf(LOG, "DELL %d %d %d %d\n", l, t, r, b); }
static inline void GrDrawLine(GStateHandle g, sword a, sword b, sword c, sword d) { fprintf(LOG, "LINE %d %d %d %d\n", a, b, c, d); }
static inline void GrSetLineWidth(GStateHandle g, WWFixedAsDWord w) { fprintf(LOG, "LW %d\n", (int) (w >> 16)); }
static inline void GrFillPolygon(GStateHandle g, int rule, const Point *p, word n) { word i; fprintf(LOG, "FPOLY %d", n); for (i = 0; i < n; i++) fprintf(LOG, " %d %d", p[i].P_x, p[i].P_y); fprintf(LOG, "\n"); }
static inline void GrDrawText(GStateHandle g, sword x, sword y, const char *s, word n) { if (!n) n = strlen(s); fprintf(LOG, "TEXT %d %d %.*s\n", x, y, n, s); }
static inline word GrTextWidth(GStateHandle g, const char *s, word n) { return (word) (n * curFont * 0.55 + 0.5); }
static inline void GrSaveState(GStateHandle g) {}
static inline void GrRestoreState(GStateHandle g) {}
static inline void GrDestroyState(GStateHandle g) {}
static inline void GrApplyTranslation(GStateHandle g, WWFixedAsDWord x, WWFixedAsDWord y) {}
static inline GStateHandle mock_create_gstate(void) { return 1; }
typedef struct { sword R_left, R_top, R_right, R_bottom; } Rectangle;
extern int mockWinW, mockWinH;
static inline void GrGetWinBounds(GStateHandle g, Rectangle *r) { r->R_left = 0; r->R_top = 0; r->R_right = mockWinW - 1; r->R_bottom = mockWinH - 1; }
static inline void GrInvalRect(GStateHandle g, sword l, sword t, sword r, sword b) {}
static inline void mock_noop(void) {}
static inline dword TimerGetCount(void) { return mockTime; }
static inline TimerHandle TimerStart(int t, int o, word ticks, int m, word iv, word *id) { return 1; }
static inline Boolean TimerStop(TimerHandle h, word id) { return TRUE; }
static inline void *LMemDeref(optr o) { return (void *) o; }
static inline MemHandle OptrToHandle(optr o) { return 1; }
static inline void HelpSendHelpNotification(word t, const char *c, const char *f) {}
static inline Boolean InitFileReadInteger(const char *c, const char *k, word *w) { return TRUE; }
static inline void InitFileWriteInteger(const char *c, const char *k, word v) {}
static inline void InitFileCommit(void) {}

/* Speicherbloecke */
static void *memTab[64]; static int memLocks[64];
#define HF_SWAPABLE 0
#define HAF_ZERO_INIT 1
static inline MemHandle MemAlloc(word size, int hf, int haf) { int i; for (i = 1; i < 64; i++) if (!memTab[i]) { memTab[i] = calloc(1, size ? size : 1); return i; } return 0; }
static inline void *MemLock(MemHandle h) { if (!h) return 0; memLocks[h]++; return memTab[h]; }
static inline void MemUnlock(MemHandle h) { if (h) memLocks[h]--; }
static inline MemHandle MemReAlloc(MemHandle h, word size, int haf) { if (memLocks[h]) { fprintf(stderr, "ReAlloc gesperrt!\n"); exit(2); } memTab[h] = realloc(memTab[h], size); return h; }
static inline void MemFree(MemHandle h) { if (memLocks[h]) { fprintf(stderr, "Free gesperrt!\n"); exit(2); } free(memTab[h]); memTab[h] = 0; }

/* Dateien */
#define FILE_ACCESS_R 0
#define FILE_ACCESS_W 1
#define FILE_DENY_W 0x20
#define FILE_DENY_RW 0x10
#define FILE_CREATE_TRUNCATE 0
#define FCF_NATIVE 0x8000
#define FILE_POS_START 0
#define ERROR_FILE_NOT_FOUND 2
#define PATH_BUFFER_SIZE 256
#define FILE_LONGNAME_BUFFER_SIZE 36
static FILE *fileTab[8]; static int lastErr;
static inline FileHandle FileOpen(const char *n, int f) { char p[128]; int i; sprintf(p, "out/%s", n); for (i = 1; i < 8; i++) if (!fileTab[i]) { fileTab[i] = fopen(p, "rb"); return fileTab[i] ? i : 0; } return 0; }
static inline FileHandle FileCreate(const char *n, int f, int a) { char p[128]; int i; sprintf(p, "out/%s", n); for (i = 1; i < 8; i++) if (!fileTab[i]) { fileTab[i] = fopen(p, "wb+"); return fileTab[i] ? i : 0; } return 0; }
static inline word FileRead(FileHandle h, void *b, word n, Boolean f) { return (word) fread(b, 1, n, fileTab[h]); }
static inline word FileWrite(FileHandle h, const void *b, word n, Boolean f) { return (word) fwrite(b, 1, n, fileTab[h]); }
static inline word FileClose(FileHandle h, Boolean f) { fclose(fileTab[h]); fileTab[h] = 0; return 0; }
static inline dword FilePos(FileHandle h, dword p, int m) { fseek(fileTab[h], p, SEEK_SET); return p; }
static inline word FileGetAttributes(const char *n) { char p[128]; FILE *f; sprintf(p, "out/%s", n); f = fopen(p, "rb"); lastErr = f ? 0 : ERROR_FILE_NOT_FOUND; if (f) fclose(f); return 0; }
static inline word ThreadGetError(void) { return lastErr; }
static inline void FilePushDir(void) {}
static inline void FilePopDir(void) {}
static inline DiskHandle FileSetCurrentPath(DiskHandle d, const char *p) { return 0; }
static inline dword mock_getsel(char *buf) { strcpy(buf, mockSelName); return 0; }
static inline word mock_gettext(char *buf) { strcpy(buf, mockSaveName); return strlen(buf); }

/* Meldungen */
#define CDT_QUESTION 0
#define CDT_WARNING 1
#define CDT_NOTIFICATION 2
#define CDT_ERROR 3
#define CDBF_DIALOG_TYPE_OFFSET 13
#define CDBF_INTERACTION_TYPE_OFFSET 9
#define GIT_NOTIFICATION 0
#define GIT_AFFIRMATION 5
#define IC_YES 8
static inline word UserStandardDialog(char *h, char *c, char *a2, char *a1, char *s, word f) { dlgCount++; printf("  [Meldung] %s %s\n", s, a1 ? a1 : ""); return IC_YES; }

/* Dateiauswahl */
#define GFSET_FILE 0
#define GFSEF_OPEN 0x2000
#define GFSEF_NO_ENTRIES 0x1000
#define GFSEF_ERROR 0x0800
#define GFS_GET_ENTRY_TYPE(A) (((A) & 0xc000) >> 14)

static inline word SoundAllocMusicNote(InstrumentPatch ip, word t, word f, word v, int dt, word d, MemHandle *mh) { *mh = 1; return 0; }
static inline word SoundReallocMusicNote(MemHandle mh, word f, word v, int dt, word d, InstrumentPatch ip, word t) { return 0; }
static inline word SoundPlayMusicNote(MemHandle mh, int p, word tempo, int fl) { fmNotes++; return 0; }
static inline word SoundStopMusicNote(MemHandle mh) { return 0; }
static inline void SoundFreeMusicNote(MemHandle mh) {}
static inline void SoundSampleDriverInfo(word *v, SoundDriverCapability *c) { *v = 1; }
static inline void SoundSynthDriverInfo(word *v, SupportedEnvelopeFormat *f, SoundDriverCapability *c) { *v = 6; }
static inline word SoundAllocSampleStream(MemHandle *mh) { *mh = 2; return 0; }
static inline word SoundEnableSampleStream(MemHandle mh, int p, word r, word m, word f) { return 0; }
static inline void SoundDisableSampleStream(MemHandle mh) {}
extern unsigned char capBuf[]; extern long capN, capMax;
static inline word SoundPlayToSampleStream(MemHandle mh, const word *s, word n, const SampleFormatDescription *f) { if (capN + n <= capMax) memcpy(capBuf + capN, s, n); capN += n; return 0; }
static inline void SoundFreeSampleStream(MemHandle mh) {}

typedef struct { byte DS_displayType; } DisplayScheme;
#define DT_DISP_CLASS 0x0f
#define DT_DISP_CLASS_OFFSET 0
#define DC_COLOR_8 3
#define DC_GRAY_8 4
#define DC_CF_RGB 5
#define CF_RELEASE 0x01
#define CF_REPEAT_PRESS 0x02
#define CF_FIRST_PRESS 0x04
#define CF_STATE_KEY 0x10
#define SS_LALT 0x80
#define SS_RALT 0x40
#define SS_LCTRL 0x20
#define SS_RCTRL 0x10
