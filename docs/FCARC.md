# FCARC Archives

`FCARC` creates archives and `FCUNARC` reads them. They are external utilities
installed as `FC/BIN/FCARC` and `FC/BIN/FCUNARC`, and both are paged SAMS
executables. Allow at least 14 free SAMS pages (56 KB) for `FCUNARC`, or 12
pages (48 KB) for `FCARC`.

## Usage

```text
FCARC c <archive> <file>...              create a flat FCARC archive
FCARC c /r <archive> <dir>...            create a FCARC archive with directories
FCARC c /s <archive> <source>...         store without compression
FCARC c /ti <archive> <file>...          create a legacy TI Archiver archive
FCARC c /ti /u <archive> <file>...       create an uncompressed legacy archive

FCUNARC l <archive>                      list
FCUNARC x <archive> [<path>...]          extract all or selected paths
FCUNARC t <archive>                      test integrity
```

Examples:

```text
FCARC c /r TIPI.MYARCH TIPI.PROJECT
FCUNARC l TIPI.MYARCH
FCUNARC x TIPI.MYARCH
FCUNARC x TIPI.MYARCH PROJECT.DOCS
FCARC c /ti TIPI.OLDARC TIPI.FILE1 TIPI.FILE2
```

* `c` without `/r` accepts files only.
* `c /ti` always rejects directory sources; the legacy format is flat.
* `x` extracts into the current ForceCommand directory. Archive paths are
  dot-separated, for example `PROJECT.DOCS.README`.
* Extracted files are written as TIFILES FIAD files.
* `t` prints one `OK` or `ERROR` line per file and returns the number of bad
  entries as its exit code.
* `/s` stores file sectors without compression.
* `/q` suppresses per-file progress.

## Formats

`FCUNARC` reads both the FCARC v1 format and the legacy TI Archiver ARC/ARK
format. The legacy format is a flat archive compressed with the LZW variant
documented by Ninerpedia and implemented by TIImageTool. `FCARC c /ti` writes a
legacy-compatible archive.

Limits:

* 120 entries per FCARC archive on the 4A.
* 127 entries per legacy archive (format limit).
* 39-character archive paths, 10 characters per component.
* 32 entries per source directory are catalogued at a time.

The complete format specification and host-tool documentation are in
[`utilities/gcc/fcarc/README.md`](https://github.com/jedimatt42/fcmd/blob/main/utilities/gcc/fcarc/README.md).

## Host-side tool

`scripts/fcarc.py` is a dependency-free Python 3 implementation of both
formats. It reads and writes TIFILES FIAD headers and is useful for testing and
for creating archives on a modern computer:

```bash
python3 scripts/fcarc.py list archive.fca
python3 scripts/fcarc.py extract archive.fca --out outdir
python3 scripts/fcarc.py create archive.fca srcdir --recursive --tifiles
python3 scripts/fcarc.py create-ti legacy.ark file1 file2 --tifiles
python3 scripts/fcarc.py test archive.fca
```

## Tests

Run the host-side archive tests with:

```bash
make test-fcarc
```
