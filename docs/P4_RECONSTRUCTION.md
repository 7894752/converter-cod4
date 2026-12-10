# Perforce client API in converter.exe

`converter.exe` links the Perforce client API statically: protocol level 57 (the string is built into
`Client::Client()`), i.e. the 2004.2 release, together with zlib 1.1.4 and the Unicode conversion tables.
The libraries were built with VC7.0 (13.00.9466), `/MT /O2 /Gy /GF` and no `/EHsc`:

| Library | Members | Linked into converter.exe |
|---|---:|---:|
| `libclient.lib` | 9 | 9 |
| `librpc.lib` | 9 | 9 |
| `libsupp.lib` | 74 | 71 |

The unlinked `libsupp.lib` members are `diff/diffmulti.cpp`, `i18n/validate.cpp` and `msgs/p4tagl.cpp`.
Together with 12 C files and 77 C++ files this is 92 translation units (89 end up in the program).
The only other libraries in the binary are the CRT and import thunks; MySQL is used through `LIBMYSQL.dll`.

## Origin of the source

Perforce's original 2004.2 API source package is not available. `src/thirdparty/p4api/` starts from Perforce's
later public sources (BSD-style license, `LICENSE.Perforce.txt`) and was adapted to what the 2004.2 library
in `converter.exe` does. It is a reconstruction, not Perforce's 2004.2 source.

## Differences from later releases that were restored

1. `client/client.cpp`, `client/clientservice.cpp`: protocol level `"57"` set inline in `Client::Client()`;
   `Client::GetEnv()` passes the literals `"cwd"`, `"host"`, `"os"`, `"user"`; only `clientScanDir`,
   `clientProtocol` and `clientDispatch[]` use `P4Tag::*`, other handlers use string literals. The `ClientFile`
   constructor and destructor are inline in `clientservice.h`.
2. `client/clientmerge3.h`: no `theirs_cvt` / `result_cvt` members.
3. `rpc/rpc.h`: no send/receive counters or `Track*` members; `Rpc` does not override `VRemoveVar`.
4. `net/nettcp.cpp`, `net/netstd.h`: `<winsock.h>` and `gethostbyaddr`; inline `~NetStdioTransport()`.
5. `support/errorpvt.h`, `error.cpp`, `errormsh.cpp`, `handler.cpp`: `ErrorVarMax = 10`; non-virtual public
   `ErrorPrivate::AddVar`; out-of-line `ErrorPrivate::~ErrorPrivate()`.
6. `support/strbuf.*`, `strops.cpp`, `strtable.cpp`: no 64-bit `Atoi64` / `Itoa64` / `PackInt64` / `UnpackInt64`;
   `StrOps::PackInt` takes a signed value; `Dump` / `Lower` / `Caps` use the plain `<ctype.h>` functions.
7. `support/datetime.cpp`: `SetNow()` clears `wholeDay`; `FmtTz()` computes the offset inline.
8. `support/ticket.h`: the no-argument `Ticket::Ticket()` with a `StrBuf path`, reading `P4TICKETS`,
   `USERPROFILE` and the Windows directory directly.
9. `sys/enviro.*`, `sys/filecheck.cpp`: 28 environment variables (no `P4COMMANDCHARSET`, `P4DIFFUNICODE`,
   `P4MERGEUNICODE`, `P4PFSIZE`, `P4TICKETS`); no `Enviro::GetCharSet()`; the 2004.2 file type magic numbers.
10. `sys/fileio.cpp`, `sys/fileiont.cpp`: `FileIOAppend::Write` and `FileIO::Chmod` live in `fileio.cpp`;
    `fileiont.cpp` calls the non-underscored `stat` / `unlink` / `utime` / `chmod`.
11. `i18n/cvtutf.c`, `basecvt.cpp`, `jptables.cpp`: non-static `offsetsFromUTF8[6]` and `bytesFromUTF8[256]`,
    declaration order of the constants, and the 2004.2 JIS X 0208 tables.

## Checking

`python -I -B tools/verify_p4_libs.py --relink` links the whole program with the libraries built from this
tree and compares each library object with the shipped binary (code, constants, initialised data and
relocations).
