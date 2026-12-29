#!/usr/bin/env python3
"""Macht aus Klavier/klavier.goc reines C fuer den Pruefstand."""
import re, os
here = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(here, '..', 'Klavier', 'klavier.goc'), encoding='latin-1').read()

chunks = re.findall(r'@chunk char (\w+)\[\]\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', s)
s = re.sub(r'^@include <[^>]*>\n', '', s, flags=re.M)
s = re.sub(r'^#include <[^>]*>\n', '', s, flags=re.M)
s = s.replace('@include "kdata.goh"', '#include "../Klavier/kdata.goh"')
s = re.sub(r'^@class .*?^@endc;\n', '', s, flags=re.M | re.S)
s = re.sub(r'^@classdecl .*\n', '', s, flags=re.M)
s = re.sub(r'^@start (\w+).*?^@end \1;\n', '', s, flags=re.M | re.S)

MOUSE = 'void %s(sword xPosition, sword yPosition, word inputState, MouseReturnParams *retVal)'
KBD = 'void %s(word character, word flags, word state)'
sig = {
    'MSG_VIS_DRAW': 'void %s(GStateHandle gstate)',
    'MSG_VIS_RECALC_SIZE': 'dword %s(void)',
    'MSG_KP_NOTE': 'void %s(word note, word velocity)',
    'MSG_KP_PEDAL': 'void %s(word pedalIsDown)',
    'MSG_KP_SET_INSTR': 'void %s(word instrumentIndex)',
    'MSG_KP_OPEN_SELECTED': 'void %s(word entryNum, word entryFlags)',
    'MSG_KL_SET_SHOW': 'void %s(word selectedBooleans)',
    'MSG_KL_SET_PEDAL': 'void %s(word selectedBooleans)',
    'MSG_KL_SET_TEMPO': 'void %s(WWFixedAsDWord value)',
    'MSG_KL_SONG_LOADED': 'void %s(word instrumentIndex)',
    'MSG_KL_KEY': KBD, 'MSG_META_KBD_CHAR': KBD,
    'MSG_META_CONTENT_VIEW_WIN_OPENED': 'void %s(word viewWidth, word viewHeight, word viewWindow)',
    'MSG_META_CONTENT_VIEW_SIZE_CHANGED': 'void %s(word viewWidth, word viewHeight, word viewWindow)',
    'MSG_META_START_SELECT': MOUSE, 'MSG_META_END_SELECT': MOUSE, 'MSG_META_PTR': MOUSE,
    'MSG_GEN_PROCESS_CLOSE_APPLICATION': 'word %s(void)',
    'MSG_PROCESS_CREATE_UI_THREAD': 'int %s(word *newThread, void *cls, word stackSize)',
}
def meth(m):
    cls, msg = m.group(1), m.group(2)
    name = cls + '_' + msg
    if msg in sig:
        return sig[msg] % name
    if msg.startswith('MSG_KL_SET') or msg.startswith('MSG_KP_SET'):
        return 'void %s(word selection)' % name
    return 'void %s(void)' % name
s = re.sub(r'^@method (\w+), (\w+)', meth, s, flags=re.M)
rep = {
    '@call KContent::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
    '@call KContent::MSG_KL_STOP()': 'KContentClass_MSG_KL_STOP()',
    '@send KContent::MSG_KL_SONG_LOADED(': 'KContentClass_MSG_KL_SONG_LOADED(',
    '@call KOpenSel::MSG_GEN_FILE_SELECTOR_GET_SELECTION(dialogFileName)': 'mock_getsel(dialogFileName)',
    '@call KOpenSel::MSG_GEN_PATH_GET_DISK_HANDLE()': '0',
    '@call KSaveSel::MSG_GEN_PATH_GET_DISK_HANDLE()': '0',
    '@call KSaveName::MSG_VIS_TEXT_GET_ALL_PTR(dialogFileName)': 'mock_gettext(dialogFileName)',
    '@call KPrimary::MSG_GEN_DISPLAY_GET_MAXIMIZED()': 'mockMax',
    '@call KPrimary::MSG_GEN_DISPLAY_SET_MAXIMIZED()': 'mockMax = 1',
    '@call KPrimary::MSG_GEN_DISPLAY_SET_NOT_MAXIMIZED()': 'mockMax = 0',
    '@KContent, 1, MSG_KL_TICK': '0, 1, MSG_KL_TICK',
    '@call self::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
    '@call KPiano::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
}
for a, b in rep.items():
    s = s.replace(a, b)
s = re.sub(r'@send process::(MSG_KP_\w+)\(', r'KProcessClass_\1(', s)
s = re.sub(r'@(?:call|send)\s+\w+::MSG_\w+\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)', 'mock_noop()', s)
s = re.sub(r'@(?:call|send)\s+self::MSG_\w+\(\)', 'mock_noop()', s)
s = s.replace('return @callsuper();', 'return 0;').replace('@callsuper();', '')
s = re.sub(r'@(Str\w+)', r'S_\1', s)
left = [l for l in re.sub(r'/\*.*?\*/', '', s, flags=re.S).split('\n') if '@' in l]
assert not left, left[:5]

head = ['#include "mock.h"',
        'static struct { struct { sword R_left, R_top, R_right, R_bottom; } VI_bounds; } mockSelf, *pself = &mockSelf;']
for n, v in chunks:
    head.append('static const char S_%s[] = %s;' % (n, v))
head.append('void KContentClass_MSG_KL_STOP(void);')
head.append('void KContentClass_MSG_KL_SONG_LOADED(word instrumentIndex);')
head.append('void KProcessClass_MSG_KP_NOTE(word note, word velocity);')
head.append('void KProcessClass_MSG_KP_PEDAL(word on);')
head.append('void KProcessClass_MSG_KP_SET_INSTR(word instrumentIndex);')
head.append('void KProcessClass_MSG_KP_ALL_OFF(void);')
open(os.path.join(here, 'harness_gen.c'), 'w', encoding='latin-1').write('\n'.join(head) + '\n' + s)
print('harness_gen.c geschrieben')
