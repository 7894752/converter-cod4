"""Locations used by the build and verification scripts.

Each location can be set with the environment variable named next to it. When the variable is not set, the
location is looked up inside this repository under `toolchain/` or `reference/` (see README.md, "Build").
"""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def _location(variable, default):
    return Path(os.environ.get(variable, default))


# The shipped converter.exe that the build is compared with (needed only for comparison and for --stamp).
REFERENCE_EXE = _location("CONVERTER_REFERENCE_EXE", ROOT / "reference" / "converter.exe")

# Visual C++ .NET 2002 (VC7.0, cl 13.00.9466), the `Vc7` folder with bin/, include/ and lib/:
# Perforce API and zlib libraries.
VC70_ROOT = _location("CONVERTER_VC70", ROOT / "toolchain" / "vc70" / "Vc7")

# Visual C++ .NET 2003 (VC7.1, cl 13.10.3077), the folder with bin/, include/ and lib/:
# application and link.
VC71_ROOT = _location("CONVERTER_VC71", ROOT / "toolchain" / "vc71")

# Windows SDK folder with include/ and lib/ (winmm.lib, user32.lib, advapi32.lib, headers).
SDK_ROOT = _location("CONVERTER_SDK", ROOT / "toolchain" / "sdk")

# Folder with ws2_32.lib from the February 2003 Platform SDK.
PSDK_LIB = _location("CONVERTER_PSDK_LIB", ROOT / "toolchain" / "psdk" / "lib")

# Optional original vendor import libraries; generated when absent (see README).
PINNED_MYSQL_LIB = _location("CONVERTER_MYSQL_LIB", ROOT / "toolchain" / "libmySQL.lib")
PINNED_SHELL32_LIB = _location("CONVERTER_SHELL32_LIB", ROOT / "toolchain" / "shell32.lib")

# Script that compares two executables ignoring link timestamp, PDB GUID and PDB age.
PE_STAMP_DIFF = _location("CONVERTER_PE_STAMP_DIFF", Path(__file__).resolve().parent / "pe_stamp_diff.py")
