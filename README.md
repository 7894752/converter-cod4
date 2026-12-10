# converter — Call of Duty 4: Modern Warfare Asset Converter (Byte-Identical Source)

Compiles with Visual C++ .NET 2003 (7.1) and Visual C++ .NET 2002 (7.0) to the exact bytes of the original `converter.exe`, with the
metadata stamp described below.

A source reconstruction of `converter.exe`, the asset converter that shipped with the Call of Duty 4: Modern Warfare mod tools. It
reads asset definition (GDF) files, keeps the converted-asset cache in a MySQL database and in Perforce, and runs the converter DLLs.
The source is written so that the original compilers reproduce the original machine code and layout.

This project is not affiliated with or endorsed by Activision, Infinity Ward, id Software, ZeniMax, Perforce, MySQL or Microsoft.
"Call of Duty" and "Quake" are trademarks of their respective owners and are used here only to describe what the code is.
No game data, no original binary and no Microsoft software is part of this repository.

## Status

- **571 of 571** application functions compile to the same bytes and relocations as the original, checked one by one: 391 of 391 in
  the 38 units compiled without `/GL`, 126 of 126 in `converter.cpp` and 54 of 54 in the two C units compiled with `/GL`.
- The Perforce client API 2004.2 with its bundled zlib 1.1.4 (92 translation units, built into `libclient.lib`, `librpc.lib` and
  `libsupp.lib`) is reconstructed as well and links into the same image.
- The program links normally. The linked image differs from the original only in the link timestamp and the debug-info GUID and age
  (25 bytes); `--stamp` copies those fields from your own copy of the original, and the result is **byte-identical** to it:
  741,376 bytes, SHA-256 `95e5c09c6f85018dfbed415995d4203f6684d9d5fa8c85a6bd8becdd5b4521e3`.
- Byte identity proves the compiled image, not the source text: where several spellings compile to the same bytes, the choice among
  them is not evidence about the original.

Details: [docs/ARTIFACTS.md](docs/ARTIFACTS.md) (spellings that look redundant but change the generated code), [docs/NAMES.md](docs/NAMES.md)
(where each recovered name comes from) and [docs/P4_RECONSTRUCTION.md](docs/P4_RECONSTRUCTION.md). `assertive.h` uses `__asm { int 3 }`
and `q_import.c` uses `rdtsc` in inline assembly because the compiler has no intrinsic for either; both are listed in
`standards_exceptions.json`. Original assertion line numbers are kept with `#line` directives, not by padding.

## Requirements

- Windows and Python 3 (standard library only for the build).
- Application: Visual C++ .NET 2003 (compiler 13.10.3077, `link.exe` 7.10.3077), flags `/O2 /Ob2 /GF /MT /GS`, C++ files with `/EHsc`;
  `converter.cpp`, `q_import.c` and `parser/yacc_source.txt.tab.c` use `/GL`. Link: `/LTCG /FIXED /DEBUG /OPT:NOREF /OPT:NOICF`.
- Perforce API and zlib: Visual C++ .NET 2002 (compiler 13.00.9466), `/MT /O2 /Gy /GF`, no `/EHsc`.
- Windows SDK headers and import libraries (`winmm.lib`, `user32.lib`, `advapi32.lib`) and `ws2_32.lib` from the February 2003
  Platform SDK.

Each location is read from an environment variable and defaults to a folder under `toolchain/`:

| Variable | Default | Content |
| --- | --- | --- |
| `CONVERTER_VC70` | `toolchain/vc70/Vc7` | VC7.0 `Vc7` folder (`bin`, `include`, `lib`) |
| `CONVERTER_VC71` | `toolchain/vc71` | VC7.1 folder (`bin`, `include`, `lib`) |
| `CONVERTER_SDK` | `toolchain/sdk` | SDK folder with `include` and `lib` |
| `CONVERTER_PSDK_LIB` | `toolchain/psdk/lib` | folder with `ws2_32.lib` |
| `CONVERTER_MYSQL_LIB` | `toolchain/libmySQL.lib` | optional original import library (see Build) |
| `CONVERTER_SHELL32_LIB` | `toolchain/shell32.lib` | optional original import library (see Build) |
| `CONVERTER_REFERENCE_EXE` | `reference/converter.exe` | your copy of the original, used only for comparison and `--stamp` |

## Build

```bat
python -I -B tools\build.py --out build\out
python -I -B tools\pe_stamp_diff.py <your copy of converter.exe> build\out\converter.exe
```

The first command compiles the Perforce libraries and the application and links `converter.exe` into the output folder (about 10
seconds; intermediate files in `<out>/w`). The second prints `differing bytes 25 outside stamp fields 0` and
`IDENTICAL (stamps only)`. `--stamp` writes the stamped copy, `--verify` runs the comparison inside `build.py`. The scripts never run
the executables they read.

The three `/GL` units embed the absolute paths of the source folder, the compiler and every header, and the code generated from them at
link time depends on those strings. The original was built in `c:\trees\cod3-pc\cod3-modtools\src\asset_manager\asset_manager` (the
path is recorded in its asserts and its debug directory), so `build.py` copies `src` to exactly that path and makes the compiler and
SDK folders visible as the junctions `C:\trees\cod3-vc7` and `C:\trees\cod3-sdk` for the duration of the build. The original compiler
and SDK paths are not recorded anywhere; these two names are fixed choices. If drive `C:` does not exist, it is mapped to a stage
folder with `subst`. An existing `C:\trees\cod3-*` entry is refused and never changed; what the build created is removed again. The
sources are copied, not reached through a junction, because the generated code differs when they are on the same volume behind one.

Two import libraries of the original build are not available, so the build produces equivalents; neither is the vendor's own, and the
resulting import tables are the ones in the original:

- `libmySQL.lib` for `LIBMYSQL.dll` (MySQL 4.0.23, whose Windows packages are no longer hosted): an original copy at
  `CONVERTER_MYSQL_LIB` is used if present, otherwise the build generates an import-by-name library with the 108 exports the program
  needs.
- `shell32.lib`: a copy of the 2002 Platform SDK file at `CONVERTER_SHELL32_LIB` is used if present, otherwise the build takes the
  VC7.1 Platform SDK file and changes the ordinal hint of `ShellExecuteA` from 152 to 262, the value of the SDK used originally.

## Binaries

This repository contains no executables. The program it rebuilds is the original `converter.exe` from the Call of Duty 4 mod tools;
if you just need the tool, use the official mod tools.

## How the match is established

Each function is compiled with the original compiler and measured flags. Its instruction bytes, relocation targets, jump tables and
C++ exception-handling contributions must agree with the original. The complete linked image is then compared byte for byte,
including headers, data, imports and padding. The per-function checks are in `tools/` and use the `pefile` and `capstone` Python
packages: `verify_all.py` compiles every unit compiled without `/GL` and compares each function with the original,
`verify_converter.py --libs <out>/w/libs` does the same for the whole-program-optimised units, and `verify_p4_libs.py --relink`
checks the Perforce library members and relinks them in place; `tools/data/` holds the inventories they read. Where several spellings
give identical bytes, the choice among them is not evidence about the original source.

## Repository layout

```
src/        the application (41 translation units), parser/ GDF parser (yacc and lex output, parse tree helpers), mysql/ and p4/
            declarations of the client library entry points used, thirdparty/p4api/ Perforce client API 2004.2 with zlib 1.1.4
tools/      build.py, pe_stamp_diff.py, paths.py, the verification scripts and data/ (their inventories)
docs/       ARTIFACTS.md, NAMES.md, P4_RECONSTRUCTION.md
COPYING     GPLv3 with id Software's additional terms
THIRD_PARTY_NOTICES.md
standards_exceptions.json   the two inline-assembly constructs and why they are needed
```

## License

GPL-3.0-or-later with the additional terms id Software applied to its Wolfenstein source releases: see [COPYING](COPYING). The original
Perforce 2004.2 API source package could not be obtained, so `src/thirdparty/p4api/` starts from Perforce's later BSD-licensed public
sources (licence text in `LICENSE.Perforce.txt`) changed back to the behaviour and layout of the 2004.2 library linked into the
original; it is not Perforce's own 2004.2 source. That code, zlib, the RSA MD4 code and the generated parser are under their own terms:
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- Reconstruction by Jane.
- Published by Rose.

Evidence and sources:

- Perforce Software: the public Perforce client API sources. Jean-loup Gailly and Mark Adler (zlib 1.1.4). RSA Data Security, Inc.
  (MD4).
- Function and variable names come from strings in the binary and the debug symbols of a later build of the same tool, wherever the
  compiled image agrees; the rest are descriptive.

## Ports

This repository is the byte-identical reference build and stays that way. Ports to x64, to modern compilers or to other
platforms are welcome as forks; the hope is that someone takes this on.
