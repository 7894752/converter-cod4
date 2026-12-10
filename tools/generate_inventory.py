"""Generate complete function inventory and TU/library breakdown for CoD4 converter.exe."""
from __future__ import annotations

import json
import re
import struct
import sys
from pathlib import Path
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths

TARGET = paths.REFERENCE_EXE
OUT_DIR = paths.ROOT / 'tools' / 'data'
OUT_DIR.mkdir(parents=True, exist_ok=True)

pe = pefile.PE(str(TARGET))
base = pe.OPTIONAL_HEADER.ImageBase

text_sec = next(s for s in pe.sections if s.Name.startswith(b'.text'))
rdata_sec = next(s for s in pe.sections if s.Name.startswith(b'.rdata'))
data_sec = next(s for s in pe.sections if s.Name.startswith(b'.data'))

t_va = base + text_sec.VirtualAddress
t_size = text_sec.Misc_VirtualSize
t_end = t_va + t_size
t_data = text_sec.get_data()[:t_size]

r_va = base + rdata_sec.VirtualAddress
r_size = rdata_sec.Misc_VirtualSize
r_end = r_va + r_size
r_data = rdata_sec.get_data()[:r_size]

d_va = base + data_sec.VirtualAddress
d_raw_size = data_sec.SizeOfRawData
d_end = d_va + data_sec.Misc_VirtualSize
d_data = data_sec.get_data()[:d_raw_size]

# 1. Load VC7.1 CRT functions from libcmt.lib, libcpmt.lib, oldnames.lib
def parse_ar(lib_path):
    data = Path(lib_path).read_bytes()
    assert data[:8] == b'!<arch>\n'
    pos = 8
    longnames = b''
    members = []
    while pos < len(data):
        if pos & 1:
            pos += 1
        if pos + 60 > len(data):
            break
        hdr = data[pos:pos+60]
        name = hdr[:16].decode('ascii', errors='replace').strip()
        size = int(hdr[48:58].decode('ascii', errors='replace').strip())
        body = data[pos+60:pos+60+size]
        pos += 60 + size
        if name == '/':
            continue
        elif name == '//':
            longnames = body
            continue
        elif name.startswith('/'):
            off = int(name[1:])
            end = longnames.find(b'\x00', off)
            if end == -1:
                end = longnames.find(b'/', off)
            name = longnames[off:end].decode('ascii', errors='replace')
        else:
            name = name.rstrip('/')
        if len(body) >= 20 and struct.unpack_from('<H', body, 0)[0] == 0x014c:
            members.append((name, body))
    return members

def extract_coff_funcs(obj_name, body):
    mach, nsec, ts, sym_off, nsym, opt_sz, chars = struct.unpack_from('<HHIIIHH', body, 0)
    strtab_off = sym_off + nsym * 18
    def sym_name(off):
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
        secs.append((sname, rsz, roff, rel_off, nrel, sflags))

    sec_syms = {}
    i = 0
    while i < nsym:
        o = sym_off + i*18
        val, sc, stype, sclass, naux = struct.unpack_from('<IhHBB', body, o+8)
        if sc > 0 and sclass in (2, 3) and (stype == 0x20 or (secs[sc-1][5] & 0x20)):
            nm = sym_name(o)
            if not nm.startswith('.') and not nm.startswith('$'):
                sec_syms.setdefault(sc, []).append((val, nm))
        i += 1 + naux

    funcs = []
    for sc, syms in sec_syms.items():
        sname, rsz, roff, rel_off, nrel, sflags = secs[sc-1]
        if not (sflags & 0x20) or rsz == 0:
            continue
        code = body[roff:roff+rsz]
        rel_mask = bytearray(rsz)
        for r in range(nrel):
            r_va_off, r_sym, r_type = struct.unpack_from('<IIH', body, rel_off + r*10)
            if 0 <= r_va_off <= rsz - 4:
                rel_mask[r_va_off:r_va_off+4] = b'\x01\x01\x01\x01'
        syms.sort()
        uniq = []
        for v, nm in syms:
            if not uniq or uniq[-1][0] != v:
                uniq.append((v, nm))
        for k, (v, nm) in enumerate(uniq):
            end = uniq[k+1][0] if k+1 < len(uniq) else rsz
            while end > v and code[end-1] in (0xCC, 0x90) and rel_mask[end-1] == 0:
                end -= 1
            if end - v >= 4:
                funcs.append((obj_name, nm, code[v:end], bytes(rel_mask[v:end])))
    return funcs

vc71_lib = paths.VC71_ROOT / 'lib'
crt_funcs = []
for libname in ['libcmt.lib', 'libcpmt.lib', 'oldnames.lib']:
    lp = vc71_lib / libname
    if lp.exists():
        for mname, mbody in parse_ar(lp):
            crt_funcs.extend(extract_coff_funcs(f'{libname}:{mname}', mbody))

idx4 = {}
for f in crt_funcs:
    obj, nm, code, mask = f
    if len(code) >= 8 and mask[:4] == b'\x00\x00\x00\x00':
        idx4.setdefault(code[:4], []).append(f)

crt_hits = {}
for off in range(0, t_size - 8):
    cands = idx4.get(t_data[off:off+4])
    if not cands:
        continue
    for obj, nm, code, mask in cands:
        clen = len(code)
        if off + clen > t_size:
            continue
        if all(mask[j] != 0 or t_data[off+j] == code[j] for j in range(clen)):
            va = t_va + off
            if va not in crt_hits or clen > crt_hits[va][2]:
                crt_hits[va] = (obj, nm, clen)

# 2. Discover function starts in app region (0x401000..0x43a3c0) and dynamic init region (0x4745a0..0x474b40)
# Notice app code is 16-byte aligned with 0xCC padding (or exact 16-byte multiple ending in ret/jmp/ud2/call exit)
# Let's collect all direct CALL targets (E8), vtable entries, SEH unwind thunks, and 16-byte 0xCC-preceded starts!
e8_targets = set()
for off in range(0, t_size - 5):
    if t_data[off] == 0xE8:
        rel = struct.unpack_from('<i', t_data, off+1)[0]
        tgt = t_va + off + 5 + rel
        if t_va <= tgt < t_end:
            e8_targets.add(tgt)

rdata_ptrs = set()
for off in range(0, r_size - 4, 4):
    val = struct.unpack_from('<I', r_data, off)[0]
    if t_va <= val < t_end:
        rdata_ptrs.add(val)

data_ptrs = set()
for off in range(0, d_raw_size - 4, 4):
    val = struct.unpack_from('<I', d_data, off)[0]
    if t_va <= val < t_end:
        data_ptrs.add(val)

# Also scan for push imm32 / mov reg, imm32 pointing to .text (e.g. atexit, function pointers, EH handlers)
text_imm_ptrs = set()
for off in range(0, t_size - 5):
    if t_data[off] in (0x68, 0xB8, 0xB9, 0xBA, 0xBB, 0xBE, 0xBF) or (off > 0 and t_data[off-1] == 0xC7):
        val = struct.unpack_from('<I', t_data, off+1)[0]
        if t_va <= val < t_end and (val & 0xF) == 0:
            text_imm_ptrs.add(val)

# Check where EH thunks live! Notice earlier 0x472e31, 0x473071 etc. — VC7.1 places EH unwind handlers in .text$x at the end of .text!
# Let's inspect 0x471600..0x474b40 carefully!
print('=== TAIL OF .text (0x471500..0x474b40) ===')
# Find all 0xCC-delimited blocks or E8/push targets in 0x471500..0x474b40
eh_handlers = set()
for off in range(0, t_size - 7):
    # push imm32; mov eax, fs:[0] => 68 xx xx xx xx 64 a1 00 00 00 00
    if t_data[off] == 0x68 and t_data[off+5:off+7] == b'\x64\xa1':
        val = struct.unpack_from('<I', t_data, off+1)[0]
        if t_va <= val < t_end:
            eh_handlers.add(val)
print(f'Found {len(eh_handlers)} EH handlers pushed before fs:[0]:')
if eh_handlers:
    s_eh = sorted(eh_handlers)
    print(f'  range: {s_eh[0]:#010x} .. {s_eh[-1]:#010x}')

# Inspect IAT thunks (FF 25 [iat_va])
iat_thunks = []
for off in range(0, t_size - 6):
    if t_data[off] == 0xFF and t_data[off+1] == 0x25:
        ptr = struct.unpack_from('<I', t_data, off+2)[0]
        if r_va <= ptr < r_va + 0x310:
            iat_thunks.append(t_va + off)
if iat_thunks:
    print(f'IAT thunks ({len(iat_thunks)}): {iat_thunks[0]:#010x} .. {iat_thunks[-1]:#010x}')

# Build function starts for App region (0x401000..0x43a3c0)
app_starts = {0x401000}
for off in range(16, 0x43a3c0 - t_va, 16):
    va = t_va + off
    prev = t_data[off - 1]
    # 0xCC padding before 16-byte boundary is ALWAYS a new function in VC7.1
    if prev == 0xCC:
        if t_data[off] != 0xCC:
            app_starts.add(va)
    elif va in e8_targets or va in rdata_ptrs or va in data_ptrs or va in text_imm_ptrs:
        # Check previous instruction ended a function (ret/jmp/int3)
        if prev in (0xC3, 0xCB, 0xCC) or (off >= 3 and t_data[off-3] == 0xC2) or (off >= 5 and t_data[off-5] == 0xE9):
            app_starts.add(va)

# Also check if any E8 target in app code wasn't 16-byte aligned (just in case!)
non16_e8 = sorted(a for a in e8_targets if 0x401000 <= a < 0x43a3c0 and (a & 0xF) != 0)
print(f'App E8 targets not 16-byte aligned: {len(non16_e8)} {[hex(x) for x in non16_e8[:10]]}')

app_list = sorted(app_starts)
print(f'App region (0x401000..0x43a3c0): {len(app_list)} functions, {0x43a3c0 - 0x401000} bytes')

# Check each function's referenced strings to map exact TU boundaries
def get_str(va):
    if r_va <= va < r_end:
        off = va - r_va
        end = r_data.find(b'\x00', off, min(len(r_data), off + 160))
        if end > off:
            chunk = r_data[off:end]
            if all(32 <= b < 127 or b in (9, 10, 13) for b in chunk):
                return chunk.decode('ascii').replace('\r', '\\r').replace('\n', '\\n')
    return None

funcs_out = []
for idx, va in enumerate(app_list):
    next_va = app_list[idx+1] if idx + 1 < len(app_list) else 0x43a3c0
    raw_end = next_va
    while raw_end > va and t_data[raw_end - 1 - t_va] == 0xCC:
        raw_end -= 1
    size = raw_end - va
    # Collect string refs inside function
    chunk = t_data[va-t_va:raw_end-t_va]
    srefs = []
    vrefs = []
    for o in range(0, len(chunk) - 4):
        v = struct.unpack_from('<I', chunk, o)[0]
        if r_va <= v < r_end:
            st = get_str(v)
            if st and len(st) >= 3:
                if st not in srefs:
                    srefs.append(st)
    funcs_out.append({
        'va': f'0x{va:08X}',
        'end': f'0x{raw_end:08X}',
        'span': next_va - va,
        'size': size,
        'region': 'app',
        'strings': srefs[:8],
    })

# Print summary of largest functions and TU anchors
print('\n=== TOP 25 LARGEST APP FUNCTIONS ===')
for f in sorted(funcs_out, key=lambda x: -x['size'])[:25]:
    s = ' | '.join(repr(x[:40]) for x in f['strings'][:2])
    print(f"  {f['va']}  size={f['size']:5d}  {s}")

# Save full app function inventory
inv = {
    'target': TARGET.name,
    'text_start': f'0x{t_va:08X}',
    'text_end': f'0x{t_end:08X}',
    'text_size': t_size,
    'regions': {
        'app_code': {'start': '0x00401000', 'end': '0x0043A3C0', 'bytes': 0x43a3c0 - 0x401000, 'func_count': len(funcs_out)},
        'p4api_vc70': {'start': '0x0043A3C0', 'end': '0x0045D2E8', 'bytes': 0x45d2e8 - 0x43a3c0},
        'crt_and_eh': {'start': '0x0045D2E8', 'end': f'0x{t_end:08X}', 'bytes': t_end - 0x45d2e8},
    },
    'app_functions': funcs_out,
}
(OUT_DIR / 'function_inventory.json').write_text(json.dumps(inv, indent=2), encoding='utf-8')
print(f'\nWrote {OUT_DIR / "function_inventory.json"}')
