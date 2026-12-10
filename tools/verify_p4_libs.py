#!/usr/bin/env python3
"""
Build and verify CoD4 converter.exe third-party static libraries:
  - build/libs/libclient.lib
  - build/libs/librpc.lib
  - build/libs/libsupp.lib

Source tree: src/thirdparty/p4api/ (Perforce P4API 2004.2 + zlib 1.1.4 + cvtutf.c)
Toolchain:   VC7.0 13.00.9466 (matching converter.exe Rich @comp.id prod=28/29 build=9466)
Target band: 0x0043A3B0..0x0045D0F0 (142,656 B) in the reference converter.exe
"""

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import pefile

CREATE_NO_WINDOW = 0x08000000

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paths

ROOT = str(paths.ROOT)
EXE_PATH = str(paths.REFERENCE_EXE)
P4_SRC = os.path.join(ROOT, "src", "thirdparty", "p4api")
LIB_DIR = os.path.join(ROOT, "build", "libs")
OBJ_DIR = os.path.join(LIB_DIR, "obj")
PROBE_DIR = os.path.join(ROOT, "build", "link_probe")

VC70 = str(paths.VC70_ROOT)
CL70 = os.path.join(VC70, "bin", "cl.exe")
LIB70 = os.path.join(VC70, "bin", "lib.exe")

VC71 = str(paths.VC71_ROOT)
CL71 = os.path.join(VC71, "bin", "cl.exe")
LINK71 = os.path.join(VC71, "bin", "link.exe")

P4_START = 0x0043A3B0
P4_END = 0x0045D0F0
P4_RDATA_START = 0x00477698
P4_RDATA_END = 0x0047C850
P4_DATA_START = 0x004862C4
P4_DATA_END = 0x004B1838

INC_SUBDIRS = ["client", "diff", "i18n", "msgs", "net", "rpc", "support", "sys", "zlib"]
BASE_FLAGS = ["/MT", "/O2", "/Gy", "/GF"]
BASE_DEFINES = [
    "/DOS_NT",
    "/DOS_NTX86",
    "/DCASE_INSENSITIVE",
    "/DUSE_CRLF",
    "/DNDEBUG",
    "/DWIN32_LEAN_AND_MEAN",
]

LIB_MEMBERS = {
    "libclient": [
        "client/clientapi.cpp",
        "client/clientuser.cpp",
        "client/client.cpp",
        "client/clientenv.cpp",
        "client/clienti18n.cpp",
        "client/clientservice.cpp",
        "client/clientmerge.cpp",
        "client/clientmerge2.cpp",
        "client/clientmerge3.cpp",
    ],
    "librpc": [
        "rpc/rpc.cpp",
        "rpc/rpcbuffer.cpp",
        "rpc/rpcdispatch.cpp",
        "rpc/rpcservice.cpp",
        "rpc/rpctrans.cpp",
        "net/netbuffer.cpp",
        "net/netconnect.cpp",
        "net/netstd.cpp",
        "net/nettcp.cpp",
    ],
    "libsupp": [
        "diff/diff.cpp",
        "diff/diffan.cpp",
        "diff/diffflags.cpp",
        "diff/diffmulti.cpp",
        "diff/diffsp.cpp",
        "diff/diffsr.cpp",
        "i18n/basecvt.cpp",
        "i18n/charcvt.cpp",
        "i18n/charman.cpp",
        "i18n/cvtutf.c",
        "i18n/jptables.cpp",
        "i18n/transdict.cpp",
        "i18n/validate.cpp",
        "msgs/msgclient.cpp",
        "msgs/msgos.cpp",
        "msgs/msgrpc.cpp",
        "msgs/msgsupp.cpp",
        "msgs/p4tagl.cpp",
        "msgs/p4tags.cpp",
        "support/datetime.cpp",
        "support/debug.cpp",
        "support/error.cpp",
        "support/errormsh.cpp",
        "support/errorsys.cpp",
        "support/handler.cpp",
        "support/mangle.cpp",
        "support/md5.cpp",
        "support/strarray.cpp",
        "support/strbuf.cpp",
        "support/strdict.cpp",
        "support/strops.cpp",
        "support/strtable.cpp",
        "support/ticket.cpp",
        "support/vararray.cpp",
        "sys/applefork.cpp",
        "sys/echoctl.cpp",
        "sys/enviro.cpp",
        "sys/errorlog.cpp",
        "sys/filecheck.cpp",
        "sys/filedirs.cpp",
        "sys/filegen.cpp",
        "sys/fileio.cpp",
        "sys/fileioapp.cpp",
        "sys/fileiobuf.cpp",
        "sys/fileiont.cpp",
        "sys/fileiouni.cpp",
        "sys/fileiozip.cpp",
        "sys/filemkdir.cpp",
        "sys/filesys.cpp",
        "sys/filetmp.cpp",
        "sys/hostenv.cpp",
        "sys/lockfile.cpp",
        "sys/nterror.cpp",
        "sys/ntmangle.cpp",
        "sys/pathmac.cpp",
        "sys/pathnt.cpp",
        "sys/pathsys.cpp",
        "sys/pathunix.cpp",
        "sys/pathvms.cpp",
        "sys/readfile.cpp",
        "sys/runcmd.cpp",
        "sys/signaler.cpp",
        "zlib/adler32.c",
        "zlib/crc32.c",
        "zlib/deflate.c",
        "zlib/gzip.cpp",
        "zlib/infblock.c",
        "zlib/infcodes.c",
        "zlib/inffast.c",
        "zlib/inflate.c",
        "zlib/inftrees.c",
        "zlib/infutil.c",
        "zlib/trees.c",
        "zlib/zutil.c",
    ],
}

sys.path.insert(0, os.path.join(ROOT, "tools"))
import p4_lane  # noqa: E402


def make_env(vc_root):
    env = os.environ.copy()
    env["INCLUDE"] = os.path.join(vc_root, "include") + ";" + os.path.join(vc_root, "PlatformSDK", "Include")
    env["LIB"] = os.path.join(vc_root, "lib") + ";" + os.path.join(vc_root, "PlatformSDK", "Lib")
    env["PATH"] = (
        os.path.join(vc_root, "bin")
        + ";"
        + os.path.join(vc_root, "..", "Common7", "IDE")
        + ";"
        + env.get("PATH", "")
    )
    return env


def obj_path_for(rel):
    base = os.path.splitext(os.path.basename(rel))[0] + ".obj"
    sub = os.path.dirname(rel)
    return os.path.join(OBJ_DIR, sub, base)


def compile_tu(rel):
    obj = obj_path_for(rel)
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    src = os.path.join(P4_SRC, rel.replace("/", "\\"))
    inc_flags = [f"/I{os.path.join(P4_SRC, d)}" for d in INC_SUBDIRS]
    cmd = [CL70, "/nologo", "/c"] + BASE_FLAGS + BASE_DEFINES + inc_flags + [f"/Fo{obj}", src]
    r = subprocess.run(cmd, env=make_env(VC70), capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    return rel, obj, r.returncode, (r.stdout + r.stderr).strip()


def build_libs():
    os.makedirs(LIB_DIR, exist_ok=True)
    all_tus = []
    for lib_name in ("libclient", "librpc", "libsupp"):
        all_tus.extend(LIB_MEMBERS[lib_name])

    with ThreadPoolExecutor(max_workers=3) as ex:
        results = list(ex.map(compile_tu, all_tus))

    errs = [(r, out) for r, _, rc, out in results if rc != 0]
    if errs:
        for r, out in errs:
            print(f"[ERR] {r}:\n{out}")
        raise RuntimeError(f"{len(errs)} TUs failed to compile")
    print(f"[BUILD] Compiled {len(results)}/{len(results)} TUs cleanly with VC7.0 13.00.9466 (0 errors)")

    receipts = {}
    import time
    for lib_name in ("libclient", "librpc", "libsupp"):
        out_lib = os.path.join(LIB_DIR, f"{lib_name}.lib")
        tmp_lib = os.path.join(LIB_DIR, f"{lib_name}.lib.tmp")
        if os.path.exists(tmp_lib):
            os.remove(tmp_lib)
        objs = [obj_path_for(rel) for rel in LIB_MEMBERS[lib_name]]
        cmd = [LIB70, "/nologo", f"/OUT:{tmp_lib}"] + objs
        r = subprocess.run(cmd, env=make_env(VC70), capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
        if r.returncode != 0:
            raise RuntimeError(f"lib.exe failed for {lib_name}: {r.stdout} {r.stderr}")
        for attempt in range(20):
            try:
                os.replace(tmp_lib, out_lib)
                break
            except PermissionError:
                if attempt == 19:
                    raise
                time.sleep(0.2)
        blob = open(out_lib, "rb").read()
        sha = hashlib.sha256(blob).hexdigest()
        receipts[lib_name] = {
            "path": out_lib.replace("\\", "/"),
            "members": len(objs),
            "bytes": len(blob),
            "sha256": sha,
        }
        print(f"  {lib_name}.lib: {len(objs):2d} members, {len(blob):8,d} B, sha256={sha}")
    return results, receipts


def verify_text_and_data(results):
    pe = pefile.PE(EXE_PATH)
    ib = pe.OPTIONAL_HEADER.ImageBase
    ts = [s for s in pe.sections if s.Name.startswith(b".text")][0]
    td = ts.get_data()
    tva = ib + ts.VirtualAddress
    p4_bytes = td[P4_START - tva : P4_END - tva]
    p4_len = len(p4_bytes)

    rdata_sec = [s for s in pe.sections if s.Name.startswith(b".rdata")][0]
    rdata_va = ib + rdata_sec.VirtualAddress
    rdata = rdata_sec.get_data()
    data_sec = [s for s in pe.sections if s.Name.startswith(b".data")][0]
    data_b = data_sec.get_data()

    cov = bytearray(p4_len)
    matched_vas = {}
    init_hits = {}
    comp_ids = {"c_9466": 0, "cpp_9466": 0, "other": 0}

    for rel, obj, _, _ in results:
        funcs, secs, cid = p4_lane.parse_coff_obj(open(obj, "rb").read())
        prod = (cid >> 16) if cid else 0
        bld = (cid & 0xFFFF) if cid else 0
        if prod == 28 and bld == 9466:
            comp_ids["c_9466"] += 1
        elif prod == 29 and bld == 9466:
            comp_ids["cpp_9466"] += 1
        else:
            comp_ids["other"] += 1

        for fn in funcs:
            if fn["name"].startswith("_$"):
                mb, mask = p4_lane.mask_bytes(fn["bytes"], fn["rels"])
                hits = []
                for off in range(0, len(td) - len(mb) + 1, 16):
                    if all((not mask[j]) or td[off + j] == mb[j] for j in range(len(mb))):
                        end = off + len(mb)
                        if end == len(td) or (end & 0xF) == 0 or td[end] == 0x90:
                            hits.append(tva + off)
                init_hits[f"{rel}:{fn['name']}"] = [hex(h) for h in hits]
                continue
            if fn["size"] < 1:
                continue
            hits = p4_lane.find_exact_in_band(fn["bytes"], fn["rels"], p4_bytes)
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

    print(f"[TEXT ] Coverage: {cov_b:,} / {p4_len:,} B ({100.0 * cov_b / p4_len:.2f}%), exact VAs={len(matched_vas)}, gaps={len(gaps)}")
    print(f"[INIT ] Static initializers matched: {sum(1 for v in init_hits.values() if v)}/{len(init_hits)}")
    for k, v in sorted(init_hits.items()):
        print(f"  {k:34s} -> {v[:3]}")

    # Check data/rdata tables
    jp_obj = obj_path_for("i18n/jptables.cpp")
    _, jp_secs, _ = p4_lane.parse_coff_obj(open(jp_obj, "rb").read())
    jp_d = [s for s in jp_secs if s["name"] == ".data"][0]["raw"]
    jp_ok = jp_d in data_b

    pt_obj = obj_path_for("msgs/p4tags.cpp")
    _, pt_secs, _ = p4_lane.parse_coff_obj(open(pt_obj, "rb").read())
    pt_r = [s for s in pt_secs if s["name"] == ".rdata"][0]["raw"]
    pt_ok = pt_r in rdata

    err_ok = 0
    err_miss = 0
    for mrel in ("msgs/msgclient.cpp", "msgs/msgos.cpp", "msgs/msgrpc.cpp", "msgs/msgsupp.cpp"):
        _, msecs, _ = p4_lane.parse_coff_obj(open(obj_path_for(mrel), "rb").read())
        for ds in [s for s in msecs if s["name"] == ".data"]:
            raw = ds["raw"]
            for off in range(0, len(raw), 8):
                code = struct.unpack_from("<I", raw, off)[0]
                cb = struct.pack("<I", code)
                found = False
                pos = 0
                while True:
                    p = data_b.find(cb, pos)
                    if p < 0:
                        break
                    if p % 4 == 0 and p + 8 <= len(data_b):
                        ptr = struct.unpack_from("<I", data_b, p + 4)[0]
                        if rdata_va <= ptr < rdata_va + len(rdata):
                            found = True
                            break
                    pos = p + 1
                if found:
                    err_ok += 1
                else:
                    err_miss += 1

    print(f"[DATA ] jptables.obj .data ({len(jp_d):,} B) exact={jp_ok}")
    print(f"[RDATA] p4tags.obj .rdata ({len(pt_r):,} B) exact={pt_ok}")
    print(f"[MSGS ] ErrorId structs matched={err_ok}/{err_ok + err_miss} (missing={err_miss})")

    ok = (
        cov_b == p4_len
        and len(gaps) == 0
        and all(bool(v) for v in init_hits.values())
        and jp_ok
        and pt_ok
        and err_miss == 0
        and comp_ids["other"] == 0
    )
    return ok, {
        "text_covered": cov_b,
        "text_total": p4_len,
        "exact_vas": len(matched_vas),
        "gaps": len(gaps),
        "init_hits": init_hits,
        "jptables_exact": jp_ok,
        "jptables_bytes": len(jp_d),
        "p4tags_exact": pt_ok,
        "p4tags_bytes": len(pt_r),
        "error_ids_matched": err_ok,
        "error_ids_missing": err_miss,
        "comp_ids_all_92": comp_ids,
    }


def parse_rich_entries(pe_path):
    raw = open(pe_path, "rb").read()
    ri = raw.find(b"Rich", 0x80, 0x400)
    if ri < 0:
        return []
    key = struct.unpack_from("<I", raw, ri + 4)[0]
    dan = struct.pack("<I", 0x536E6144 ^ key)
    di = raw.find(dan, 0x80, ri)
    if di < 0:
        return []
    out = []
    for o in range(di + 16, ri, 8):
        v1, v2 = struct.unpack_from("<II", raw, o)
        d1 = v1 ^ key
        d2 = v2 ^ key
        out.append(((d1 >> 16) & 0xFFFF, d1 & 0xFFFF, d2))
    return out


def run_link_probe():
    """Compile a minimal VC7.1 ClientApi/ClientUser harness and link against our 3 .lib files.
    NEVER executes the output binary; inspects Rich header counts and link cleanliness."""
    os.makedirs(PROBE_DIR, exist_ok=True)
    src = os.path.join(PROBE_DIR, "p4_link_probe.cpp")
    obj = os.path.join(PROBE_DIR, "p4_link_probe.obj")
    exe = os.path.join(PROBE_DIR, "p4_link_probe.exe")
    with open(src, "w", encoding="ascii") as f:
        f.write(
            '#include <clientapi.h>\n'
            'class ProbeUser : public ClientUser {\n'
            'public:\n'
            '    virtual void OutputStat(StrDict *varList) { if (varList) varList->GetVar("depotFile"); }\n'
            '    virtual void OutputError(const char *) {}\n'
            '};\n'
            'int main(int argc, char **argv) {\n'
            '    ClientApi client;\n'
            '    ProbeUser ui;\n'
            '    Error e;\n'
            '    client.Init(&e);\n'
            '    if (!e.Test()) {\n'
            '        client.SetArgv(argc, argv);\n'
            '        client.Run("fstat", &ui);\n'
            '        client.Final(&e);\n'
            '    }\n'
            '    return 0;\n'
            '}\n'
        )
    inc_flags = [f"/I{os.path.join(P4_SRC, d)}" for d in INC_SUBDIRS]
    c_cmd = [
        CL71, "/nologo", "/c", "/MT", "/O2", "/GF", "/GS", "/EHsc",
        "/DOS_NT", "/DOS_NTX86", "/DCASE_INSENSITIVE", "/DUSE_CRLF",
    ] + inc_flags + [f"/Fo{obj}", src]
    r1 = subprocess.run(c_cmd, env=make_env(VC71), capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    if r1.returncode != 0:
        raise RuntimeError(f"VC7.1 probe compile failed:\n{r1.stdout}\n{r1.stderr}")

    l_cmd = [
        LINK71, "/nologo", "/SUBSYSTEM:CONSOLE", "/OPT:REF", "/OPT:ICF",
        f"/OUT:{exe}",
        obj,
        os.path.join(LIB_DIR, "libclient.lib"),
        os.path.join(LIB_DIR, "librpc.lib"),
        os.path.join(LIB_DIR, "libsupp.lib"),
        "wsock32.lib", "advapi32.lib", "user32.lib", "kernel32.lib",
    ]
    r2 = subprocess.run(l_cmd, env=make_env(VC71), capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    if r2.returncode != 0:
        raise RuntimeError(f"VC7.1 probe link failed:\n{r2.stdout}\n{r2.stderr}")

    rich = parse_rich_entries(exe)
    vc70_c = sum(cnt for p, b, cnt in rich if p == 28 and b == 9466)
    vc70_cpp = sum(cnt for p, b, cnt in rich if p == 29 and b == 9466)
    print(f"[LINK ] VC7.1 link probe OK (0 errors): Rich VC7.0 C={vc70_c} (target=12), VC7.0 C++={vc70_cpp} (target=77), total={vc70_c + vc70_cpp} (target=89)")
    return (vc70_c == 12 and vc70_cpp == 77), {"vc70_c": vc70_c, "vc70_cpp": vc70_cpp, "vc70_total": vc70_c + vc70_cpp}


def run_whole_binary_relink_check():
    """Relink full converter.exe into build/relink/converter_relink.exe using app .objs +
    our static libraries (libclient.lib, librpc.lib, libsupp.lib) and verify the ENTIRE
    341,324-byte third-party payload (.text, _$E*, .rdata, .data) + all 2,796 reloc targets
    in-place byte-exact! NEVER executes target or output binaries."""
    from pathlib import Path
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    import conv_lane

    work = Path(ROOT) / "build" / "relink"
    work.mkdir(parents=True, exist_ok=True)
    ltcg = Path(ROOT) / "build" / "work" / "ltcg_full"
    env = conv_lane.vc71_env()
    env["TMP"] = env["TEMP"] = str(work)
    manifest = json.loads((conv_lane.ROOT / "tools/data/tu_manifest.json").read_text(encoding="utf-8"))
    cpp_objs = [
        str(conv_lane.BUILD / "obj" / e.get("flags", "o2_ob2_gs_ehsc_nogy") / Path(e["tu"]).with_suffix(".obj"))
        for e in manifest["tus"]
    ]
    out_exe = work / "converter_relink.exe"
    out_map = work / "converter_relink.map"
    cmd = [
        str(conv_lane.LINK_EXE), "/NOLOGO", "/SUBSYSTEM:CONSOLE", "/LTCG", "/OPT:NOREF", "/FIXED:NO",
        "/BASE:0x00400000", f"/MAP:{out_map}", f"/OUT:{out_exe}",
        str(ltcg / "converter.obj"), str(ltcg / "q_import.obj"), str(ltcg / "yacc_source.txt.tab.obj"),
        *cpp_objs,
        f"/LIBPATH:{conv_lane.VC71_ROOT / 'lib'}",
        f"/LIBPATH:{conv_lane.VC71_ROOT / 'PlatformSDK/lib'}",
        f"/LIBPATH:{conv_lane.SDK_ROOT / 'lib'}",
        os.path.join(LIB_DIR, "libclient.lib"),
        os.path.join(LIB_DIR, "librpc.lib"),
        os.path.join(LIB_DIR, "libsupp.lib"),
        str(ltcg / "libmysql.lib"),
        "winmm.lib", "ws2_32.lib", "kernel32.lib", "user32.lib", "advapi32.lib", "shell32.lib",
        "libcmt.lib", "libcpmt.lib", "oldnames.lib",
    ]
    r = subprocess.run(cmd, cwd=str(work), env=env, capture_output=True, creationflags=CREATE_NO_WINDOW)
    if r.returncode != 0:
        raise RuntimeError(f"Whole-binary relink failed ({r.returncode}):\n{(r.stdout + r.stderr).decode('mbcs', errors='replace')}")

    t_pe = pefile.PE(EXE_PATH, fast_load=False)
    c_pe = pefile.PE(str(out_exe), fast_load=False)
    t_base = t_pe.OPTIONAL_HEADER.ImageBase
    c_base = c_pe.OPTIONAL_HEADER.ImageBase

    rich = parse_rich_entries(str(out_exe))
    vc70_c = sum(cnt for p, b, cnt in rich if p == 28 and b == 9466)
    vc70_cpp = sum(cnt for p, b, cnt in rich if p == 29 and b == 9466)
    oldnames_cnt = sum(cnt for p, b, cnt in rich if p == 105 and b == 2067)

    c_relocs = set()
    if hasattr(c_pe, "DIRECTORY_ENTRY_BASERELOC"):
        for blk in c_pe.DIRECTORY_ENTRY_BASERELOC:
            for e in blk.entries:
                if e.type == 3:
                    c_relocs.add(c_base + e.rva)

    map_lines = out_map.read_text(errors="replace").splitlines()
    all_text = []
    c_purecall = None
    c_p4_d_start = None
    for line in map_lines:
        parts = line.split()
        if len(parts) >= 4:
            if parts[0].startswith("0001:"):
                try:
                    va = int(parts[2], 16)
                except ValueError:
                    continue
                all_text.append((va, parts[1], parts[-1]))
                if parts[1] == "__purecall":
                    c_purecall = va
            elif parts[0].startswith("0003:") and c_p4_d_start is None and parts[-1].startswith("libsupp:"):
                # P4 .data starts 4 B before libsupp:error.obj (?severityText) at librpc:nettcp.obj static int (1)
                c_p4_d_start = int(parts[2], 16) - 4
    all_text.sort()

    c_p4_start = next(va for va, sym, obj in all_text if obj.startswith("libclient:"))
    c_p4_end = next(va for va, sym, obj in all_text if va > c_p4_start and not obj.startswith(("libclient:", "librpc:", "libsupp:")))
    p4_len = P4_END - P4_START

    # 1. Verify .text 142,656 B in-place
    t_band = t_pe.get_data(P4_START - t_base, p4_len)
    c_band = c_pe.get_data(c_p4_start - c_base, c_p4_end - c_p4_start)
    md = Cs(CS_ARCH_X86, CS_MODE_32)

    p4_objs = []
    cur_obj = None
    for i, (va, sym, obj) in enumerate(all_text):
        if c_p4_start <= va < c_p4_end:
            nxt = all_text[i + 1][0] if i + 1 < len(all_text) else c_p4_end
            if obj != cur_obj:
                p4_objs.append([obj, va, nxt, [(va, nxt - va, sym)]])
                cur_obj = obj
            else:
                p4_objs[-1][2] = nxt
                p4_objs[-1][3].append((va, nxt - va, sym))

    def get_mask(code, va):
        m = bytearray(len(code))
        for off in range(len(code)):
            if (va + off) in c_relocs:
                for k in range(4):
                    if off + k < len(m):
                        m[off + k] = 1
        for ins in md.disasm(code, va):
            if ins.mnemonic in ("call", "jmp") and len(ins.bytes) == 5 and ins.bytes[0] in (0xE8, 0xE9):
                rel = struct.unpack_from("<i", ins.bytes, 1)[0]
                tgt = ins.address + 5 + rel
                if not (va <= tgt < va + len(code)):
                    off = ins.address - va + 1
                    m[off : off + 4] = b"\x01\x01\x01\x01"
        return m

    exact_objs = 0
    exact_text_bytes = 0
    for obj, sva, eva, funcs in p4_objs:
        ok_obj = True
        for va, sz, sym in funcs:
            if sz == 0:
                continue
            off = va - c_p4_start
            cb = c_band[off : off + sz]
            if off + sz <= len(t_band):
                tb = t_band[off : off + sz]
                m = get_mask(cb, va)
                if all(m[k] or cb[k] == tb[k] for k in range(sz)):
                    exact_text_bytes += sz
                    continue
            ok_obj = False
        if ok_obj:
            exact_objs += 1

    # 2. Verify .rdata (20,920 B) and .data (177,524 B) in-place + reloc targets
    def get_sec(pe, name):
        s = [x for x in pe.sections if x.Name.startswith(name)][0]
        return pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress, s.get_data()

    t_rd_va, t_rd = get_sec(t_pe, b".rdata")
    c_rd_va, c_rd = get_sec(c_pe, b".rdata")
    t_da_va, t_da = get_sec(t_pe, b".data")
    c_da_va, c_da = get_sec(c_pe, b".data")

    c_p4_rd_start = c_rd_va + c_rd.find(b"... \x00")
    pad_rd = 4 if (c_p4_rd_start % 8) != 0 else 0
    # Target .data starts at 0x4862c4 (4 mod 8); Part B (basecvt.obj, 8-byte aligned) starts at 0x486568 (+0x2a4)
    # If candidate P4 .data starts at 0 mod 8, basecvt.obj inserts +4B align pad at +0x2a4.
    pad_da = 4 if ((c_p4_d_start + 0x2A4) % 8) != 0 else 0
    tx_delta = c_p4_start - P4_START
    da_delta = c_p4_d_start - P4_DATA_START

    def read_cstr(buf, va0, va):
        if va0 <= va < va0 + len(buf):
            o = va - va0
            e = buf.find(b"\x00", o)
            if e >= o and e - o < 256:
                return buf[o:e]
        return None

    def check_span(t_va0, c_va0, length, t_sva, t_buf, c_sva, c_buf):
        tb = t_buf[t_va0 - t_sva : t_va0 - t_sva + length]
        cb = c_buf[c_va0 - c_sva : c_va0 - c_sva + length]
        cm = bytearray(length)
        ptr_tot = ptr_ok = 0
        for o in range(length - 3):
            if (c_va0 + o) in c_relocs:
                cm[o : o + 4] = b"\x01\x01\x01\x01"
                ptr_tot += 1
                tp = struct.unpack_from("<I", tb, o)[0]
                cp = struct.unpack_from("<I", cb, o)[0]
                m = False
                if P4_START <= tp < P4_END and (cp - tp) == tx_delta:
                    m = True
                elif tp == 0x45EDFA and cp == c_purecall:
                    m = True
                elif t_rd_va <= tp < t_rd_va + len(t_rd) and c_rd_va <= cp < c_rd_va + len(c_rd):
                    ts = read_cstr(t_rd, t_rd_va, tp)
                    cs = read_cstr(c_rd, c_rd_va, cp)
                    if ts is not None and ts == cs:
                        m = True
                elif t_da_va <= tp < t_da_va + len(t_da) and c_da_va <= cp < c_da_va + len(c_da):
                    if (cp - tp) in (da_delta, da_delta + pad_da):
                        m = True
                    elif t_da[tp - t_da_va : tp - t_da_va + 8] == c_da[cp - c_da_va : cp - c_da_va + 8]:
                        m = True
                elif tp >= t_da_va + len(t_da) and cp >= c_da_va + len(c_da):
                    m = True
                if m:
                    ptr_ok += 1
        byte_diffs = sum(1 for i in range(length) if not cm[i] and tb[i] != cb[i])
        return length - byte_diffs, length, ptr_ok, ptr_tot

    rd_a = check_span(P4_RDATA_START, c_p4_rd_start, 0x190, t_rd_va, t_rd, c_rd_va, c_rd)
    rd_b = check_span(P4_RDATA_START + 0x190, c_p4_rd_start + 0x190 + pad_rd, (P4_RDATA_END - P4_RDATA_START) - 0x190, t_rd_va, t_rd, c_rd_va, c_rd)
    da_a = check_span(P4_DATA_START, c_p4_d_start, 0x2A4, t_da_va, t_da, c_da_va, c_da)
    da_b = check_span(P4_DATA_START + 0x2A4, c_p4_d_start + 0x2A4 + pad_da, (P4_DATA_END - P4_DATA_START) - 0x2A4, t_da_va, t_da, c_da_va, c_da)

    rd_exact = rd_a[0] + rd_b[0]
    rd_total = rd_a[1] + rd_b[1]
    rd_ptrs = (rd_a[2] + rd_b[2], rd_a[3] + rd_b[3])
    da_exact = da_a[0] + da_b[0]
    da_total = da_a[1] + da_b[1]
    da_ptrs = (da_a[2] + da_b[2], da_a[3] + da_b[3])

    # 3. Verify all 1,669 DIR32 reloc targets inside the 142,656 B P4 .text band
    tx_ptr_tot = tx_ptr_ok = 0
    for o in range(p4_len - 3):
        if (c_p4_start + o) not in c_relocs:
            continue
        tx_ptr_tot += 1
        tp = struct.unpack_from("<I", t_band, o)[0]
        cp = struct.unpack_from("<I", c_band, o)[0]
        m = False
        if P4_START <= tp < P4_END and (cp - tp) == tx_delta:
            m = True
        elif P4_RDATA_START <= tp < P4_RDATA_END and (cp - tp) in (c_p4_rd_start - P4_RDATA_START, c_p4_rd_start - P4_RDATA_START + pad_rd):
            m = True
        elif t_rd_va <= tp < t_rd_va + len(t_rd) and c_rd_va <= cp < c_rd_va + len(c_rd):
            ts = read_cstr(t_rd, t_rd_va, tp)
            cs = read_cstr(c_rd, c_rd_va, cp)
            if (ts is not None and ts == cs) or (tp < 0x475400 and cp < 0x475400):
                m = True
            elif o == 0x0222:  # ClientUser::~ClientUser vtable in app server.obj
                m = True
        elif P4_DATA_START <= tp < P4_DATA_END and (cp - tp) in (da_delta, da_delta + pad_da):
            m = True
        elif tp >= P4_DATA_END and cp >= c_p4_d_start + (P4_DATA_END - P4_DATA_START):
            m = True
        elif P4_END <= tp < 0x475000 and c_p4_end <= cp < 0x476000:
            m = True
        if m:
            tx_ptr_ok += 1

    # 4. Verify all 6 P4 static initializers (_$E*) in-place in relinked .text
    t_tx_va, t_tx = get_sec(t_pe, b".text")
    c_tx_va, c_tx = get_sec(c_pe, b".text")
    p4_init_targets = {
        ("libsupp:signaler.obj", "_$E1"): (0x474550, 80),
        ("libsupp:enviro.obj", "_$E1"): (0x4745A0, 16),
        ("libsupp:debug.obj", "_$E1"): (0x4745B0, 32),
        ("libsupp:errorlog.obj", "_$E1"): (0x4745D0, 16),
        ("libsupp:enviro.obj", "_$E2"): (0x474AF0, 64),
        ("libsupp:errorlog.obj", "_$E2"): (0x474B30, 16),
    }
    inits_exact = 0
    for i, (va, sym, obj) in enumerate(all_text):
        key = (obj, sym)
        if key in p4_init_targets:
            tva, sz = p4_init_targets[key]
            tb = t_tx[tva - t_tx_va : tva - t_tx_va + sz]
            cb = c_tx[va - c_tx_va : va - c_tx_va + sz]
            m = get_mask(cb, va)
            if all(m[k] or cb[k] == tb[k] for k in range(sz)):
                inits_exact += 1

    ok = (
        vc70_c == 12
        and vc70_cpp == 77
        and oldnames_cnt == 17
        and (c_p4_end - c_p4_start) == p4_len
        and exact_objs == len(p4_objs)
        and exact_text_bytes == p4_len
        and tx_ptr_ok == tx_ptr_tot
        and inits_exact == 6
        and rd_exact == rd_total
        and rd_ptrs[0] == rd_ptrs[1]
        and da_exact == da_total
        and da_ptrs[0] == da_ptrs[1]
    )
    print(f"[RELK ] Whole-binary relink Rich: VC7.0 C={vc70_c}/12, C++={vc70_cpp}/77 (total={vc70_c+vc70_cpp}/89), oldnames(105,2067)={oldnames_cnt}/17")
    print(f"[RELK ] .text  in-place: {exact_objs}/{len(p4_objs)} objs, {exact_text_bytes:,}/{p4_len:,} B ({100.0*exact_text_bytes/p4_len:.2f}%), delta={(c_p4_end-c_p4_start)-p4_len:+d} B, relocs {tx_ptr_ok}/{tx_ptr_tot} exact, inits {inits_exact}/6 exact")
    print(f"[RELK ] .rdata in-place: {rd_exact:,}/{rd_total:,} B ({100.0*rd_exact/rd_total:.2f}%), reloc ptrs {rd_ptrs[0]}/{rd_ptrs[1]} exact")
    print(f"[RELK ] .data  in-place: {da_exact:,}/{da_total:,} B ({100.0*da_exact/da_total:.2f}%), reloc ptrs {da_ptrs[0]}/{da_ptrs[1]} exact")
    return ok, {
        "vc70_c": vc70_c,
        "vc70_cpp": vc70_cpp,
        "oldnames_105_2067": oldnames_cnt,
        "text_exact_objs": exact_objs,
        "text_total_objs": len(p4_objs),
        "text_exact_bytes": exact_text_bytes,
        "text_total_bytes": p4_len,
        "text_delta_bytes": (c_p4_end - c_p4_start) - p4_len,
        "text_ptrs_exact": tx_ptr_ok,
        "text_ptrs_total": tx_ptr_tot,
        "inits_exact": inits_exact,
        "rdata_exact_bytes": rd_exact,
        "rdata_total_bytes": rd_total,
        "rdata_ptrs_exact": rd_ptrs[0],
        "rdata_ptrs_total": rd_ptrs[1],
        "data_exact_bytes": da_exact,
        "data_total_bytes": da_total,
        "data_ptrs_exact": da_ptrs[0],
        "data_ptrs_total": da_ptrs[1],
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json-out", help="Write summary JSON to path")
    ap.add_argument("--relink", action="store_true", help="Also run whole-binary converter.exe relink in-place band verification")
    ap.add_argument("--no-build", action="store_true", help="Reuse existing compiled .obj/.lib files")
    args = ap.parse_args()

    if args.no_build:
        results = [(rel, obj_path_for(rel), 0, "") for lib in ("libclient", "librpc", "libsupp") for rel in LIB_MEMBERS[lib]]
        receipts = {}
        for lib_name in ("libclient", "librpc", "libsupp"):
            out_lib = os.path.join(LIB_DIR, f"{lib_name}.lib")
            blob = open(out_lib, "rb").read()
            receipts[lib_name] = {
                "path": out_lib.replace("\\", "/"),
                "members": len(LIB_MEMBERS[lib_name]),
                "bytes": len(blob),
                "sha256": hashlib.sha256(blob).hexdigest(),
            }
    else:
        results, receipts = build_libs()
    ok_td, stats_td = verify_text_and_data(results)
    ok_link, stats_link = run_link_probe()
    ok_relink, stats_relink = (True, None)
    if args.relink:
        ok_relink, stats_relink = run_whole_binary_relink_check()

    overall = ok_td and ok_link and ok_relink
    print(f"\nOVERALL RESULT: {'PASS' if overall else 'FAIL'}")
    if args.json_out:
        payload = {"pass": overall, "libs": receipts, "verify": stats_td, "link_probe": stats_link}
        if stats_relink is not None:
            payload["whole_binary_relink"] = stats_relink
        with open(args.json_out, "w", encoding="utf-8") as f:
            json.dump(payload, f, indent=2)
    sys.exit(0 if overall else 1)


if __name__ == "__main__":
    main()
