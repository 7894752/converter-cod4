# Third-party notices

The reconstruction as a whole is distributed under `COPYING` (GPL-3.0-or-later with id Software's additional terms).
The components below are included under their own terms.

## Perforce client API 2004.2 (`src/thirdparty/p4api`)

Copyright (c) 1995-2014, Perforce Software. Redistributed under the BSD-style license in
`src/thirdparty/p4api/LICENSE.Perforce.txt`, which must be kept with these files. The sources were adapted from
Perforce's later public sources to the 2004.2 library that `converter.exe` links (see `docs/P4_RECONSTRUCTION.md`);
they are not an original Perforce release.

## zlib 1.1.4 (bundled with the Perforce API)

Copyright (C) 1995-2002 Jean-loup Gailly and Mark Adler. Used under the zlib license stated in the file headers.

## RSA Data Security MD4 (`src/md4.cpp`)

The MD4 implementation is derived from the RSA Data Security, Inc. MD4 Message-Digest Algorithm. The license text in
the file header must be kept.

## Parser tables (`src/parser/y.tab.c`, `src/parser/lex.yy.c`)

The GDF parser files are reconstructed bison (`y.tab.c`) and flex (`lex.yy.c`) output. Bison's parser skeleton is
distributed under its special exception, which allows the output under any terms; flex places no restriction on the
scanners it generates.

## MySQL and Perforce declarations (`src/mysql`, `src/p4`)

Minimal declarations of the client library entry points that `converter.exe` calls. No MySQL source code is included;
`tools/build.py` generates the import library for `libmysql.dll` from the export list.
