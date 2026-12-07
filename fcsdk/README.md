# ForceCommand SDK for C

- fc_api.h : data structures and function declarations for ForceCommand API
- ioports.h : constants and inline utilities for VDP memory mapped io port access 
- kscan.h : constants for mode-5 kscan codes that are not in the ASCII printable character ranges
- vocab.h : constants for all the TI Speech PHROM vocabulary words
- fc.ld : Linker script defining fixed symbols for the gcc runtime in the cartridge ROM space, plus `fc_magic` for the executable header

## Executable header

A ForceCommand executable starts with a header at `>A000`. The first word is the
magic `>FC03` for ForceCommand 3.x; 2.x executables used `>FCFC` and are not
loaded by the 3.x ROM. The magic is defined by `fc.ld` as the symbol `fc_magic`,
so headers do not need to repeat the value:

```asm
    data fc_magic
    data >8000 | sams      ; bit 15 marks the extended header
    data safe
    data main
    data gpu_blob_block    ; file block containing the GPU blob
    data gpu_blob_length   ; blob length in bytes
```

The extended header is 12 bytes, so `main` and the code begin at `>A00C`.
Zero `gpu_blob_block` or `gpu_blob_length` means there is no GPU blob.

The original 4-word header layout is also accepted (Expanse emits this form):

```asm
    data fc_magic   ; valid ForceCommand executable
    data sams       ; SAMS page count, 0 for a flat 24K image
    data safe       ; >FCFC if the program leaves the screen safe
    data main       ; entry point
```

With the original header, bit 15 of `sams` is clear and code begins at
`>A008`.
`gpu_blob_block` is the program payload block (256-byte sector), not a TIFILES
header block. Append the blob on a 256-byte boundary; the loader copies it into
GRAM and restores the previous GPU allocation when the program returns. See
`internal-docs/f18a-gpu.md` for the GPU calling convention.
