"""Helpers for verify_converter.py: the list of functions in the three /GL (LTCG) C translation units
(q_import.c, parser/yacc_source.txt.tab.c, parser/lex.yy.c) and a reader for linker map files."""
from __future__ import annotations

import re
from pathlib import Path

import pefile

# Functions of the three /GL C units (0x41C610 .. 0x41FD36)
LTCG_FUNCS = [
    # q_import.c (26 functions)
    ('q_import', '_COM_RestoreParseSession', 0x0041C610, 23),
    ('q_import', '_SkipWhitespace', 0x0041C630, 60),
    ('q_import', '_COM_ParseExt', 0x0041C670, 559),
    ('q_import', '_COM_Parse', 0x0041C8A0, 16),
    ('q_import', '_Q_strncpyz', 0x0041C8B0, 152),
    ('q_import', '_Q_islower', 0x0041C950, 19),
    ('q_import', '_Q_stricmpn', 0x0041C970, 83),
    ('q_import', '_Q_stricmp', 0x0041C9D0, 22),
    ('q_import', '_va', 0x0041C9F0, 171),
    ('q_import', '_Com_sprintf', 0x0041CAA0, 222),
    ('q_import', '_CopyString', 0x0041CB80, 44),
    ('q_import', '_Com_StringContains', 0x0041CBB0, 191),
    ('q_import', '_Com_Filter', 0x0041CC70, 574),
    ('q_import', '_Com_FilterPath', 0x0041CEB0, 163),
    ('q_import', '_Sys_ListFilteredFiles', 0x0041CF60, 483),
    ('q_import', '_Sys_ListFiles', 0x0041D150, 435),
    ('q_import', '_Sys_FreeFileList', 0x0041D310, 44),
    ('q_import', '_ProfInit', 0x0041D340, 75),
    ('q_import', '_ProfShutdown', 0x0041D390, 96),
    ('q_import', '_prof_compare', 0x0041D3F0, 36),
    ('q_import', '_ProfPrint', 0x0041D420, 192),
    ('q_import', '_RDTSC64', 0x0041D4E0, 49),
    ('q_import', '_ProfBegin', 0x0041D520, 146),
    ('q_import', '_ProfEnd', 0x0041D5C0, 226),
    ('q_import', '_ProfPause', 0x0041D6B0, 198),
    ('q_import', '_ProfResume', 0x0041D780, 101),

    # parser/y.tab.c (2 functions)
    ('y.tab', '___yy_memcpy', 0x0041D7F0, 27),
    ('y.tab', '_yyparse', 0x0041D810, 2644),

    # parser/lex.yy.c (27 functions)
    ('lex.yy', '_PrintToken', 0x0041E270, 30),
    ('lex.yy', '_SetStringValue', 0x0041E290, 40),
    ('lex.yy', '_SetEscapedStringValue', 0x0041E2C0, 100),
    ('lex.yy', '_SetIntValue', 0x0041E330, 20),
    ('lex.yy', '_SetFloatValue', 0x0041E350, 20),
    ('lex.yy', '_yylex', 0x0041E370, 0x0041F538 - 0x0041E370),
    ('lex.yy', '_yy_get_next_buffer', 0x0041F540, 411),
    ('lex.yy', '_yy_get_previous_state', 0x0041F6E0, 195),
    ('lex.yy', '_yy_try_NUL_trans', 0x0041F7B0, 152),
    ('lex.yy', '_yyrestart', 0x0041F850, 136),
    ('lex.yy', '_yy_switch_to_buffer', 0x0041F8E0, 97),
    ('lex.yy', '_yy_load_buffer_state', 0x0041F950, 45),
    ('lex.yy', '_yy_create_buffer', 0x0041F980, 128),
    ('lex.yy', '_yy_delete_buffer', 0x0041FA00, 49),
    ('lex.yy', '_yy_init_buffer', 0x0041FA40, 54),
    ('lex.yy', '_yy_flush_buffer', 0x0041FA80, 84),
    ('lex.yy', '_yy_scan_buffer', 0x0041FAE0, 108),
    ('lex.yy', '_yy_scan_string', 0x0041FB50, 36),
    ('lex.yy', '_yy_scan_bytes', 0x0041FB80, 102),
    ('lex.yy', '_yy_fatal_error', 0x0041FBF0, 26),
    ('lex.yy', '_yy_flex_alloc', 0x0041FC10, 10),
    ('lex.yy', '_yy_flex_realloc', 0x0041FC20, 11),
    ('lex.yy', '_yy_flex_free', 0x0041FC30, 8),
    ('lex.yy', '_yyerror', 0x0041FC40, 113),
    ('lex.yy', '_Parse', 0x0041FCC0, 111),
    ('lex.yy', '_yywrap', 0x0041FD30, 6),
]


def parse_map(map_path: Path):
    """Parse VC7.1 link /MAP output. Returns list of (va, sym, obj) sorted by va, plus dict sym->(va, size, obj)."""
    entries = []
    in_pub = False
    in_static = False
    for line in map_path.read_text(encoding='mbcs', errors='replace').splitlines():
        if 'Publics by Value' in line:
            in_pub = True
            in_static = False
            continue
        if 'Static symbols' in line:
            in_pub = False
            in_static = True
            continue
        if 'entry point at' in line:
            in_pub = False
            continue
        if in_pub or in_static:
            m = re.match(r'\s*([0-9a-fA-F]{4}):([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{8})\s+(.*)', line)
            if m:
                sec = int(m.group(1), 16)
                va = int(m.group(4), 16)
                sym = m.group(3)
                rest = m.group(5).strip()
                if sec == 1:
                    entries.append((va, sym, rest))
    entries.sort(key=lambda x: x[0])
    # Deduplicate same VA
    uniq = []
    for e in entries:
        if not uniq or uniq[-1][0] != e[0]:
            uniq.append(e)
    return uniq


def get_pe_reloc_offsets(pe: pefile.PE) -> set[int]:
    """Return set of VAs that have a 32-bit base relocation."""
    base = pe.OPTIONAL_HEADER.ImageBase
    relocs = set()
    if hasattr(pe, 'DIRECTORY_ENTRY_BASERELOC'):
        for block in pe.DIRECTORY_ENTRY_BASERELOC:
            for entry in block.entries:
                if entry.type == 3:  # IMAGE_REL_BASED_HIGHLOW
                    relocs.add(base + entry.rva)
    return relocs
