"""Build & strictly verify ALL 3 /GL (LTCG) TUs (converter.cpp, q_import.c, parser/yacc_source.txt.tab.c)
linked with all 39 non-/GL C++ TUs against CoD4 converter.exe.

Never executes target or output binaries. All subprocesses run windowless (CREATE_NO_WINDOW).
"""
from __future__ import annotations

import argparse
import json
import struct
import subprocess
import sys
from pathlib import Path

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, str(Path(__file__).resolve().parent))
import conv_lane
from conv_lane import (
    ROOT, SRC, BUILD, VC71_ROOT, SDK_ROOT, CL_EXE, LINK_EXE,
    CREATE_NO_WINDOW, TargetImage, vc71_env,
)
from verify_ltcg import LTCG_FUNCS, parse_map, get_pe_reloc_offsets

# All 126 non-STL functions in converter.cpp (0x004012d0..0x0040ef00).
# Spans go up to the next function's aligned start; trailing 0xCC padding is trimmed on both sides.
CONVERTER_FUNCS = [
    ("?Com_BlockChecksum32@@", 0x4012d0, 0x4012e0),
    ("?GetVerbose@ConvertValueImpl@@", 0x401460, 0x401470),
    ("?GetDirTypeForAsset@@", 0x401470, 0x4014c0),
    ("?SetCurrentGameDirType@@", 0x4014c0, 0x401550),
    ("?GetName@ConvertValueImpl@@", 0x401550, 0x4015a0),
    ("?GetSourceDirectory@ConvertValueImpl@@", 0x4015a0, 0x4015c0),
    ("?GetTargetDirectory@ConvertValueImpl@@", 0x4015c0, 0x401650),
    ("?GetRelativeTargetDirectory@ConvertValueImpl@@", 0x401650, 0x4016e0),
    ("?GetSourceRootDirectory@ConvertValueImpl@@", 0x4016e0, 0x401700),
    ("?GetTargetRootDirectory@ConvertValueImpl@@", 0x401700, 0x401720),
    ("?GetTargetPlatformRootDirectory@ConvertValueImpl@@", 0x401720, 0x401740),
    ("?GetTargetSharedRootDirectory@ConvertValueImpl@@", 0x401740, 0x401760),
    ("??1ConvertValueImpl@@", 0x401760, 0x4017d0),
    ("?SetVariable@ConvertValueImpl@@", 0x4017d0, 0x401870),
    ("?GetVariable@ConvertValueImpl@@", 0x401870, 0x401990),
    ("?GetNextKey@ConvertValueImpl@@", 0x401990, 0x4019d0),
    ("?GetValue@ConvertValueImpl@@", 0x4019d0, 0x401a40),
    ("??0ConvertValueImpl@@", 0x401a40, 0x401a60),
    ("??0ConvertValue@@", 0x401a60, 0x401a70),
    ("?IsPrimType@ConvertValueImpl@@", 0x401a70, 0x401b20),
    ("?GetPrimType@ConvertValueImpl@@", 0x401b20, 0x401c00),
    ("?GetPlatform@ConvertValueImpl@@", 0x401c00, 0x401c10),
    ("?GetPlatformName@ConvertValueImpl@@", 0x401c10, 0x401c30),
    ("?GetString@ConvertValueImpl@@", 0x401c30, 0x401d10),
    ("?GetInteger@ConvertValueImpl@@", 0x401d10, 0x401e20),
    ("?GetFloat@ConvertValueImpl@@", 0x401e20, 0x401f40),
    ("?CreatePath@@", 0x401f70, 0x402250),
    ("?CreateCanonicalFilename@@", 0x402250, 0x402310),
    ("?LogError@@", 0x402310, 0x402460),
    ("?Error@@YAXPBD@Z", 0x402460, 0x4024a0),
    ("?Error@ConvertValueImpl@@", 0x4024a0, 0x4024d0),
    ("?AddCacheFile@@", 0x4024d0, 0x402660),
    ("?AddCacheFileList@@", 0x402660, 0x402850),
    ("?ClearCacheFiles@@", 0x402850, 0x402910),
    ("?RemoveSourceCacheFile@@", 0x402910, 0x4029f0),
    ("?ClearSourceCacheFile@@", 0x4029f0, 0x402ab0),
    ("?LoadCacheFiles@@", 0x402ab0, 0x402e30),
    ("?SaveCacheFiles@@", 0x402e30, 0x403210),
    ("?GetFilePath@@", 0x403210, 0x4032c0),
    ("?IsWildcardFile@@", 0x4032c0, 0x4032f0),
    ("?IsConvertFile@@", 0x4032f0, 0x403330),
    ("?LoadXenonDeleteDirs@@", 0x403330, 0x4034a0),
    ("?ShouldDeleteFileOnXenon@@", 0x4034a0, 0x403540),
    ("?DeleteFileTargetFile@@", 0x403540, 0x403720),
    ("?DeleteFileWildcard@@", 0x403720, 0x403bc0),
    ("?AddCacheFileToLists@@", 0x403bc0, 0x403f50),
    ("?AddTargetFile@ConvertValueImpl@@", 0x403f50, 0x403f60),
    ("?AddUnchangedTargetFile@ConvertValueImpl@@", 0x403f60, 0x403f70),
    ("?AddDebugFile@ConvertValueImpl@@", 0x403f70, 0x403f80),
    ("?FileExists@@", 0x403f80, 0x403fb0),
    ("?GetFileTime@@", 0x403fb0, 0x404110),
    ("?AddSourceFile@ConvertValueImpl@@", 0x404110, 0x4045b0),
    ("?AddSourceAsset@ConvertValueImpl@@", 0x4045b0, 0x4049d0),
    ("?AddRefToTargetFilesInternal@@", 0x4049d0, 0x404b60),
    ("?FilterTargetFiles@@", 0x404b60, 0x404cf0),
    ("?RemoveRefToTargetFiles@ConvertInfo@@", 0x404cf0, 0x404ff0),
    ("?BuildTargetDirectoryList@ConvertInfo@@", 0x404ff0, 0x405140),
    ("?SetTargetFiles@@", 0x405140, 0x405250),
    ("?ReadTargetFileInfo@@", 0x405250, 0x405670),
    ("?WriteTargetFileInfo@@", 0x405670, 0x4058d0),
    ("?DeleteTargetFileInfo@@", 0x4058d0, 0x405b30),
    ("?ReadDeffileVersion@@", 0x405b30, 0x405bb0),
    ("?WriteDeffileVersion@@", 0x405bb0, 0x405c20),
    ("?PreConvert@@", 0x405c20, 0x405c30),
    ("?PostConvert@@", 0x405c30, 0x405c70),
    ("??_GConvertValueImpl@@", 0x405c70, 0x405c90),
    ("?HandleGdtTargetFile@@", 0x405c90, 0x405cf0),
    ("?RecordTargetFile@ConvertValueImpl@@", 0x405cf0, 0x406b80),
    ("??0TargetFileInfo_t@@", 0x406b80, 0x406ba0),
    ("??1TargetFileInfo_t@@", 0x406ba0, 0x406bf0),
    ("?RecordTargetFiles@ConvertValueImpl@@", 0x406c20, 0x406d10),
    ("?UpToDate@ConvertInfo@@", 0x406d10, 0x408160),
    ("?UpdateRefToTargetFiles@ConvertInfo@@", 0x408160, 0x408260),
    ("?ServerCacheConvertedFile@@", 0x408260, 0x408370),
    ("?Converter_PrintConvertMessage@@", 0x408370, 0x4083e0),
    ("?ConvertAsset@ConvertInfo@@", 0x4083e0, 0x408d30),
    ("?SaveAllCacheFiles@@", 0x408d30, 0x408e00),
    ("?GetUnreferencedFilesCache@@", 0x408e00, 0x408ee0),
    ("?ErrorDllLoad@@", 0x408ee0, 0x409010),
    ("?LoadDll@@", 0x409010, 0x409110),
    ("?FindLoadDll@@", 0x409110, 0x409380),
    ("?IsValidPlatform@@", 0x409380, 0x409580),
    ("?ProcessAllGdtFiles@@", 0x409580, 0x4095a0),
    ("?AddChangeListAssets@@", 0x4095a0, 0x409860),
    ("?AddTargetFilesToDerivedChangeList@@", 0x409860, 0x409a40),
    ("?Converter_ClearWillConvertInfo@@", 0x409a40, 0x409a70),
    ("?Converter_PrintWillConvertInfo@@", 0x409a70, 0x409aa0),
    ("?DoConvertPass@@", 0x409aa0, 0x40b2a0),
    ("??0ConvertInfo@@", 0x40b2a0, 0x40b310),
    ("??1ConvertInfo@@", 0x40b310, 0x40b3f0),
    ("?ConsoleColorInit@@", 0x40b3f0, 0x40b420),
    ("?ConvertGdf@@", 0x40b420, 0x40b5b0),
    ("?CompareChangeList@@YAXV", 0x40b5b0, 0x40b900),
    ("?CompareChangeList@@YAXXZ", 0x40b900, 0x40b9e0),
    ("?DoConvert@@", 0x40b9e0, 0x40bf00),
    ("?RemoveAssetListFromConvertList@@", 0x40bf00, 0x40c050),
    ("?RemoveConvertFile@@", 0x40c050, 0x40c2d0),
    ("?AddIndividualAssetToConvertList@@", 0x40c2d0, 0x40c520),
    ("?MoveAssetListToConvertList@@", 0x40c520, 0x40c550),
    ("?AddAssetsFromGdtToConvertList@@", 0x40c550, 0x40c9a0),
    ("?AddConvertFileInternal@@", 0x40c9a0, 0x40ce60),
    ("?AddConvertFile@@", 0x40ce60, 0x40ce90),
    ("?CacheConvertListForDirType@@", 0x40ce90, 0x40d0d0),
    ("?CacheConvertList@@", 0x40d0d0, 0x40d1d0),
    ("?CacheConvert@@", 0x40d1d0, 0x40d250),
    ("?GetCleanGameDir@@", 0x40d250, 0x40d350),
    ("?OnExit@@", 0x40d350, 0x40d360),
    ("?Finish@@", 0x40d360, 0x40d3d0),
    ("?SetPlatform@@", 0x40d3d0, 0x40d3f0),
    ("?CommandLineHelp@@", 0x40d3f0, 0x40d450),
    ("?SetDefaultParms@@", 0x40d450, 0x40d570),
    ("?CheckSufficientParms@@", 0x40d570, 0x40d600),
    ("?ParseChangeList@@", 0x40d600, 0x40d7d0),
    ("?InitChangeList@@", 0x40d7d0, 0x40da30),
    ("?ParseParms@@", 0x40da30, 0x40e0f0),
    ("?ParseCfg@@", 0x40e0f0, 0x40e2c0),
    ("?OutputZoneSourceForAsset@@", 0x40e2c0, 0x40e5d0),
    ("?OutputZoneSource@@", 0x40e5d0, 0x40e730),
    ("?InitCachePath@@", 0x40e730, 0x40e8b0),
    ("?GetSemaphoreFileName@@", 0x40e8b0, 0x40e930),
    ("?IsConverterProcess@@", 0x40e930, 0x40ea50),
    ("?IsConverterRunning@@", 0x40ea50, 0x40eb90),
    ("_main", 0x40eb90, 0x40edb0),
    ("?newAlloc@@", 0x40edb0, 0x40ee40),
    ("??2@YAPAXI@Z", 0x40ee40, 0x40ee50),
    ("??3@YAXPAX@Z", 0x40ee50, 0x40ef00),
]

EXT_STUB_CPP = r"""
#include "p4/clientapi.h"
#include "mysql/mysql.h"

StrDict::~StrDict() {}
StrPtr *StrDict::GetVar(const char *) { return 0; }
Error::~Error() {}
ClientUser::~ClientUser() {}
void ClientUser::InputData(StrBuf *, Error *) {}
void ClientUser::HandleError(Error *) {}
void ClientUser::Message(Error *) {}
void ClientUser::OutputError(const char *) {}
void ClientUser::OutputInfo(char, const char *) {}
void ClientUser::OutputBinary(const char *, int) {}
void ClientUser::OutputText(const char *, int) {}
void ClientUser::OutputStat(StrDict *) {}
void ClientUser::Prompt(const StrPtr &, StrBuf &, int, Error *) {}
void ClientUser::ErrorPause(char *, Error *) {}
void ClientUser::Edit(FileSys *, Error *) {}
void ClientUser::Diff(FileSys *, FileSys *, int, char *, Error *) {}
void ClientUser::Merge(FileSys *, FileSys *, FileSys *, FileSys *, Error *) {}
int ClientUser::Resolve(ClientMerge *, Error *) { return 0; }
void ClientUser::Help(const char *const *) {}
FileSys *ClientUser::File(FileSysType) { return 0; }
ClientApi::ClientApi() : client(0), ui(0) {}
ClientApi::~ClientApi() {}
void ClientApi::Init(Error *) {}
void ClientApi::Run(const char *, ClientUser *) {}
int ClientApi::Final(Error *) { return 0; }
void ClientApi::SetArgv(int, char *const *) {}

extern "C" {
MYSQL * __stdcall mysql_init(MYSQL *) { return 0; }
MYSQL * __stdcall mysql_real_connect(MYSQL *, const char *, const char *, const char *, const char *, unsigned int, const char *, unsigned long) { return 0; }
void __stdcall mysql_close(MYSQL *) {}
int __stdcall mysql_query(MYSQL *, const char *) { return 0; }
const char * __stdcall mysql_error(MYSQL *) { return ""; }
MYSQL_RES * __stdcall mysql_store_result(MYSQL *) { return 0; }
MYSQL_ROW __stdcall mysql_fetch_row(MYSQL_RES *) { return 0; }
void __stdcall mysql_free_result(MYSQL_RES *) {}
my_ulonglong __stdcall mysql_affected_rows(MYSQL *) { return 0; }
}
"""


def run_cmd(cmd, cwd, env):
    r = subprocess.run(cmd, cwd=str(cwd), env=env, capture_output=True, creationflags=CREATE_NO_WINDOW)
    out = (r.stdout + r.stderr).decode("mbcs", errors="replace")
    if r.returncode != 0:
        raise RuntimeError(f"Command failed ({r.returncode}):\n{' '.join(cmd)}\n{out}")
    return out


def trim_cc(buf: bytes, base_va: int, relocs: set[int] | None = None) -> bytes:
    end = len(buf)
    while end > 0 and buf[end - 1] == 0xCC:
        if relocs and any((base_va + end - 1 - k) in relocs for k in range(4)):
            break
        end -= 1
    return buf[:end]


def compare_func_strict(t_img: TargetImage, c_pe: pefile.PE, c_relocs: set[int],
                        c_va: int, c_span: int, t_va: int, t_span: int, name: str,
                        verbose: bool = False, max_diffs: int = 35):
    t_bytes = trim_cc(t_img.read_text(t_va, t_span), t_va)
    c_base = c_pe.OPTIONAL_HEADER.ImageBase
    c_tsec = [s for s in c_pe.sections if s.Name.startswith(b".text")][0]
    c_tva = c_base + c_tsec.VirtualAddress
    c_raw = c_tsec.get_data()[:c_tsec.Misc_VirtualSize]
    c_bytes = trim_cc(c_raw[c_va - c_tva : c_va - c_tva + c_span], c_va, c_relocs)

    mask = bytearray(len(c_bytes))
    for off in range(len(c_bytes)):
        if (c_va + off) in c_relocs:
            for k in range(4):
                if off + k < len(mask):
                    mask[off + k] = 1

    md = Cs(CS_ARCH_X86, CS_MODE_32)
    for ins in md.disasm(c_bytes, c_va):
        if ins.mnemonic in ("call", "jmp") and len(ins.bytes) == 5 and ins.bytes[0] in (0xE8, 0xE9):
            rel = struct.unpack_from("<i", ins.bytes, 1)[0]
            tgt = ins.address + 5 + rel
            if not (c_va <= tgt < c_va + len(c_bytes)):
                off = ins.address - c_va + 1
                mask[off:off + 4] = b"\x01\x01\x01\x01"

    min_len = min(len(t_bytes), len(c_bytes))
    diffs = [i for i in range(min_len) if mask[i] == 0 and t_bytes[i] != c_bytes[i]]
    exact = (len(t_bytes) == len(c_bytes)) and len(diffs) == 0

    if verbose and not exact:
        print(f"\n--- DIFF {name} (T={t_va:#010x} C={c_va:#010x}): T={len(t_bytes)}B C={len(c_bytes)}B d={len(c_bytes)-len(t_bytes):+d}B fixed={len(diffs)} ---")
        t_ins = list(md.disasm(t_bytes, t_va))
        c_ins = list(md.disasm(c_bytes, c_va))
        shown = 0
        for k in range(max(len(t_ins), len(c_ins))):
            ti = t_ins[k] if k < len(t_ins) else None
            ci = c_ins[k] if k < len(c_ins) else None
            same = False
            if ti and ci and len(ti.bytes) == len(ci.bytes):
                o0 = ci.address - c_va
                if o0 + len(ci.bytes) <= len(mask) and all(mask[o0 + j] or ti.bytes[j] == ci.bytes[j] for j in range(len(ci.bytes))):
                    same = True
            if not same:
                ts = f"{ti.address:#010x} {ti.bytes.hex():16s} {ti.mnemonic:7s} {ti.op_str}" if ti else "<end>"
                cs = f"{ci.address:#010x} {ci.bytes.hex():16s} {ci.mnemonic:7s} {ci.op_str}" if ci else "<end>"
                print(f"  [{k:3d}] T: {ts}\n        C: {cs}")
                shown += 1
                if shown >= max_diffs:
                    print("  ...")
                    break
    return exact, len(t_bytes), len(c_bytes), len(diffs)


def build_all(work: Path, recompile_conv_only: bool = False):
    work.mkdir(parents=True, exist_ok=True)
    env = vc71_env()
    env["TMP"] = env["TEMP"] = str(work)
    incs = [
        "/I" + str(SRC),
        "/I" + str(SRC / "parser"),
        "/I" + str(SRC / "mysql"),
        "/I" + str(VC71_ROOT / "include"),
        "/I" + str(SDK_ROOT / "include"),
    ]
    gl_common = ["/nologo", "/c", "/O2", "/Ob2", "/GF", "/MT", "/GS", "/GL", "/DWIN32", "/DNDEBUG", "/D_CONSOLE"]
    pdb = str(work / "vc70.pdb")

    run_cmd([str(CL_EXE), *gl_common, "/EHsc", *incs, f"/Fo{work / 'converter.obj'}", f"/Fd{pdb}", str(SRC / "converter.cpp")], SRC, env)
    if not recompile_conv_only or not (work / "q_import.obj").exists():
        run_cmd([str(CL_EXE), *gl_common, *incs, f"/Fo{work / 'q_import.obj'}", f"/Fd{pdb}", str(SRC / "q_import.c")], SRC, env)
    if not recompile_conv_only or not (work / "yacc_source.txt.tab.obj").exists():
        yacc_comb = work / "yacc_source.txt.tab.c"
        yacc_comb.write_text('#include "y.tab.c"\n#include "lex.yy.c"\n', encoding="utf-8")
        run_cmd([str(CL_EXE), *gl_common, *incs, f"/Fo{work / 'yacc_source.txt.tab.obj'}", f"/Fd{pdb}", str(yacc_comb)], SRC / "parser", env)

    manifest = json.loads((ROOT / "tools/data/tu_manifest.json").read_text(encoding="utf-8"))
    cpp_objs = []
    for e in manifest["tus"]:
        fl = e.get("flags", "o2_ob2_gs_ehsc_nogy")
        obj_path = BUILD / "obj" / fl / (Path(e["tu"]).with_suffix(".obj"))
        if not recompile_conv_only or not obj_path.exists():
            obj_path = conv_lane.compile_tu(SRC / e["tu"], fl)
        cpp_objs.append(str(obj_path))

    libmysql_lib = work / "libmysql.lib"
    if not recompile_conv_only or not libmysql_lib.exists():
        def_path = work / "libmysql.def"
        def_path.write_text(
            "LIBRARY LIBMYSQL.dll\nEXPORTS\n"
            "    mysql_affected_rows@4\n"
            "    mysql_close@4\n"
            "    mysql_error@4\n"
            "    mysql_fetch_row@4\n"
            "    mysql_free_result@4\n"
            "    mysql_init@4\n"
            "    mysql_query@8\n"
            "    mysql_real_connect@32\n"
            "    mysql_store_result@4\n",
            encoding="utf-8",
        )
        run_cmd([str(VC71_ROOT / "bin/lib.exe"), "/NOLOGO", "/MACHINE:X86", f"/DEF:{def_path}", f"/OUT:{libmysql_lib}"], work, env)

    out_exe = work / "converter_test.exe"
    out_map = work / "converter_test.map"
    libs = [
        f"/LIBPATH:{VC71_ROOT / 'lib'}",
        f"/LIBPATH:{VC71_ROOT / 'PlatformSDK/lib'}",
        f"/LIBPATH:{SDK_ROOT / 'lib'}",
        str(LIBS_DIR / "libclient.lib"),
        str(LIBS_DIR / "librpc.lib"),
        str(LIBS_DIR / "libsupp.lib"),
        str(libmysql_lib),
        "winmm.lib", "ws2_32.lib", "kernel32.lib", "user32.lib", "advapi32.lib", "shell32.lib",
        "libcmt.lib", "libcpmt.lib", "oldnames.lib",
    ]
    link_cmd = [
        str(LINK_EXE), "/NOLOGO", "/SUBSYSTEM:CONSOLE", "/LTCG", "/OPT:NOREF", "/FIXED:NO",
        "/BASE:0x00400000", f"/MAP:{out_map}", f"/OUT:{out_exe}",
        str(work / "converter.obj"), str(work / "q_import.obj"), str(work / "yacc_source.txt.tab.obj"),
        *cpp_objs, *libs,
    ]
    run_cmd(link_cmd, work, env)


LIBS_DIR = BUILD / "libs"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--libs", type=Path, default=BUILD / "libs", help="Folder with libclient.lib, librpc.lib, libsupp.lib (<out>/w/libs of tools/build.py)")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--fast", action="store_true", help="Only recompile converter.cpp and relink")
    ap.add_argument("--func", default=None, help="Show disassembly diff for functions matching substring")
    ap.add_argument("--max-diffs", type=int, default=35)
    ap.add_argument("--all", action="store_true")
    args = ap.parse_args()
    global LIBS_DIR
    LIBS_DIR = args.libs.resolve()

    work = BUILD / "work/ltcg_full"
    if not args.no_build:
        build_all(work, recompile_conv_only=args.fast)

    entries = parse_map(work / "converter_test.map")
    sym_map = {}
    for i, (va, sym, obj) in enumerate(entries):
        nxt = entries[i + 1][0] if i + 1 < len(entries) else va
        sym_map[sym] = (va, nxt - va, obj)

    t_img = TargetImage()
    c_pe = pefile.PE(str(work / "converter_test.exe"))
    c_relocs = get_pe_reloc_offsets(c_pe)

    # 1) converter.cpp
    ex_c = 0
    ex_cb = 0
    tot_cb = 0
    diffs = []
    for pat, t_va, t_end in CONVERTER_FUNCS:
        t_span = t_end - t_va
        matches = [s for s in sym_map if pat in s and "converter.obj" in sym_map[s][2] and sym_map[s][0] < 0x0040f500]
        if len(matches) != 1:
            print(f"[MISS ] {pat} -> {matches}")
            continue
        sym = matches[0]
        c_va, c_span, _ = sym_map[sym]
        verbose = (args.func is not None and args.func.lower() in sym.lower())
        ok, tlen, clen, ndiffs = compare_func_strict(t_img, c_pe, c_relocs, c_va, c_span, t_va, t_span, sym, verbose=verbose, max_diffs=args.max_diffs)
        tot_cb += tlen
        if ok:
            ex_c += 1
            ex_cb += tlen
            if args.all:
                print(f"[EXACT] {t_va:#010x} ({tlen:4d}B) {pat}")
        else:
            diffs.append((pat, t_va, tlen, clen, ndiffs))

    # 2) q_import + yacc/lex
    ex_l = 0
    for tu, sym, t_va, t_sz in LTCG_FUNCS:
        if sym not in sym_map:
            print(f"[MISS ] {tu} {sym}")
            continue
        c_va, c_span, _ = sym_map[sym]
        verbose = (args.func is not None and args.func.lower() in sym.lower())
        ok, tlen, clen, ndiffs = compare_func_strict(t_img, c_pe, c_relocs, c_va, c_span, t_va, t_sz, sym, verbose=verbose, max_diffs=args.max_diffs)
        if ok:
            ex_l += 1
        else:
            print(f"[DIFF ] {tu:8s} {sym:26s} {t_va:#010x} T={tlen}B C={clen}B d={clen-tlen:+d}B fixed={ndiffs}")

    if not args.func:
        print(f"\n=== converter.cpp REMAINING DIFFS ({len(diffs)}) ===")
        for pat, t_va, tlen, clen, ndiffs in diffs:
            print(f"  {t_va:#010x} T={tlen:4d}B C={clen:4d}B d={clen-tlen:+4d}B fixed={ndiffs:4d} {pat}")

    print(f"\nCONVERTER.CPP: {ex_c}/{len(CONVERTER_FUNCS)} EXACT ({ex_cb}/{tot_cb} B = {100.0*ex_cb/tot_cb:.1f}%) | C LTCG: {ex_l}/{len(LTCG_FUNCS)} EXACT | TOTAL /GL: {ex_c+ex_l}/{len(CONVERTER_FUNCS)+len(LTCG_FUNCS)} EXACT")


if __name__ == "__main__":
    main()
