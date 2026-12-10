# converter.exe (Call of Duty 4 Mod Tools asset converter)

Source reconstruction of `converter.exe`, the asset converter shipped with the Call of Duty 4: Modern Warfare
mod tools (741,376 bytes, SHA-256 `95e5c09c6f85018dfbed415995d4203f6684d9d5fa8c85a6bd8becdd5b4521e3`).
The tree rebuilds a binary that is identical to the shipped file except for the link timestamp and the
debug-info GUID and age (25 bytes in total).

## Layout

- `src/*.cpp`, `src/*.c`, `src/*.h`: the application, 41 translation units. It reads asset definition (GDF)
  files, keeps the converted-asset cache in a MySQL database and in Perforce, and runs the converter DLLs.
- `src/parser/`: GDF parser (yacc grammar output, lex scanner, parse tree helpers).
- `src/mysql/`: declarations for the MySQL 4.0.23 client library entry points that are used.
- `src/p4/`: declarations for the Perforce client API entry points that are used.
- `src/thirdparty/p4api/`: Perforce client API 2004.2 (protocol level 57), with the bundled zlib 1.1.4 and
  the Unicode conversion code (92 translation units, built into `libclient.lib`, `librpc.lib` and `libsupp.lib`).
- `docs/`: `NAMES.md` (where each recovered name comes from), `ARTIFACTS.md` (constructs that look odd and why
  they stay) and `P4_RECONSTRUCTION.md` (how the Perforce sources differ from the public ones).
- `tools/`: build and verification scripts (Python 3); `tools/data/` holds the per-function inventories
  (`function_inventory.json`, `tu_manifest.json`, `p4_manifest.json`) that the verification scripts read.
- `standards_exceptions.json`: the two inline-assembly constructs and why they are needed.
- `toolchain/` and `reference/`: not part of the repository; folders where the compilers and the shipped
  `converter.exe` are placed (see Build).

### About the Perforce API sources

The original Perforce 2004.2 API source package could not be obtained. `src/thirdparty/p4api/` is therefore a
reconstruction: it starts from Perforce's later BSD-licensed public sources (license text in
`LICENSE.Perforce.txt`) and was changed back to the behaviour and layout of the 2004.2 library that is linked
into the shipped `converter.exe`. It is not Perforce's own 2004.2 source. Differences from later releases are
listed in `docs/P4_RECONSTRUCTION.md`.

## Toolchains

- Application: Visual C++ .NET 2003 (VC7.1, compiler 13.10.3077), `/O2 /Ob2 /GF /MT /GS`, C++ files with
  `/EHsc`. `converter.cpp`, `q_import.c` and `parser/yacc_source.txt.tab.c` use `/GL`.
- Perforce API and zlib: Visual C++ .NET 2002 (VC7.0, compiler 13.00.9466), `/MT /O2 /Gy /GF`, no `/EHsc`.
- Linker: VC7.1 `link.exe` 7.10.3077 with `/LTCG /FIXED /DEBUG /OPT:NOREF /OPT:NOICF`.
- Windows SDK headers and import libraries (`winmm.lib`, `user32.lib`, `advapi32.lib`) and `ws2_32.lib` from the
  February 2003 Platform SDK.

The compilers and SDKs are Microsoft products and are not part of this repository. Each location is read from an
environment variable and defaults to a folder under `toolchain/`:

| Variable | Default | Content |
| --- | --- | --- |
| `CONVERTER_VC70` | `toolchain/vc70/Vc7` | VC7.0 `Vc7` folder (`bin`, `include`, `lib`) |
| `CONVERTER_VC71` | `toolchain/vc71` | VC7.1 folder (`bin`, `include`, `lib`) |
| `CONVERTER_SDK` | `toolchain/sdk` | SDK folder with `include` and `lib` |
| `CONVERTER_PSDK_LIB` | `toolchain/psdk/lib` | folder with `ws2_32.lib` |
| `CONVERTER_MYSQL_LIB` | `toolchain/libmySQL.lib` | optional original import library (see below) |
| `CONVERTER_SHELL32_LIB` | `toolchain/shell32.lib` | optional original import library (see below) |
| `CONVERTER_REFERENCE_EXE` | `reference/converter.exe` | shipped `converter.exe`, used only for comparison and `--stamp` |

## Building

```
python -I -B tools/build.py --out build/out
python -I -B tools/pe_stamp_diff.py <path to the shipped converter.exe> build/out/converter.exe
```

The first command compiles the Perforce libraries, the application and links `converter.exe` into the output
folder; it needs only the toolchain folders above. Intermediate files go to `<out>/w`. A full build takes about
10 seconds. The second command prints

```
differing bytes 25 outside stamp fields 0
IDENTICAL (stamps only)
```

when the only differing bytes are the link timestamp, the PDB GUID and the PDB age.

The three units compiled with `/GL` embed the absolute paths of the source folder, the compiler and every header, and
the code generated from them at link time depends on those strings. The original program was built in
`c:\trees\cod3-pc\cod3-modtools\src\asset_manager\asset_manager` (the path is recorded in its asserts and its
debug directory), so `build.py` compiles and links from exactly that path, once, whatever the output folder, the
checkout or the toolchain location. It copies `src` to `C:\trees\cod3-pc\...` and makes the compiler folder and the
SDK folder visible as junctions `C:\trees\cod3-vc7` and `C:\trees\cod3-sdk` for the duration of the build. The
original compiler and SDK paths are not recorded anywhere; these two names are fixed choices. If drive `C:` does not
exist, `C:` is mapped to a stage folder with `subst`. A `C:\trees\cod3-*` entry that already exists is refused and
never changed; what the build created is removed again. The sources are copied, not reached through a junction,
because the generated code differs when they are on the same volume behind one.

`--stamp` copies those
fields from the shipped file so that the output has the shipped SHA-256; `--verify` runs the comparison
inside `build.py`. The scripts never run the executables they read.

The verification scripts use the `pefile` and `capstone` Python packages. `tools/verify_all.py` compiles every
translation unit and compares each function with the shipped binary (391 of 391 functions in the 38 units compiled without `/GL`);
`tools/verify_converter.py --libs <out>/w/libs` does the same for the whole-program-optimised units (126 of 126
functions of `converter.cpp` and 54 of 54 in the C units); `tools/verify_p4_libs.py --relink` checks the library
members and relinks them in place.

## Import libraries that are generated

Two libraries that the original build linked against are not available, so the build produces equivalents:

- `libmySQL.lib`: import library for `LIBMYSQL.dll` (MySQL 4.0.23). The 4.0.23 Windows packages are no longer
  hosted. If a copy of the original `libmySQL.lib` is present at `CONVERTER_MYSQL_LIB` it is used; otherwise the
  build generates an import-by-name library with the 108 exports the program needs.
- `shell32.lib`: import library for `SHELL32.dll`. If a copy of the 2002 Platform SDK file is present at
  `CONVERTER_SHELL32_LIB` it is used; otherwise the build takes the file from the VC7.1 Platform SDK and changes
  the ordinal hint of `ShellExecuteA` from 152 to 262, the value of the SDK that was used originally.

Neither generated file is the vendor's own. The resulting import tables are the ones in the shipped binary.

## Source conventions

- Names come from the debug symbols of a later build of the same tool (see `docs/NAMES.md`); names that
  could not be recovered are chosen to fit the surrounding code.
- `assert` expansions are preceded by `#line` directives so that the line numbers stored in the binary
  are reproduced without padding the files.
- `assertive.h` uses `__asm { int 3 }` and `q_import.c` uses `rdtsc` in inline assembly because the compiler
  has no intrinsic for either. Both are listed in `standards_exceptions.json`.
- A few spellings that look redundant (unused local strings, an empty `if` branch, an unused pair of helper
  functions) change the generated code when removed. They are listed with the evidence in `docs/ARTIFACTS.md`.

## License

See `COPYING` and `THIRD_PARTY_NOTICES.md`.

## Credits

- Reconstruction by Jane.
- Published by Rose.
