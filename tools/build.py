#!/usr/bin/env python3
"""Build script for the CoD4 Mod Tools converter.exe.

Compiles the source tree into an output directory:
  1. Perforce P4API 2004.2 + bundled zlib 1.1.4 + cvtutf.c (92 TUs, VC7.0 13.00.9466)
     -> libclient.lib, librpc.lib, libsupp.lib
  2. Vendor import libraries (documented in README.md):
     - LIBMYSQL.dll (uses pinned MySQL 4.0.23 libmySQL.lib if present under
       the path in paths.py, else generates
       the 108-export MySQL 4.0.23 import-by-name library with VC6 SP5 @comp.id=(4,8447))
     - SHELL32.dll (uses pinned Aug-Nov 2002 PSDK shell32.lib if present under
       the path in paths.py, else copies VC7.1
       PlatformSDK shell32.lib [@comp.id=(25,9210)] and updates ShellExecuteA hint 152->262)
  3. 38 non-/GL app TUs (VC7.1 13.10.3077)
  4. 3 /GL (LTCG) app TUs: converter.cpp, q_import.c, parser/yacc_source.txt.tab.c (VC7.1 13.10.3077)
  5. Whole-binary VC7.1 /LTCG /FIXED /DEBUG /OPT:NOREF /OPT:NOICF link -> <out>/converter.exe

Never executes the reference or the built binaries. All subprocesses run windowless (CREATE_NO_WINDOW).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

CREATE_NO_WINDOW = 0x08000000

import paths

ROOT = paths.ROOT
SRC = ROOT / "src"
P4_SRC = SRC / "thirdparty" / "p4api"

REFERENCE_EXE = paths.REFERENCE_EXE
REFERENCE_SHA256 = "95e5c09c6f85018dfbed415995d4203f6684d9d5fa8c85a6bd8becdd5b4521e3"
PE_STAMP_DIFF = paths.PE_STAMP_DIFF

VC70_ROOT = paths.VC70_ROOT
VC71_ROOT = paths.VC71_ROOT
COD2_SDK = paths.SDK_ROOT
PSDK_FEB_LIB = paths.PSDK_LIB
PINNED_MYSQL_LIB = paths.PINNED_MYSQL_LIB
PINNED_SHELL32_LIB = paths.PINNED_SHELL32_LIB

PDBALTPATH = r"c:\trees\cod3-pc\cod3-modtools\src\asset_manager\asset_manager\ConverterRelease\converter.pdb"

# Perforce P4API 2004.2 + zlib 1.1.4 + cvtutf.c (92 TUs, VC7.0 13.00.9466)
P4_INC_SUBDIRS = ["client", "diff", "i18n", "msgs", "net", "rpc", "support", "sys", "zlib"]
P4_BASE_FLAGS = ["/MT", "/O2", "/Gy", "/GF"]
P4_BASE_DEFINES = [
    "/DOS_NT", "/DOS_NTX86", "/DCASE_INSENSITIVE", "/DUSE_CRLF",
    "/DNDEBUG", "/DWIN32_LEAN_AND_MEAN",
]
P4_LIB_MEMBERS = {
    "libclient": [
        "client/clientapi.cpp", "client/clientuser.cpp", "client/client.cpp",
        "client/clientenv.cpp", "client/clienti18n.cpp", "client/clientservice.cpp",
        "client/clientmerge.cpp", "client/clientmerge2.cpp", "client/clientmerge3.cpp",
    ],
    "librpc": [
        "rpc/rpc.cpp", "rpc/rpcbuffer.cpp", "rpc/rpcdispatch.cpp",
        "rpc/rpcservice.cpp", "rpc/rpctrans.cpp",
        "net/netbuffer.cpp", "net/netconnect.cpp", "net/netstd.cpp", "net/nettcp.cpp",
    ],
    "libsupp": [
        "diff/diff.cpp", "diff/diffan.cpp", "diff/diffflags.cpp",
        "diff/diffmulti.cpp", "diff/diffsp.cpp", "diff/diffsr.cpp",
        "i18n/basecvt.cpp", "i18n/charcvt.cpp", "i18n/charman.cpp",
        "i18n/cvtutf.c", "i18n/jptables.cpp", "i18n/transdict.cpp", "i18n/validate.cpp",
        "msgs/msgclient.cpp", "msgs/msgos.cpp", "msgs/msgrpc.cpp",
        "msgs/msgsupp.cpp", "msgs/p4tagl.cpp", "msgs/p4tags.cpp",
        "support/datetime.cpp", "support/debug.cpp", "support/error.cpp",
        "support/errormsh.cpp", "support/errorsys.cpp", "support/handler.cpp",
        "support/mangle.cpp", "support/md5.cpp", "support/strarray.cpp",
        "support/strbuf.cpp", "support/strdict.cpp", "support/strops.cpp",
        "support/strtable.cpp", "support/ticket.cpp", "support/vararray.cpp",
        "sys/applefork.cpp", "sys/echoctl.cpp", "sys/enviro.cpp",
        "sys/errorlog.cpp", "sys/filecheck.cpp", "sys/filedirs.cpp",
        "sys/filegen.cpp", "sys/fileio.cpp", "sys/fileioapp.cpp",
        "sys/fileiobuf.cpp", "sys/fileiont.cpp", "sys/fileiouni.cpp",
        "sys/fileiozip.cpp", "sys/filemkdir.cpp", "sys/filesys.cpp",
        "sys/filetmp.cpp", "sys/hostenv.cpp", "sys/lockfile.cpp",
        "sys/nterror.cpp", "sys/ntmangle.cpp", "sys/pathmac.cpp",
        "sys/pathnt.cpp", "sys/pathsys.cpp", "sys/pathunix.cpp",
        "sys/pathvms.cpp", "sys/readfile.cpp", "sys/runcmd.cpp", "sys/signaler.cpp",
        "zlib/adler32.c", "zlib/crc32.c", "zlib/deflate.c", "zlib/gzip.cpp",
        "zlib/infblock.c", "zlib/infcodes.c", "zlib/inffast.c", "zlib/inflate.c",
        "zlib/inftrees.c", "zlib/infutil.c", "zlib/trees.c", "zlib/zutil.c",
    ],
}

# Link order of the 41 application TUs (38 non-/GL + 3 /GL)
# Each entry: (rel_source_path, obj_name, is_c, is_gl)
APP_TUS = [
    ("assertive.cpp", "assertive.obj", True, False),
    ("NullVariable.cpp", "NullVariable.obj", False, False),
    ("converter.cpp", "converter.obj", False, True),
    ("Object.cpp", "Object.obj", False, False),
    ("md4.cpp", "md4.obj", False, False),
    ("ObjectInfo.cpp", "ObjectInfo.obj", False, False),
    ("OpConditional.cpp", "OpConditional.obj", False, False),
    ("OpEquality.cpp", "OpEquality.obj", False, False),
    ("OpInequality.cpp", "OpInequality.obj", False, False),
    ("OpLogicalAnd.cpp", "OpLogicalAnd.obj", False, False),
    ("OpLogicalOr.cpp", "OpLogicalOr.obj", False, False),
    ("parser.cpp", "parser.obj", False, False),
    ("parser/parsetree.c", "parsetree.obj", False, False),
    ("q_import.c", "q_import.obj", True, True),
    ("server.cpp", "server.obj", False, False),
    ("Type.cpp", "Type.obj", False, False),
    ("TypeColor.cpp", "TypeColor.obj", False, False),
    ("TypeData.cpp", "TypeData.obj", False, False),
    ("TypeEnum.cpp", "TypeEnum.obj", False, False),
    ("TypeFloat.cpp", "TypeFloat.obj", False, False),
    ("TypeInteger.cpp", "TypeInteger.obj", False, False),
    ("TypeMap.cpp", "TypeMap.obj", False, False),
    ("TypeRef.cpp", "TypeRef.obj", False, False),
    ("TypeString.cpp", "TypeString.obj", False, False),
    ("TypeStruct.cpp", "TypeStruct.obj", False, False),
    ("TypeVoid.cpp", "TypeVoid.obj", False, False),
    ("utils.cpp", "utils.obj", False, False),
    ("Value.cpp", "Value.obj", False, False),
    ("ValueColor.cpp", "ValueColor.obj", False, False),
    ("ValueData.cpp", "ValueData.obj", False, False),
    ("ValueEnum.cpp", "ValueEnum.obj", False, False),
    ("ValueFloat.cpp", "ValueFloat.obj", False, False),
    ("ValueInteger.cpp", "ValueInteger.obj", False, False),
    ("ValueMap.cpp", "ValueMap.obj", False, False),
    ("ValueScope.cpp", "ValueScope.obj", False, False),
    ("ValueString.cpp", "ValueString.obj", False, False),
    ("ValueStruct.cpp", "ValueStruct.obj", False, False),
    ("Variable.cpp", "Variable.obj", False, False),
    ("VariableDataname.cpp", "VariableDataname.obj", False, False),
    ("VariableRef.cpp", "VariableRef.obj", False, False),
    ("parser/yacc_source.txt.tab.c", "yacc_source.txt.tab.obj", True, True),
]

# MySQL 4.0.23 LIBMYSQL.dll 108-export list (stdcall arities for the 9 imported symbols)
MYSQL_EXPORTS = [
    ("_dig_vec", 0), ("bmove_upp", 0), ("delete_dynamic", 0), ("free_defaults", 0),
    ("getopt_compare_strings", 0), ("getopt_ull_limit_value", 0), ("handle_options", 0),
    ("init_dynamic_array", 0), ("insert_dynamic", 0), ("int2str", 0), ("is_prefix", 0),
    ("list_add", 0), ("list_delete", 0), ("load_defaults", 0), ("my_casecmp", 0),
    ("my_end", 0), ("my_getopt_print_errors", 0), ("my_init", 0), ("my_malloc", 0),
    ("my_memdup", 0), ("my_no_flags_free", 0), ("my_path", 0), ("my_print_help", 0),
    ("my_print_variables", 0), ("my_realloc", 0), ("my_strdup", 0), ("myodbc_remove_escape", 0),
    ("mysql_add_slave", 0), ("mysql_affected_rows", 1), ("mysql_change_user", 0),
    ("mysql_character_set_name", 0), ("mysql_close", 1), ("mysql_data_seek", 0),
    ("mysql_debug", 0), ("mysql_disable_reads_from_master", 0), ("mysql_disable_rpl_parse", 0),
    ("mysql_dump_debug_info", 0), ("mysql_enable_reads_from_master", 0),
    ("mysql_enable_rpl_parse", 0), ("mysql_eof", 0), ("mysql_errno", 0),
    ("mysql_error", 1), ("mysql_escape_string", 0), ("mysql_fetch_field", 0),
    ("mysql_fetch_field_direct", 0), ("mysql_fetch_fields", 0), ("mysql_fetch_lengths", 0),
    ("mysql_fetch_row", 1), ("mysql_field_count", 0), ("mysql_field_seek", 0),
    ("mysql_field_tell", 0), ("mysql_free_result", 1), ("mysql_get_client_info", 0),
    ("mysql_get_client_version", 0), ("mysql_get_host_info", 0), ("mysql_get_parameters", 0),
    ("mysql_get_proto_info", 0), ("mysql_get_server_info", 0), ("mysql_hex_string", 0),
    ("mysql_info", 0), ("mysql_init", 1), ("mysql_insert_id", 0), ("mysql_kill", 0),
    ("mysql_list_dbs", 0), ("mysql_list_fields", 0), ("mysql_list_processes", 0),
    ("mysql_list_tables", 0), ("mysql_master_query", 0), ("mysql_master_send_query", 0),
    ("mysql_num_fields", 0), ("mysql_num_rows", 0), ("mysql_odbc_escape_string", 0),
    ("mysql_options", 0), ("mysql_ping", 0), ("mysql_query", 2),
    ("mysql_read_query_result", 0), ("mysql_reads_from_master_enabled", 0),
    ("mysql_real_connect", 8), ("mysql_real_escape_string", 0), ("mysql_real_query", 0),
    ("mysql_refresh", 0), ("mysql_row_seek", 0), ("mysql_row_tell", 0),
    ("mysql_rpl_parse_enabled", 0), ("mysql_rpl_probe", 0), ("mysql_rpl_query_type", 0),
    ("mysql_select_db", 0), ("mysql_send_query", 0), ("mysql_set_master", 0),
    ("mysql_shutdown", 0), ("mysql_slave_query", 0), ("mysql_slave_send_query", 0),
    ("mysql_ssl_set", 0), ("mysql_stat", 0), ("mysql_store_result", 1),
    ("mysql_thread_end", 0), ("mysql_thread_id", 0), ("mysql_thread_init", 0),
    ("mysql_thread_safe", 0), ("mysql_use_result", 0), ("set_dynamic", 0),
    ("strcend", 0), ("strdup_root", 0), ("strfill", 0), ("strinstr", 0),
    ("strmake", 0), ("strmov", 0), ("strxmov", 0),
]


GL_OBJECT_NAMES = {"converter.obj", "q_import.obj", "yacc_source.txt.tab.obj"}


def run_cmd(cmd, cwd, env):
    r = subprocess.run(cmd, cwd=str(cwd), env=env, capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    if r.returncode != 0:
        raise RuntimeError(f"Command failed ({r.returncode}):\n  {' '.join(cmd)}\n{r.stdout}\n{r.stderr}")
    return r


def make_vc70_env(tmp_dir: Path):
    env = os.environ.copy()
    for k in ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "LIB", "LIBPATH"):
        env.pop(k, None)
    env["INCLUDE"] = f"{VC70_ROOT / 'include'};{VC70_ROOT / 'PlatformSDK' / 'Include'}"
    env["LIB"] = f"{VC70_ROOT / 'lib'};{VC70_ROOT / 'PlatformSDK' / 'Lib'}"
    env["PATH"] = f"{VC70_ROOT / 'bin'};{VC70_ROOT.parent / 'Common7' / 'IDE'};{env.get('PATH', '')}"
    env["TMP"] = env["TEMP"] = str(tmp_dir)
    return env


def make_vc71_env(tmp_dir: Path):
    env = os.environ.copy()
    for k in ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "LIB", "LIBPATH"):
        env.pop(k, None)
    env["PATH"] = f"{VC71_ROOT / 'bin'};{env.get('PATH', '')}"
    env["TMP"] = env["TEMP"] = str(tmp_dir)
    return env


def build_p4_libs(src_dir: Path, release_dir: Path, jobs: int) -> dict[str, Path]:
    """Compiles the Perforce API and zlib in `src_dir` (the original source path, see BuildMounts) with relative paths,
    puts the objects under release_dir/p4_objs and the libraries under release_dir/libs."""
    p4_obj_root = release_dir / "p4_objs"
    lib_dir = release_dir / "libs"
    p4_obj_root.mkdir(parents=True, exist_ok=True)
    lib_dir.mkdir(parents=True, exist_ok=True)

    env = make_vc70_env(release_dir)
    cl70 = str(VC70_ROOT / "bin" / "cl.exe")
    lib70 = str(VC70_ROOT / "bin" / "lib.exe")
    p4_dir = src_dir / "thirdparty" / "p4api"
    inc_flags = [f"/I{d}" for d in P4_INC_SUBDIRS]

    all_tus = [rel for name in ("libclient", "librpc", "libsupp") for rel in P4_LIB_MEMBERS[name]]

    def obj_name(rel: str) -> str:
        return str(Path("../../ConverterRelease/p4_objs") / Path(rel).with_suffix(".obj"))

    def compile_one(rel: str):
        obj = p4_obj_root / Path(rel).with_suffix(".obj")
        obj.parent.mkdir(parents=True, exist_ok=True)
        cmd = [cl70, "/nologo", "/c", *P4_BASE_FLAGS, *P4_BASE_DEFINES, *inc_flags, f"/Fo{obj_name(rel)}", rel]
        run_cmd(cmd, p4_dir, env)
        return rel, obj

    with ThreadPoolExecutor(max_workers=jobs) as ex:
        list(ex.map(compile_one, all_tus))

    libs = {}
    for lib_name in ("libclient", "librpc", "libsupp"):
        lib_path = lib_dir / f"{lib_name}.lib"
        objs = [str(Path("p4_objs") / Path(rel).with_suffix(".obj")) for rel in P4_LIB_MEMBERS[lib_name]]
        run_cmd([lib70, "/nologo", f"/OUT:libs\\{lib_name}.lib", *objs], release_dir, env)
        libs[lib_name] = lib_path
    print(f"[P4  ] Built 92/92 TUs (VC7.0 13.00.9466) -> libclient.lib, librpc.lib, libsupp.lib")
    return libs


def _stamp_archive_comp_id(lib_path: Path, prod_id: int, build_id: int) -> int:
    """Update @comp.id symbol values in COFF object members of a .lib archive."""
    buf = bytearray(lib_path.read_bytes())
    if buf[:8] != b"!<arch>\n":
        raise RuntimeError(f"Not a COFF archive: {lib_path}")
    comp_val = (prod_id << 16) | build_id
    pos = 8
    patched = 0
    while pos + 60 <= len(buf):
        hdr = bytes(buf[pos : pos + 60])
        name = hdr[:16].decode("ascii", errors="replace").strip()
        size = int(hdr[48:58].decode("ascii").strip())
        body_off = pos + 60
        if name not in ("/", "//") and size >= 20:
            sig1, sig2 = struct.unpack_from("<HH", buf, body_off)
            if not (sig1 == 0 and sig2 == 0xFFFF):
                sym_off, num_syms = struct.unpack_from("<II", buf, body_off + 8)
                if sym_off and num_syms and sym_off + num_syms * 18 <= size:
                    i = 0
                    while i < num_syms:
                        e = body_off + sym_off + i * 18
                        aux = buf[e + 17]
                        if buf[e : e + 8] == b"@comp.id":
                            struct.pack_into("<I", buf, e + 8, comp_val)
                            patched += 1
                        i += 1 + aux
        pos = body_off + size + (size & 1)
    lib_path.write_bytes(bytes(buf))
    return patched


def build_mysql_import_lib(out_dir: Path) -> Path:
    if PINNED_MYSQL_LIB.exists():
        print(f"[SQL ] Using pinned {PINNED_MYSQL_LIB}")
        return PINNED_MYSQL_LIB

    lib_dir = out_dir / "libs"
    lib_dir.mkdir(parents=True, exist_ok=True)
    env = make_vc71_env(out_dir)

    stub_c = lib_dir / "libmysql_stub.c"
    def_f = lib_dir / "libmysql.def"
    stub_obj = lib_dir / "libmysql_stub.obj"
    out_lib = lib_dir / "libmysql.lib"

    c_lines = []
    def_lines = ["LIBRARY LIBMYSQL.dll", "EXPORTS"]
    for name, n_args in MYSQL_EXPORTS:
        params = ", ".join(f"int a{i}" for i in range(n_args)) if n_args else "void"
        c_lines.append(f"__declspec(dllexport) int __stdcall {name}({params}) {{ return 0; }}")
        def_lines.append(f"    {name}")
    stub_c.write_text("\n".join(c_lines) + "\n", encoding="utf-8")
    def_f.write_text("\n".join(def_lines) + "\n", encoding="utf-8")

    run_cmd([str(VC71_ROOT / "bin" / "cl.exe"), "/nologo", "/c", "/TC", "/Zl", f"/Fo{stub_obj.name}", stub_c.name], lib_dir, env)
    run_cmd([str(VC71_ROOT / "bin" / "lib.exe"), "/nologo", "/MACHINE:X86", f"/DEF:{def_f.name}", stub_obj.name, f"/OUT:{out_lib.name}"], lib_dir, env)
    patched = _stamp_archive_comp_id(out_lib, prod_id=4, build_id=8447)
    if patched == 0:
        raise RuntimeError(f"Failed to stamp @comp.id in {out_lib}")
    print(f"[SQL ] Generated 108-export MySQL 4.0.23 import lib ({patched} @comp.id -> (4, 8447)): {out_lib}")
    return out_lib


def build_shell32_import_lib(out_dir: Path) -> Path:
    if PINNED_SHELL32_LIB.exists():
        print(f"[SH32] Using pinned {PINNED_SHELL32_LIB}")
        return PINNED_SHELL32_LIB

    src_lib = VC71_ROOT / "PlatformSDK" / "lib" / "shell32.lib"
    lib_dir = out_dir / "libs"
    lib_dir.mkdir(parents=True, exist_ok=True)
    out_lib = lib_dir / "shell32.lib"
    buf = bytearray(src_lib.read_bytes())
    if buf[:8] != b"!<arch>\n":
        raise RuntimeError(f"Not a COFF archive: {src_lib}")
    pos = 8
    patched = 0
    needle = b"_ShellExecuteA@24\x00SHELL32.dll\x00"
    while pos + 60 <= len(buf):
        hdr = bytes(buf[pos : pos + 60])
        size = int(hdr[48:58].decode("ascii").strip())
        body_off = pos + 60
        if size >= 20 + len(needle):
            sig1, sig2 = struct.unpack_from("<HH", buf, body_off)
            if sig1 == 0 and sig2 == 0xFFFF and buf[body_off + 20 : body_off + 20 + len(needle)] == needle:
                struct.pack_into("<H", buf, body_off + 16, 262)
                patched += 1
        pos = body_off + size + (size & 1)
    if patched != 1:
        raise RuntimeError(f"Expected 1 _ShellExecuteA@24 import member in {src_lib}, found {patched}")
    out_lib.write_bytes(bytes(buf))
    print(f"[SH32] Prepared shell32.lib (VC7.1 PSDK @comp.id=(25, 9210), ShellExecuteA hint 152->262): {out_lib}")
    return out_lib


# The three /GL objects embed the absolute paths of the source folder, of the compiler and of every header, and the
# code generated from them at link time depends on those strings (through heap layout in the code generator). The
# original program was compiled in the folder below, so the sources are compiled from exactly that path. The compiler
# and SDK paths of the original machine are not recorded anywhere; they are placed at the fixed folders below, which
# also makes the result independent of where the toolchain is installed on the machine that builds.
ORIGINAL_SOURCE_DIR = "c:\\trees\\cod3-pc\\cod3-modtools\\src\\asset_manager\\asset_manager"
MOUNT_DIR = "C:\\trees"
MOUNT_SOURCE = "cod3-pc"
MOUNT_COMPILER = "cod3-vc7"
MOUNT_SDK = "cod3-sdk"


def _remove_copy(path: Path):
    """Deletes the real source copy made by BuildMounts; refuses to touch anything that contains a reparse point."""
    for dirpath, dirnames, filenames in os.walk(path):
        for name in dirnames + filenames:
            if os.lstat(os.path.join(dirpath, name)).st_file_attributes & 0x400:  # FILE_ATTRIBUTE_REPARSE_POINT
                raise OSError(f"{dirpath}\\{name} is a reparse point; not deleting {path}")
    shutil.rmtree(path)


class BuildMounts:
    """Makes the staged sources, the VC7.1 folder and the SDK folder appear at fixed paths for the duration of the build.

    If drive C: exists, the sources are copied to C:\\trees\\cod3-pc and junctions C:\\trees\\<name> are created for the
    compiler and the SDK (and C:\\trees itself if it is missing); if the drive letter is free it is mapped to the stage
    with SUBST. An existing path that does not already point at
    the right folder is refused and never changed. Only what this object created is removed again; removing a junction
    never touches the folder it points to."""

    def __init__(self, stage: Path, compiler: Path, sdk: Path):
        self.stage = stage
        self.targets = {MOUNT_SOURCE: stage / "trees" / MOUNT_SOURCE, MOUNT_COMPILER: compiler, MOUNT_SDK: sdk}
        self.undo = []

    def _junction(self, link: Path, target: Path):
        r = subprocess.run(["cmd", "/c", "mklink", "/J", str(link), str(target)], capture_output=True, text=True,
                           creationflags=CREATE_NO_WINDOW)
        if r.returncode != 0:
            self.__exit__(None, None, None)
            sys.exit(f"cannot create junction {link}: {(r.stdout + r.stderr).strip()}")
        self.undo.append(lambda: os.rmdir(link))

    def _refuse(self, link: Path):
        self.__exit__(None, None, None)
        sys.exit(f"{link} already exists and is not the folder this build needs; remove it or build later")

    def __enter__(self):
        if Path("C:\\").exists():
            trees = Path(MOUNT_DIR)
            if not trees.exists():
                try:
                    os.mkdir(trees)
                except OSError as e:
                    sys.exit(f"cannot create {trees}: {e}")
                self.undo.append(lambda: os.rmdir(trees))
            for name, target in self.targets.items():
                link = trees / name
                if name == MOUNT_SOURCE:
                    # a real copy, not a junction: the code generated from the /GL objects differs when the sources
                    # are reached through a junction that points to the same volume
                    if link.exists():
                        self._refuse(link)
                    shutil.copytree(SRC, link / "cod3-modtools" / "src" / "asset_manager" / "asset_manager")
                    self.undo.append(lambda link=link: _remove_copy(link))
                elif link.exists():
                    if not os.path.samefile(link, target):
                        self._refuse(link)
                else:
                    self._junction(link, target)
        else:
            folder = self.stage / "trees"
            for name, target in self.targets.items():
                if name != MOUNT_SOURCE:
                    self._junction(folder / name, target)
            r = subprocess.run(["subst", "C:", str(self.stage)], capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
            if r.returncode != 0:
                self.__exit__(None, None, None)
                sys.exit(f"cannot map drive C: to the build stage: {(r.stdout + r.stderr).strip()}")
            self.undo.append(lambda: subprocess.run(["subst", "C:", "/D"], creationflags=CREATE_NO_WINDOW))
        return self

    def __exit__(self, *exc):
        while self.undo:
            try:
                self.undo.pop()()
            except OSError:
                pass
        return False

    @property
    def source(self) -> Path:
        return Path(ORIGINAL_SOURCE_DIR)

    @property
    def compiler(self) -> Path:
        return Path(MOUNT_DIR) / MOUNT_COMPILER

    @property
    def sdk(self) -> Path:
        return Path(MOUNT_DIR) / MOUNT_SDK


def stage_sources(out_dir: Path) -> Path:
    """Copy src/ to <out>/tree/trees/cod3-pc/cod3-modtools/src/asset_manager/asset_manager and return <out>/tree."""
    tree = out_dir / "tree"
    for name in (MOUNT_COMPILER, MOUNT_SDK):  # leftover junctions of an interrupted build: unlink, never traverse
        try:
            os.rmdir(tree / "trees" / name)
        except OSError:
            pass
    if tree.exists():
        shutil.rmtree(tree)
    shutil.copytree(SRC, tree.joinpath("trees", MOUNT_SOURCE, "cod3-modtools", "src", "asset_manager", "asset_manager"))
    return tree


def compile_app(jobs: int, src_dir: Path, vc71: Path, sdk: Path) -> list[Path]:
    """Compiles all application TUs in `src_dir` (the original source path) with the compiler at `vc71`. The objects are
    written to a ConverterRelease folder next to the sources, as the original project did."""
    release_dir = src_dir / "ConverterRelease"
    release_dir.mkdir(exist_ok=True)

    env = os.environ.copy()
    for k in ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "LIB", "LIBPATH"):
        env.pop(k, None)
    env["PATH"] = f"{vc71 / 'bin'};{env.get('PATH', '')}"
    env["TMP"] = env["TEMP"] = str(release_dir)
    env["INCLUDE"] = f"{vc71 / 'include'};{sdk / 'include'}"
    cl71 = str(vc71 / "bin" / "cl.exe")
    base = ["/nologo", "/c", "/O2", "/Ob2", "/GF", "/MT", "/GS", "/DWIN32", "/DNDEBUG", "/D_CONSOLE"]

    def compile_one(spec):
        rel, objn, is_c, is_gl = spec
        flags = list(base) + (["/GL"] if is_gl else [])
        flags += ["/TC"] if is_c else ["/TP", "/EHsc"]
        if "yacc" in rel:
            cwd = src_dir / "parser"
            flags += ["/I..", "/I.", "/I../mysql", "/Fo../ConverterRelease/", Path(rel).name]
        else:
            cwd = src_dir
            # The original project passed converter.cpp and q_import.c as ".\<file>" and the other C++ files by their full
            # path; the __FILE__ strings of their asserts show both forms.
            if rel in ("converter.cpp", "q_import.c"):
                name = ".\\" + rel
            elif rel.endswith(".cpp"):
                name = "C" + ORIGINAL_SOURCE_DIR[1:] + "\\" + rel
            else:
                name = rel
            flags += ["/I.", "/Iparser", "/Imysql", "/FoConverterRelease/", name]
        run_cmd([cl71, *flags], cwd, env)
        return release_dir / objn

    with ThreadPoolExecutor(max_workers=jobs) as ex:
        objs = list(ex.map(compile_one, APP_TUS))
    print(f"[APP ] Compiled 41/41 TUs cleanly (38 non-/GL + 3 /GL, VC7.1 13.10.3077)")
    return objs


def stamp_pe_from_reference(exe_path: Path, reference_path: Path):
    """Apply post-link PE timestamp, DebugDir timestamp, RSDS GUID/Age, and PE checksum from the reference executable."""
    import pefile
    orig = reference_path.read_bytes()
    buf = bytearray(exe_path.read_bytes())

    pe_o = pefile.PE(data=orig, fast_load=True)
    pe_u = pefile.PE(data=bytes(buf), fast_load=True)
    e_o = pe_o.DOS_HEADER.e_lfanew
    e_u = pe_u.DOS_HEADER.e_lfanew
    # COFF TimeDateStamp
    buf[e_u + 8 : e_u + 12] = orig[e_o + 8 : e_o + 12]
    # Debug directory TimeDateStamp + RSDS GUID/Age (at identical VA in .rdata)
    r_o = pe_o.sections[1]
    r_u = pe_u.sections[1]
    for dd in (pe_u.OPTIONAL_HEADER.DATA_DIRECTORY[6],):
        if dd.VirtualAddress:
            off_u = r_u.PointerToRawData + (dd.VirtualAddress - r_u.VirtualAddress)
            off_o = r_o.PointerToRawData + (pe_o.OPTIONAL_HEADER.DATA_DIRECTORY[6].VirtualAddress - r_o.VirtualAddress)
            buf[off_u + 4 : off_u + 8] = orig[off_o + 4 : off_o + 8]
    rsds_o = orig.find(b"RSDS", r_o.PointerToRawData, r_o.PointerToRawData + r_o.SizeOfRawData)
    rsds_u = buf.find(b"RSDS", r_u.PointerToRawData, r_u.PointerToRawData + r_u.SizeOfRawData)
    if rsds_o != -1 and rsds_u != -1:
        buf[rsds_u + 4 : rsds_u + 24] = orig[rsds_o + 4 : rsds_o + 24]
    # Recompute PE CheckSum only if the reference carries a non-zero CheckSum
    chk_off = e_u + 24 + 64
    buf[chk_off : chk_off + 4] = b"\x00\x00\x00\x00"
    if struct.unpack_from("<I", orig, e_o + 24 + 64)[0] != 0:
        csum = 0
        for i in range(0, len(buf), 2):
            w = buf[i] | ((buf[i + 1] if i + 1 < len(buf) else 0) << 8)
            csum += w
            csum = (csum & 0xFFFF) + (csum >> 16)
        csum = (csum & 0xFFFF) + (csum >> 16) + len(buf)
        struct.pack_into("<I", buf, chk_off, csum & 0xFFFFFFFF)
    exe_path.write_bytes(bytes(buf))


def link_exe(out_dir: Path, app_objs: list[Path], p4_libs: dict[str, Path], mysql_lib: Path, shell32_lib: Path, ws2_lib: Path) -> Path:
    env = make_vc71_env(out_dir)
    out_exe = out_dir / "converter.exe"
    out_map = out_dir / "converter.map"
    out_pdb = out_dir / "converter.pdb"

    libs = [
        COD2_SDK / "lib" / "winmm.lib",
        mysql_lib,
        p4_libs["libclient"],
        p4_libs["librpc"],
        p4_libs["libsupp"],
        ws2_lib,
        VC71_ROOT / "lib" / "kernel32.lib",
        COD2_SDK / "lib" / "user32.lib",
        COD2_SDK / "lib" / "advapi32.lib",
        shell32_lib,
        VC71_ROOT / "lib" / "libcmt.lib",
        VC71_ROOT / "lib" / "oldnames.lib",
        VC71_ROOT / "lib" / "libcpmt.lib",
    ]
    def local(p: Path) -> str:
        try:
            return str(p.relative_to(out_dir))
        except ValueError:
            return str(p)

    cmd = [
        str(VC71_ROOT / "bin" / "link.exe"),
        "/nologo", "/SUBSYSTEM:CONSOLE", "/INCREMENTAL:NO",
        "/FIXED", "/LTCG", "/DEBUG", "/OPT:NOREF", "/OPT:NOICF", "/NODEFAULTLIB",
        f"/PDBALTPATH:{PDBALTPATH}",
        f"/OUT:{local(out_exe)}", f"/MAP:{local(out_map)}", f"/PDB:{local(out_pdb)}",
        *(local(o) for o in app_objs),
        *(local(l) for l in libs),
    ]
    run_cmd(cmd, out_dir, env)
    print(f"[LINK] Linked {out_exe} ({out_exe.stat().st_size:,} B)")
    return out_exe


def verify_output(exe_path: Path):
    sha = hashlib.sha256(exe_path.read_bytes()).hexdigest()
    print(f"[SHA ] {sha} (reference={REFERENCE_SHA256}, match={sha == REFERENCE_SHA256})")
    if PE_STAMP_DIFF.exists() and REFERENCE_EXE.exists():
        r = subprocess.run([sys.executable, str(PE_STAMP_DIFF), str(REFERENCE_EXE), str(exe_path)],
                           capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
        for line in r.stdout.splitlines():
            print(f"[DIFF] {line}")
        return (r.returncode == 0) and ("IDENTICAL" in r.stdout) and ("NOT IDENTICAL" not in r.stdout)
    return sha == REFERENCE_SHA256


def check_toolchain():
    """Stops with a readable message when a toolchain folder that the build needs is missing."""
    required = [
        ("CONVERTER_VC70", VC70_ROOT / "bin" / "cl.exe"),
        ("CONVERTER_VC71", VC71_ROOT / "bin" / "cl.exe"),
        ("CONVERTER_VC71", VC71_ROOT / "bin" / "link.exe"),
        ("CONVERTER_SDK", COD2_SDK / "lib" / "winmm.lib"),
        ("CONVERTER_PSDK_LIB", PSDK_FEB_LIB / "ws2_32.lib"),
    ]
    missing = [(var, p) for var, p in required if not p.exists()]
    for var, p in missing:
        print(f"missing: {p}  (set {var} or see README.md, Build)", file=sys.stderr)
    if missing:
        sys.exit(2)


def main():
    ap = argparse.ArgumentParser(description="Clean build for CoD4 converter.exe")
    ap.add_argument("--out", type=Path, default=ROOT / "build" / "out", help="Output directory")
    ap.add_argument("--clean", action="store_true", help="Wipe --out before building")
    ap.add_argument("--stamp", action="store_true", help="Copy the link timestamp, PDB GUID and age from the reference executable")
    ap.add_argument("--verify", action="store_true", help="Compare with the reference executable (tools/pe_stamp_diff.py) and print its SHA-256")
    ap.add_argument("--jobs", type=int, default=4, help="Parallel compile workers")
    args = ap.parse_args()
    check_toolchain()

    out_dir = args.out.resolve()
    if args.clean and out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    work_dir = out_dir / "w"
    work_dir.mkdir(exist_ok=True)

    # Everything is compiled and linked inside a tree that is mounted at fixed paths (see BuildMounts), with the
    # objects and libraries next to the sources as in the original project, so that no path of the machine that
    # builds (output folder, checkout, toolchain location) reaches the tools: the generated code depends on the
    # lengths of those paths.
    global VC71_ROOT, COD2_SDK
    stage = stage_sources(work_dir)
    real_vc71, real_sdk = VC71_ROOT, COD2_SDK
    with BuildMounts(stage, real_vc71, real_sdk) as mounts:
        VC71_ROOT, COD2_SDK = mounts.compiler, mounts.sdk
        try:
            release = mounts.source / "ConverterRelease"
            release.mkdir(exist_ok=True)

            def into_release(lib: Path) -> Path:
                if release in lib.parents:
                    return lib
                shutil.copyfile(lib, release / lib.name)
                return release / lib.name

            p4_libs = build_p4_libs(mounts.source, release, args.jobs)
            mysql_lib = into_release(build_mysql_import_lib(release))
            shell32_lib = into_release(build_shell32_import_lib(release))
            app_objs = compile_app(args.jobs, mounts.source, VC71_ROOT, COD2_SDK)
            exe_path = link_exe(release, app_objs, p4_libs, mysql_lib, shell32_lib, into_release(PSDK_FEB_LIB / "ws2_32.lib"))
        finally:
            VC71_ROOT, COD2_SDK = real_vc71, real_sdk
        for obj in app_objs:
            sub = "gl_objs" if obj.name in GL_OBJECT_NAMES else "app_objs"
            (work_dir / sub).mkdir(exist_ok=True)
            shutil.copyfile(obj, work_dir / sub / obj.name)
        shutil.copytree(release / "libs", work_dir / "libs", dirs_exist_ok=True)
        for name in ("converter.exe", "converter.map", "converter.pdb"):
            shutil.copyfile(release / name, work_dir / name)
        exe_path = work_dir / "converter.exe"
    shutil.rmtree(stage)

    if args.stamp:
        stamp_pe_from_reference(exe_path, REFERENCE_EXE)
        print(f"[STMP] Applied post-link PE/debug stamps")

    final_exe = out_dir / "converter.exe"
    shutil.copyfile(exe_path, final_exe)
    exe_path = final_exe
    print(f"[OUT ] {final_exe}")

    if args.verify:
        ok = verify_output(exe_path)
        sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
