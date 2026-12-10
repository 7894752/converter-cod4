#!/usr/bin/env python3
"""
VC7.0 (13.00.9466) build & verification lane for CoD4 converter.exe third-party
static libraries (Perforce P4API r05.1 + bundled zlib 1.1.4 + cvtutf.c).
All subprocesses run windowless (CREATE_NO_WINDOW = 0x08000000).
"""
import argparse
import difflib
import json
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paths

ROOT = str(paths.ROOT)
EXE_PATH = str(paths.REFERENCE_EXE)
P4_SRC = os.path.join(ROOT, "src", "thirdparty", "p4api")
OBJ_DIR = os.path.join(ROOT, "build", "libs", "obj")
LIB_DIR = os.path.join(ROOT, "build", "libs")

VC70_ROOT = str(paths.VC70_ROOT.parent)
VC70_VC7 = str(paths.VC70_ROOT)
VC70_BIN = os.path.join(VC70_VC7, "bin")
CL_EXE = os.path.join(VC70_BIN, "cl.exe")
LIB_EXE = os.path.join(VC70_BIN, "lib.exe")

CREATE_NO_WINDOW = 0x08000000

P4_START = 0x0043A3B0
P4_END   = 0x0045D0F0

INC_SUBDIRS = ["client", "diff", "i18n", "msgs", "net", "rpc", "support", "sys", "zlib"]
BASE_FLAGS = ["/MT", "/O2", "/Gy", "/GF"]
BASE_DEFINES = ["/DOS_NT", "/DOS_NTX86", "/DCASE_INSENSITIVE", "/DUSE_CRLF", "/DNDEBUG", "/DWIN32_LEAN_AND_MEAN"]


def make_env():
    env = os.environ.copy()
    env["PATH"] = VC70_BIN + ";" + os.path.join(VC70_ROOT, "Common7", "IDE") + ";" + env.get("PATH", "")
    env["INCLUDE"] = ";".join([
        os.path.join(VC70_VC7, "include"),
        os.path.join(VC70_VC7, "PlatformSDK", "Include"),
    ])
    env["LIB"] = ";".join([
        os.path.join(VC70_VC7, "lib"),
        os.path.join(VC70_VC7, "PlatformSDK", "Lib"),
    ])
    return env


def parse_coff_obj(data):
    machine, nsec, ts, sym_off, nsym, opt_sz, chars = struct.unpack_from("<HHIIIHH", data, 0)
    str_off = sym_off + nsym * 18

    def get_str(off):
        end = data.find(b"\x00", str_off + off)
        return data[str_off + off : end].decode("latin1")

    secs = []
    sec_pos = 20 + opt_sz
    for i in range(nsec):
        s = data[sec_pos + i * 40 : sec_pos + (i + 1) * 40]
        sname_raw = s[:8]
        if sname_raw[0:1] == b"/":
            sname = get_str(int(sname_raw[1:].rstrip(b"\x00").decode("latin1")))
        else:
            sname = sname_raw.rstrip(b"\x00").decode("latin1")
        vsize, vaddr, rsz, rptr, relptr, lnptr, nrel, nln, schars = struct.unpack_from("<IIIIIIHHI", s, 8)
        raw = data[rptr : rptr + rsz] if rptr and rsz else b""
        rels = []
        for r in range(nrel):
            rv, rsym, rtype = struct.unpack_from("<IIH", data, relptr + r * 10)
            rels.append((rv, rsym, rtype))
        secs.append({"idx": i + 1, "name": sname, "raw": raw, "rels": rels, "chars": schars})

    syms = []
    i = 0
    while i < nsym:
        off = sym_off + i * 18
        nraw = data[off : off + 8]
        val, secnum, stype, sclass, naux = struct.unpack_from("<IhHBB", data, off + 8)
        if nraw[:4] == b"\x00\x00\x00\x00":
            name = get_str(struct.unpack_from("<I", nraw, 4)[0])
        else:
            name = nraw.rstrip(b"\x00").decode("latin1")
        syms.append((i, name, val, secnum, stype, sclass))
        i += 1 + naux

    sym_map = {s[0]: s for s in syms}
    sec_syms = {}
    comp_id = None
    for s in syms:
        if s[1] == "@comp.id":
            comp_id = s[2]
        if s[3] > 0:
            sec_syms.setdefault(s[3], []).append(s)

    funcs = []
    for sec in secs:
        if not (sec["chars"] & 0x20):
            continue
        ss = [x for x in sec_syms.get(sec["idx"], []) if x[5] in (2, 3) and x[4] == 0x20]
        ss.sort(key=lambda x: x[2])
        raw = sec["raw"]
        if not ss:
            ss = [x for x in sec_syms.get(sec["idx"], []) if x[5] in (2, 3) and x[1] != sec["name"] and not x[1].startswith("$")]
            ss.sort(key=lambda x: x[2])
        for k, s in enumerate(ss):
            start = s[2]
            end = ss[k + 1][2] if k + 1 < len(ss) else len(raw)
            fbytes = raw[start:end]
            while fbytes and fbytes[-1] == 0x90:
                last_off = start + len(fbytes) - 1
                if any(rv <= last_off < rv + 4 for rv, _, _ in sec["rels"]):
                    break
                fbytes = fbytes[:-1]
            frels = [
                (rv - start, sym_map[rsym][1] if rsym in sym_map else "?", rtype)
                for rv, rsym, rtype in sec["rels"]
                if start <= rv < start + len(fbytes)
            ]
            funcs.append({
                "name": s[1],
                "sclass": s[5],
                "size": len(fbytes),
                "bytes": fbytes,
                "rels": frels,
                "sec": sec["name"],
            })
    return funcs, secs, comp_id


def mask_bytes(b, rels):
    arr = bytearray(b)
    mask = bytearray([1] * len(b))
    for rv, _, rtype in rels:
        if rtype in (6, 7, 20):
            for j in range(4):
                if 0 <= rv + j < len(b):
                    arr[rv + j] = 0
                    mask[rv + j] = 0
    return bytes(arr), bytes(mask)


def load_p4_band():
    pe = pefile.PE(EXE_PATH)
    ib = pe.OPTIONAL_HEADER.ImageBase
    ts = [s for s in pe.sections if s.Name.startswith(b".text")][0]
    td = ts.get_data()
    tva = ib + ts.VirtualAddress
    return td[P4_START - tva : P4_END - tva]


def find_exact_in_band(fb, rels, p4_bytes):
    if len(fb) == 0:
        return []
    mb, mask = mask_bytes(fb, rels)
    # longest unmasked run
    br = (0, 0)
    cs = cl = 0
    for i, mk in enumerate(mask):
        if mk:
            if cl == 0:
                cs = i
            cl += 1
            if cl > br[1]:
                br = (cs, cl)
        else:
            cl = 0
    hits = []
    p4_len = len(p4_bytes)
    if br[1] >= 4:
        anc = mb[br[0] : br[0] + min(br[1], 12)]
        p = 0
        while True:
            h = p4_bytes.find(anc, p)
            if h < 0:
                break
            fs = h - br[0]
            if 0 <= fs and fs + len(fb) <= p4_len and ((P4_START + fs) & 0xF) == 0:
                if all((not mask[j]) or p4_bytes[fs + j] == mb[j] for j in range(len(fb))):
                    # Check end boundary: next byte is either end-of-band or 0x90 or 16-byte aligned
                    end_off = fs + len(fb)
                    if end_off == p4_len or (end_off & 0xF) == 0 or p4_bytes[end_off] == 0x90:
                        hits.append(P4_START + fs)
            p = h + 1
    else:
        for fs in range(0, p4_len - len(fb) + 1, 16):
            if all((not mask[j]) or p4_bytes[fs + j] == mb[j] for j in range(len(fb))):
                end_off = fs + len(fb)
                if end_off == p4_len or (end_off & 0xF) == 0 or p4_bytes[end_off] == 0x90:
                    hits.append(P4_START + fs)
    return hits


def compile_tu(rel, extra_flags=None):
    os.makedirs(OBJ_DIR, exist_ok=True)
    rel_norm = rel.replace("/", "\\")
    src = os.path.join(P4_SRC, rel_norm)
    obj = os.path.join(OBJ_DIR, rel_norm.replace("\\", "__").rsplit(".", 1)[0] + ".obj")
    inc_flags = [f"/I{os.path.join(P4_SRC, d)}" for d in INC_SUBDIRS]
    cmd = [CL_EXE, "/nologo", "/c"] + BASE_FLAGS + BASE_DEFINES + (extra_flags or []) + inc_flags + [f"/Fo{obj}", src]
    r = subprocess.run(cmd, env=make_env(), capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    return obj, r.returncode, (r.stdout + r.stderr).strip()


def cmd_check(args):
    p4_bytes = load_p4_band()
    for rel in args.tus:
        obj, rc, out = compile_tu(rel)
        if rc != 0:
            print(f"[ERR] {rel}:\n{out}")
            continue
        funcs, _, cid = parse_coff_obj(open(obj, "rb").read())
        prod = (cid >> 16) if cid else 0
        bld = (cid & 0xFFFF) if cid else 0
        exact = 0
        print(f"=== {rel}  @comp.id=({prod},{bld})  funcs={len(funcs)} ===")
        for fn in funcs:
            hits = find_exact_in_band(fn["bytes"], fn["rels"], p4_bytes)
            if hits:
                exact += 1
                hstr = ", ".join(f"0x{h:08X}" for h in hits[:3])
                if len(hits) > 3:
                    hstr += f" (+{len(hits)-3})"
                print(f"  [EXACT] {fn['size']:4d} B  {hstr:24s}  {fn['name']}")
            else:
                print(f"  [MISS ] {fn['size']:4d} B  {'-':24s}  {fn['name']}")
        print(f"  -> {exact}/{len(funcs)} exact\n")


def cmd_diff(args):
    p4_bytes = load_p4_band()
    obj, rc, out = compile_tu(args.tu)
    if rc != 0:
        print(f"[ERR] {args.tu}:\n{out}")
        return
    funcs, _, _ = parse_coff_obj(open(obj, "rb").read())
    cands = [f for f in funcs if args.sym in f["name"]]
    if not cands:
        print(f"No function matching '{args.sym}' in {args.tu}. Available:")
        for f in funcs:
            print(" ", f["name"])
        return
    fn = cands[0]
    va = int(args.va, 16)
    off = va - P4_START
    # Determine target size if not specified: find next NOP-padded boundary after ret or use args.size
    if args.size:
        tsz = args.size
    else:
        # scan forward from off for at least max(fn["size"], 16) up to next function
        tsz = fn["size"]
        # extend to end of 16-byte block if non-NOP
        end_off = off + tsz
        while end_off < len(p4_bytes) and p4_bytes[end_off] != 0x90:
            end_off += 1
        tsz = end_off - off

    tbytes = p4_bytes[off : off + tsz]
    obytes = fn["bytes"]
    rel_map = {rv: (sym, rt) for rv, sym, rt in fn["rels"]}

    md = Cs(CS_ARCH_X86, CS_MODE_32)
    def dis(data, base, is_obj=False):
        lines = []
        for ins in md.disasm(data, base):
            extra = ""
            if is_obj:
                o0 = ins.address - base
                for rv in range(o0, o0 + ins.size):
                    if rv in rel_map:
                        extra += f" ; {rel_map[rv][0]}"
            lines.append(f"+{ins.address - base:04X}: {ins.mnemonic:7s} {ins.op_str}{extra}")
        return lines

    t_lines = dis(tbytes, va, False)
    o_lines = dis(obytes, va, True)
    print(f"=== DIFF {fn['name']}  ours={len(obytes)} B  target@0x{va:08X}={len(tbytes)} B ===")
    for line in difflib.unified_diff(t_lines, o_lines, fromfile=f"target@0x{va:08X}", tofile=fn["name"], n=3):
        print(line)


def cmd_scan(args):
    p4_bytes = load_p4_band()
    p4_len = len(p4_bytes)
    srcs = []
    for dp, _, fs in os.walk(P4_SRC):
        for f in sorted(fs):
            if f.endswith((".c", ".cpp")):
                srcs.append(os.path.relpath(os.path.join(dp, f), P4_SRC))

    def work(rel):
        obj, rc, out = compile_tu(rel)
        return rel, obj, rc, out

    with ThreadPoolExecutor(max_workers=3) as ex:
        results = list(ex.map(work, srcs))

    errs = [(r, out) for r, _, rc, out in results if rc != 0]
    print(f"Compiled {len(results)-len(errs)}/{len(results)} TUs OK ({len(errs)} errors)")
    for r, out in errs[:10]:
        print(f"  ERR {r}: {out.splitlines()[0] if out else ''}")

    cov = bytearray(p4_len)
    matched_vas = {}
    for rel, obj, rc, _ in results:
        if rc != 0:
            continue
        funcs, _, _ = parse_coff_obj(open(obj, "rb").read())
        for fn in funcs:
            if fn["size"] < 1:
                continue
            hits = find_exact_in_band(fn["bytes"], fn["rels"], p4_bytes)
            for va in hits:
                fs = va - P4_START
                for j in range(fn["size"]):
                    cov[fs + j] = 1
                end_off = fs + fn["size"]
                pad_end = (end_off + 15) & ~15
                if pad_end <= p4_len and all(p4_bytes[k] == 0x90 for k in range(end_off, pad_end)):
                    for k in range(end_off, pad_end):
                        cov[k] = 1
                matched_vas.setdefault(va, []).append((rel, fn["name"], fn["size"]))

    cov_b = sum(cov)
    print(f"Coverage: {cov_b:,} / {p4_len:,} B ({100.0*cov_b/p4_len:.2f}%)  distinct exact VAs: {len(matched_vas)}")
    gaps = []
    i = 0
    while i < p4_len:
        if cov[i] == 0:
            s = i
            while i < p4_len and cov[i] == 0:
                i += 1
            if not all(b == 0x90 for b in p4_bytes[s:i]):
                gaps.append((P4_START + s, P4_START + i, i - s))
        else:
            i += 1
    print(f"Remaining non-NOP gaps: {len(gaps)} ({sum(g[2] for g in gaps):,} B)")
    for s, e, sz in sorted(gaps, key=lambda x: -x[2])[:20]:
        print(f"  0x{s:08X}..0x{e:08X} ({sz:5d} B)")


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p_chk = sub.add_parser("check")
    p_chk.add_argument("tus", nargs="+")
    p_dif = sub.add_parser("diff")
    p_dif.add_argument("tu")
    p_dif.add_argument("sym")
    p_dif.add_argument("va")
    p_dif.add_argument("size", nargs="?", type=int, default=0)
    sub.add_parser("scan")
    args = ap.parse_args()
    if args.cmd == "check":
        cmd_check(args)
    elif args.cmd == "diff":
        cmd_diff(args)
    elif args.cmd == "scan":
        cmd_scan(args)


if __name__ == "__main__":
    main()
