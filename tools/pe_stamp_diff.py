"""pe_stamp_diff.py <reference.exe> <built.exe>

Compares two executables byte by byte and reports whether every difference lies in a stamp field: the COFF
TimeDateStamp, the optional-header CheckSum, the debug directory TimeDateStamps and the CodeView GUID and age.
Prints "IDENTICAL (stamps only)" when that is the case, "NOT IDENTICAL" otherwise. Neither file is executed.
"""
import struct
import sys
from pathlib import Path


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    a = Path(sys.argv[1]).read_bytes()
    b = Path(sys.argv[2]).read_bytes()
    print('sizes', len(a), len(b))
    if len(a) != len(b):
        sys.exit('SIZE DIFFERS')
    pe = struct.unpack_from('<I', a, 0x3c)[0]
    stamp = set(range(pe + 8, pe + 12))
    stamp |= set(range(pe + 24 + 64, pe + 24 + 68))
    magic = struct.unpack_from('<H', a, pe + 24)[0]
    directories = pe + 24 + (96 if magic == 0x10b else 112)
    debug_rva, debug_size = struct.unpack_from('<II', a, directories + 6 * 8)
    section_count = struct.unpack_from('<H', a, pe + 6)[0]
    sections = pe + 24 + struct.unpack_from('<H', a, pe + 20)[0]

    def file_offset(rva):
        for i in range(section_count):
            virtual_size, virtual_address, raw_size, raw_pointer = struct.unpack_from('<IIII', a, sections + i * 40 + 8)
            if virtual_address <= rva < virtual_address + max(virtual_size, raw_size):
                return raw_pointer + rva - virtual_address
        return None

    if debug_rva:
        entries = file_offset(debug_rva)
        for k in range(debug_size // 28):
            entry = entries + k * 28
            stamp |= set(range(entry + 4, entry + 8))
            kind, size, rva, pointer = struct.unpack_from('<IIII', a, entry + 12)
            if kind == 2 and a[pointer:pointer + 4] == b'RSDS':
                stamp |= set(range(pointer + 4, pointer + 24))
    differing = [i for i in range(len(a)) if a[i] != b[i]]
    outside = [i for i in differing if i not in stamp]
    print('differing bytes', len(differing), 'outside stamp fields', len(outside))
    if outside:
        print('first offsets outside stamp fields', [hex(x) for x in outside[:20]])
    print('IDENTICAL (stamps only)' if not outside else 'NOT IDENTICAL')
    sys.exit(0 if not outside else 1)


main()
