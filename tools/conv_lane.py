"""VC7.1 compile, disassembly, and strict COFF-to-PE comparison tool for CoD4 converter.exe.

Never executes target or output binaries. All child processes run windowless (CREATE_NO_WINDOW).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
from pathlib import Path

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths

ROOT = paths.ROOT
SRC = ROOT / 'src'
BUILD = ROOT / 'build'
TARGET = paths.REFERENCE_EXE
TARGET_SHA256 = '95e5c09c6f85018dfbed415995d4203f6684d9d5fa8c85a6bd8becdd5b4521e3'

VC71_ROOT = paths.VC71_ROOT
SDK_ROOT = paths.SDK_ROOT
CL_EXE = VC71_ROOT / 'bin/cl.exe'
LINK_EXE = VC71_ROOT / 'bin/link.exe'
LIB_EXE = VC71_ROOT / 'bin/lib.exe'

CREATE_NO_WINDOW = 0x08000000

FLAG_SETS = {
    # VC7.1 Release candidates for converter.exe (/MT /GS /EHsc /GR- /O2 ...)
    'o2_ob1_gs_ehsc': ['/nologo', '/c', '/O2', '/Ob1', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob2_gs_ehsc': ['/nologo', '/c', '/O2', '/Ob2', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob1_gs_ehsc_nogy': ['/nologo', '/c', '/O2', '/Ob1', '/GF', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob2_gs_ehsc_nogy': ['/nologo', '/c', '/O2', '/Ob2', '/GF', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob1_gs_ehsc_oyoff': ['/nologo', '/c', '/O2', '/Ob1', '/Oy-', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob2_gs_ehsc_oyoff': ['/nologo', '/c', '/O2', '/Ob2', '/Oy-', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob1_gs_ehsc_op': ['/nologo', '/c', '/O2', '/Ob1', '/Op', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o2_ob1_gs_ehsc_gd': ['/nologo', '/c', '/O2', '/Ob1', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/Gd', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'ox_ob2_gs_ehsc': ['/nologo', '/c', '/Ox', '/Ob2', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'o1_ob1_gs_ehsc': ['/nologo', '/c', '/O1', '/Ob1', '/GF', '/Gy', '/MT', '/GS', '/EHsc', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'c_o2_ob1_gs': ['/nologo', '/c', '/O2', '/Ob1', '/GF', '/Gy', '/MT', '/GS', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'c_o2_ob2_gs': ['/nologo', '/c', '/O2', '/Ob2', '/GF', '/Gy', '/MT', '/GS', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'c_o2_ob1_gs_nogy': ['/nologo', '/c', '/O2', '/Ob1', '/GF', '/MT', '/GS', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
    'c_o2_ob2_gs_nogy': ['/nologo', '/c', '/O2', '/Ob2', '/GF', '/MT', '/GS', '/DWIN32', '/DNDEBUG', '/D_CONSOLE'],
}


def vc71_env():
    env = os.environ.copy()
    for k in ('CL', '_CL_', 'LINK', '_LINK_', 'INCLUDE', 'LIB', 'LIBPATH'):
        env.pop(k, None)
    extra = [VC71_ROOT / 'bin', VC71_ROOT.parent / 'Common7/IDE', VC71_ROOT.parent / 'Common7/Tools']
    env['PATH'] = os.pathsep.join(str(p) for p in extra if p.is_dir()) + os.pathsep + env.get('PATH', '')
    return env


class TargetImage:
    def __init__(self, path: Path = TARGET):
        self.path = path
        self.pe = pefile.PE(str(path))
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.sections = {}
        for s in self.pe.sections:
            name = s.Name.decode('ascii', errors='replace').rstrip('\x00')
            va = self.base + s.VirtualAddress
            vsize = s.Misc_VirtualSize
            raw = s.get_data()[:vsize]
            self.sections[name] = (va, va + vsize, raw)
        self.iat = {}
        if hasattr(self.pe, 'DIRECTORY_ENTRY_IMPORT'):
            for entry in self.pe.DIRECTORY_ENTRY_IMPORT:
                dll = entry.dll.decode()
                for imp in entry.imports:
                    nm = imp.name.decode() if imp.name else f'ord_{imp.ordinal}'
                    self.iat[imp.address] = f'{dll}!{nm}'
        self.inv = None
        inv_path = ROOT / 'tools/data/function_inventory.json'
        if inv_path.exists():
            data = json.loads(inv_path.read_text(encoding='utf-8'))
            self.inv = {int(f['va'], 16): f for f in data['app_functions']}

    def read_text(self, va: int, size: int) -> bytes:
        tva, tend, raw = self.sections['.text']
        assert tva <= va and va + size <= tend, f'Out of .text: {va:#x}+{size}'
        return raw[va - tva : va - tva + size]

    def get_func_span(self, va: int) -> tuple[int, int]:
        if self.inv and va in self.inv:
            f = self.inv[va]
            return int(f['va'], 16), f['size']
        # fallback: scan until next 0xCC-padded 16-byte boundary or ret
        raise ValueError(f'Function {va:#x} not in inventory; specify size explicitly')

    def get_string(self, va: int) -> str | None:
        rva, rend, raw = self.sections['.rdata']
        if rva <= va < rend:
            o = va - rva
            e = raw.find(b'\x00', o, min(len(raw), o + 160))
            if e > o:
                chunk = raw[o:e]
                if all(32 <= b < 127 or b in (9, 10, 13) for b in chunk):
                    return chunk.decode('ascii').replace('\r', '\\r').replace('\n', '\\n')
        return None


def parse_coff(obj_path: Path) -> dict[str, dict]:
    """Parse a VC7.1 COFF .obj and return {symbol_name: {bytes, relocs, section, offset}}."""
    body = obj_path.read_bytes()
    mach, nsec, ts, sym_off, nsym, opt_sz, chars = struct.unpack_from('<HHIIIHH', body, 0)
    assert mach == 0x014c
    strtab_off = sym_off + nsym * 18

    def read_name(off):
        raw = body[off:off+8]
        z, so = struct.unpack('<II', raw)
        if z == 0:
            end = body.find(b'\x00', strtab_off + so)
            return body[strtab_off+so:end].decode('ascii', errors='replace')
        return raw.rstrip(b'\x00').decode('ascii', errors='replace')

    secs = []
    sec_off = 20 + opt_sz
    for i in range(nsec):
        sh = body[sec_off + i*40 : sec_off + (i+1)*40]
        sname = sh[:8].rstrip(b'\x00').decode('ascii', errors='replace')
        vsize, vaddr, rsz, roff, rel_off, lno_off, nrel, nlno, sflags = struct.unpack_from('<IIIIIIHHI', sh, 8)
        secs.append({
            'idx': i + 1, 'name': sname, 'rsz': rsz, 'roff': roff,
            'rel_off': rel_off, 'nrel': nrel, 'flags': sflags,
            'data': body[roff:roff+rsz] if roff and rsz else b'',
        })

    symbols = {}
    sec_funcs = {}
    i = 0
    while i < nsym:
        o = sym_off + i*18
        nm = read_name(o)
        val, sc, stype, sclass, naux = struct.unpack_from('<IhHBB', body, o+8)
        symbols[i] = (nm, val, sc, stype, sclass)
        if sc > 0 and sclass in (2, 3) and (secs[sc-1]['flags'] & 0x20):
            if stype == 0x20 or (not nm.startswith('.') and not nm.startswith('$')):
                sec_funcs.setdefault(sc, []).append((val, nm))
        i += 1 + naux

    out = {}
    for sc, flist in sec_funcs.items():
        sec = secs[sc - 1]
        data = sec['data']
        relocs = []
        for r in range(sec['nrel']):
            r_off, r_sym, r_type = struct.unpack_from('<IIH', body, sec['rel_off'] + r*10)
            snm, sval, ssc, _, _ = symbols[r_sym]
            relocs.append((r_off, snm, r_type, ssc))
        flist.sort()
        uniq = []
        for v, nm in flist:
            if not uniq or uniq[-1][0] != v:
                uniq.append((v, nm))
        for k, (v, nm) in enumerate(uniq):
            end = uniq[k+1][0] if k + 1 < len(uniq) else len(data)
            # trim trailing 0xCC padding not covered by relocations
            rel_offsets = {r[0] for r in relocs}
            while end > v and data[end - 1] == 0xCC and not any(end - 4 <= ro < end for ro in rel_offsets):
                end -= 1
            f_relocs = [(ro - v, snm, rtype) for (ro, snm, rtype, _) in relocs if v <= ro < end]
            out[nm] = {
                'name': nm,
                'bytes': data[v:end],
                'relocs': f_relocs,
                'section': sc,
                'offset': v,
                'sec_name': sec['name'],
            }
    return out


def compile_tu(source: Path, flag_set: str, out_obj: Path | None = None, extra_includes: list[Path] | None = None, source_arg: str | None = None) -> Path:
    source = source.resolve()
    if out_obj is None:
        rel = source.relative_to(SRC) if source.is_relative_to(SRC) else Path(source.name)
        out_obj = BUILD / 'obj' / flag_set / rel.with_suffix('.obj')
    out_obj.parent.mkdir(parents=True, exist_ok=True)
    work = BUILD / 'work' / out_obj.stem
    work.mkdir(parents=True, exist_ok=True)
    flags = list(FLAG_SETS[flag_set])
    includes = [SRC, source.parent]
    if extra_includes:
        includes.extend(extra_includes)
    includes.extend([VC71_ROOT / 'include', SDK_ROOT / 'include'])
    arg = source_arg or ('.\\' + source.name)
    cmd = [str(CL_EXE), *flags, *('/I' + str(p) for p in includes), f'/Fo{out_obj}', f'/Fd{work / "vc70.pdb"}', arg]
    env = vc71_env()
    env['TMP'] = str(work)
    env['TEMP'] = str(work)
    res = subprocess.run(cmd, cwd=str(source.parent), env=env, capture_output=True, creationflags=CREATE_NO_WINDOW)
    text = (res.stdout + res.stderr).decode('mbcs', errors='replace')
    if res.returncode != 0:
        raise RuntimeError(f'Compile failed ({res.returncode}):\n{text}')
    return out_obj


def compare_func(img: TargetImage, coff_func: dict, target_va: int, target_size: int | None = None, verbose: bool = True) -> dict:
    if target_size is None:
        _, target_size = img.get_func_span(target_va)
    t_bytes = img.read_text(target_va, target_size)
    c_bytes = coff_func['bytes']
    mask = bytearray(len(c_bytes))
    for ro, snm, rtype in coff_func['relocs']:
        if 0 <= ro <= len(c_bytes) - 4:
            mask[ro:ro+4] = b'\x01\x01\x01\x01'

    min_len = min(len(t_bytes), len(c_bytes))
    diffs = []
    for i in range(min_len):
        if mask[i] == 0 and t_bytes[i] != c_bytes[i]:
            diffs.append(i)
    exact = (len(t_bytes) == len(c_bytes)) and len(diffs) == 0

    reloc_report = []
    for ro, snm, rtype in coff_func['relocs']:
        if ro + 4 <= len(t_bytes):
            t_val = struct.unpack_from('<I', t_bytes, ro)[0]
            if rtype == 0x14:  # REL32
                resolved = target_va + ro + 4 + struct.unpack_from('<i', t_bytes, ro)[0]
                reloc_report.append((ro, 'REL32', snm, f'{resolved:#010x}'))
            else:
                s = img.get_string(t_val)
                iat = img.iat.get(t_val)
                note = f'str={s!r}' if s else (f'iat={iat}' if iat else '')
                reloc_report.append((ro, 'DIR32', snm, f'{t_val:#010x} {note}'.strip()))

    if verbose:
        status = 'EXACT' if exact else 'DIFF'
        print(f'[{status}] {coff_func["name"]} vs {target_va:#010x}: target={len(t_bytes)}B cand={len(c_bytes)}B fixed_diffs={len(diffs)}')
        if not exact:
            md = Cs(CS_ARCH_X86, CS_MODE_32)
            t_ins = list(md.disasm(t_bytes, target_va))
            c_ins = list(md.disasm(c_bytes, target_va))
            shown = 0
            for k in range(max(len(t_ins), len(c_ins))):
                ti = t_ins[k] if k < len(t_ins) else None
                ci = c_ins[k] if k < len(c_ins) else None
                ts = f'{ti.address:#010x} {ti.bytes.hex():16s} {ti.mnemonic:7s} {ti.op_str}' if ti else '<end>'
                cs = f'{ci.address:#010x} {ci.bytes.hex():16s} {ci.mnemonic:7s} {ci.op_str}' if ci else '<end>'
                same = False
                if ti and ci and ti.address == ci.address and len(ti.bytes) == len(ci.bytes):
                    off = ti.address - target_va
                    same = all(mask[off+j] != 0 or ti.bytes[j] == ci.bytes[j] for j in range(len(ti.bytes)))
                if not same:
                    print(f'  T: {ts}')
                    print(f'  C: {cs}')
                    shown += 1
                    if shown >= 25:
                        print('  ... (truncated)')
                        break
        else:
            for ro, rt, snm, info in reloc_report:
                print(f'    reloc +{ro:#x} {rt} {snm} -> {info}')

    return {'exact': exact, 'target_size': len(t_bytes), 'cand_size': len(c_bytes), 'fixed_diffs': len(diffs), 'relocs': reloc_report}


def disasm_va(img: TargetImage, va: int, size: int | None = None):
    if size is None:
        _, size = img.get_func_span(va)
    data = img.read_text(va, size)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    print(f'=== {va:#010x} ({size} B) ===')
    for ins in md.disasm(data, va):
        notes = []
        # Check immediates and mem disp
        for tok in ins.op_str.replace('[', ' ').replace(']', ' ').replace(',', ' ').replace('+', ' ').split():
            if tok.startswith('0x'):
                try:
                    v = int(tok, 16)
                    if v in img.iat:
                        notes.append(img.iat[v])
                    else:
                        s = img.get_string(v)
                        if s:
                            notes.append(repr(s[:60]))
                except ValueError:
                    pass
        note_str = ('  ; ' + ', '.join(notes)) if notes else ''
        print(f'  {ins.address:#010x}: {ins.bytes.hex():16s} {ins.mnemonic:7s} {ins.op_str}{note_str}')


def main():
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest='cmd', required=True)

    pc = sub.add_parser('compile')
    pc.add_argument('source', type=Path)
    pc.add_argument('--flags', default='o2_ob1_gs_ehsc')
    pc.add_argument('--list-syms', action='store_true')

    pd = sub.add_parser('disasm')
    pd.add_argument('va')
    pd.add_argument('--size', type=int)

    pm = sub.add_parser('compare')
    pm.add_argument('source', type=Path)
    pm.add_argument('symbol')
    pm.add_argument('va')
    pm.add_argument('--flags', default='o2_ob1_gs_ehsc')
    pm.add_argument('--size', type=int)

    ps = sub.add_parser('sweep')
    ps.add_argument('source', type=Path)
    ps.add_argument('symbol')
    ps.add_argument('va')
    ps.add_argument('--size', type=int)

    pl = sub.add_parser('list')
    pl.add_argument('start_va')
    pl.add_argument('end_va')

    args = p.parse_args()
    if args.cmd == 'list':
        img = TargetImage()
        s_va = int(args.start_va, 0)
        e_va = int(args.end_va, 0)
        tot = 0
        cnt = 0
        for va, f in sorted(img.inv.items()):
            if s_va <= va < e_va:
                cnt += 1
                tot += f['size']
                print(f"{f['va']}  {f['size']:4d}B  {f['strings'][:4]}")
        print(f'Total: {cnt} functions, {tot} bytes')
    elif args.cmd == 'compile':
        obj = compile_tu(args.source, args.flags)
        print('Compiled:', obj)
        if args.list_syms:
            for nm, f in sorted(parse_coff(obj).items()):
                print(f'  {nm:50s} {len(f["bytes"]):5d} B  ({len(f["relocs"])} relocs)')
    elif args.cmd == 'disasm':
        img = TargetImage()
        disasm_va(img, int(args.va, 0), args.size)
    elif args.cmd == 'compare':
        img = TargetImage()
        obj = compile_tu(args.source, args.flags)
        syms = parse_coff(obj)
        if args.symbol not in syms:
            matches = [k for k in syms if args.symbol in k]
            raise SystemExit(f'Symbol {args.symbol!r} not found. Similar: {matches[:10]}')
        compare_func(img, syms[args.symbol], int(args.va, 0), args.size, verbose=True)
    elif args.cmd == 'sweep':
        img = TargetImage()
        for fset in FLAG_SETS:
            try:
                obj = compile_tu(args.source, fset)
                syms = parse_coff(obj)
                if args.symbol in syms:
                    r = compare_func(img, syms[args.symbol], int(args.va, 0), args.size, verbose=False)
                    print(f'{fset:25s}: exact={r["exact"]} target={r["target_size"]} cand={r["cand_size"]} diffs={r["fixed_diffs"]}')
            except Exception as e:
                print(f'{fset:25s}: ERR {str(e).splitlines()[0]}')


if __name__ == '__main__':
    main()
