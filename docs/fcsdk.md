# ForceCommand C SDK

The ForceCommand SDK (`fcsdk/`) is a small set of C headers and linker scripts
for building executables with the TMS9900 GCC toolchain. It does not include a
C library or a startup routine. ForceCommand loads the program, provides the C
stack, and exposes its services through the API described in the
[API Guide](APIGuide.md) and [API Reference](API.md).

This page shows how to create a project from scratch with **tms9900-gcc 1.33**.
The complete example projects are in
[`example/gcc`](https://github.com/jedimatt42/fcmd/tree/main/example/gcc).

## SDK contents

| File | Purpose |
| --- | --- |
| `fc_api.h` | API declarations, structures, constants, and inline call wrappers |
| `fc.ld` | Runtime symbols for the linker, including `fc_magic` and the ROM helper addresses |
| `ioports.h` | VDP memory-mapped I/O constants and inline helpers |
| `kscan.h` | Mode-5 keyboard scan codes outside the printable ASCII range |
| `vocab.h` | TI Speech Synthesizer PHROM vocabulary constants |

Keep the whole directory together. `fc.ld` contains addresses that must match
the ForceCommand ROM build that will run the program, so use the SDK shipped
with that ROM release.

## Toolchain

Install the 1.x TMS9900 GCC/binutils cross compiler. ForceCommand is developed
and tested with **1.33**, the gcc 4.4.0 based toolchain. The upstream build
script and installation notes are maintained in the
[tms9900-gcc repository](https://github.com/mburkley/tms9900-gcc):

```sh
git clone https://github.com/mburkley/tms9900-gcc.git
cd tms9900-gcc
./install.sh "$HOME/toolchains/tms9900gcc" 1
```

The `1` selects the gcc 4.4.0/binutils 2.19.1 toolchain rather than the newer
2.x toolchain. Add its `bin` directory to `PATH`, then verify the version:

```sh
export PATH="$HOME/toolchains/tms9900gcc/bin:$PATH"
tms9900-gcc --version
```

The output should identify the TMS9900 patch level:

```text
tms9900-gcc (GCC) 4.4.0 ... (TMS9900 patch) 1.33
```

The upstream installer tracks the newest 1.x patch. If you need 1.33 exactly,
check out the revision that contains `gcc-4.4.0-tms9900-1.33.patch` and run its
installer, which takes only the target directory:

```sh
git checkout 9a92fedbb4d0f250e81bcb1236dadb0291737e2e
./install.sh "$HOME/toolchains/tms9900gcc-1.33"
```

You also need:

* Python 3.8 or newer
* `make`
* xdt99, for `xdm99.py` and the `tms9900-*` tools it uses
  ([xdt99 repository](https://github.com/endlos99/xdt99))

## Create a project

A minimal flat executable needs four files:

```text
myprog/
  Makefile
  _header.asm
  linkfile
  main.c
```

The SDK can live beside the project, for example:

```text
fcmd/
  fcsdk/
myprog/
  Makefile
  _header.asm
  linkfile
  main.c
```

### `main.c`

The entry point is not the standard `int main(int argc, char **argv)`. The
shell passes the rest of the command line as one unparsed string:

```c
#include <fc_api.h>

int main(char* args) {
    term_puts("Hello from the ForceCommand SDK\n");

    if (*args != '\0') {
        term_puts("arguments: ");
        term_puts(args);
        term_puts("\n");
    }

    return 0;
}
```

Return `0` for success. A nonzero return is reported by the shell as
`error result: n`. `fc_exit(n)` (also available as `exit(n)`) terminates
immediately with the same status.

### `_header.asm`

Every executable starts with a 12-byte header at `0xA000`:

```asm
    REF main
    data fc_magic   ; >FC03 for ForceCommand 3.x; supplied by fc.ld
    data 0x8000     ; extended header, flat executable (zero SAMS code pages)
    data 0xFCFC     ; screen is left safe; ForceCommand need not reset it
    data main       ; entry point
    data 0x0000     ; GPU blob block; zero means no blob
    data 0x0000     ; GPU blob length; zero means no blob
```

The second word has bit 15 set to select the extended header. The low 15 bits
are the number of 4 KB SAMS pages reserved for code; zero means a flat
executable. The third word is `0xFCFC` only if the program leaves the display
mode and VDP state safe for ForceCommand. If the program changes graphics mode,
put any other value there so ForceCommand restores the screen on return.

The GPU fields are only used by programs with an F18A/PICO9918 GPU blob. See
[Executables](Executables.md) for the loader format and
[F18A GPU](../internal-docs/f18a-gpu.md) for the binary layout.

### `linkfile`

`fc.ld` supplies runtime symbols such as `fc_magic`, `memcpy`, `memset`, and
the floating-point helpers. The project's `linkfile` only defines the memory
layout:

```ld
MEMORY
{
  upper_exp (wx) : ORIGIN = 0xA000, LENGTH = 0x6000
}

SECTIONS
{
  header : {
    objects/_header.o(.text)
  } >upper_exp

  .text : {
    *(.text)
    *(.text.*)
  } >upper_exp

  .rodata : {
    *(.rodata)
    *(.rodata.*)
  } >upper_exp

  .data : {
    *(.data)
    *(.data.*)
  } >upper_exp

  .bss ALIGN(2) : {
    *(.bss)
    *(.bss.*)
    *(COMMON)
  } >upper_exp
}
```

The header section is first so the header lands exactly at `0xA000`; code
starts at `0xA00C`. A flat program can use the upper 24 KB of the memory
expansion. The lower 8 KB belongs to ForceCommand.

Pass both scripts to the linker, SDK script first:

```sh
tms9900-ld objects/_header.o objects/main.o \
  --script="$FCSDK/fc.ld" --script=linkfile \
  -o HELLO.elf -Map=mapfile
```

### `Makefile`

```make
GAS     = tms9900-as
LD      = tms9900-ld
CC      = tms9900-gcc
OBJCOPY = tms9900-objcopy
XDM99  ?= $(shell which xdm99.py)

# Path to the fcsdk directory. Edit this for your project layout.
FCSDK  ?= $(abspath ../fcsdk)

FNAME   = HELLO

CFLAGS  = -std=gnu99 -nostdlib -ffreestanding -Os -Werror \
          --save-temps -I$(FCSDK)
LDFLAGS = --script=$(FCSDK)/fc.ld --script=linkfile

C_SRCS      := $(wildcard *.c)
ASM_SRCS    := $(wildcard *.asm)
OBJECT_LIST := $(sort $(C_SRCS:.c=.o) $(ASM_SRCS:.asm=.o))
LINK_OBJECTS := $(addprefix objects/,$(OBJECT_LIST))

all: $(FNAME)

$(FNAME).elf: $(LINK_OBJECTS)
	$(LD) $(LINK_OBJECTS) $(LDFLAGS) -o $@ -Map=mapfile

$(FNAME).bin: $(FNAME).elf
	$(OBJCOPY) -O binary $< $@

$(FNAME): $(FNAME).bin
	python3 $(XDM99) -T $< -t -f PROGRAM -n $(FNAME) -o $(FNAME)

objects/%.o: %.asm
	@mkdir -p objects
	cd objects && $(GAS) $(abspath $<) -o $(notdir $@)

objects/%.o: %.c
	@mkdir -p objects
	cd objects && $(CC) -c $(abspath $<) $(CFLAGS) -o $(notdir $@)

clean:
	rm -rf objects $(FNAME) $(FNAME).elf $(FNAME).bin mapfile

.PHONY: all clean
```

`--save-temps` keeps the generated `.s` and `.i` files in `objects/`, which is
useful when checking compiler output or debugging an optimizer problem.

## Build and run

```sh
make
```

The build produces:

| File | Description |
| --- | --- |
| `HELLO` | TIFILES `PROGRAM` image, ready for ForceCommand |
| `HELLO.bin` | Raw executable image without the TIFILES header |
| `HELLO.elf` | Linked ELF file |
| `mapfile` | Linker map with the address of every symbol |
| `objects/` | Object files and saved compiler intermediates |

Copy `HELLO` to a device ForceCommand can see, then run it by name:

```text
$ HELLO
Hello from the ForceCommand SDK
```

Program names are limited to ten characters and are conventionally uppercase.
`xdm99.py -t -f PROGRAM` creates the TIFILES header ForceCommand expects.

## Paged SAMS executables

Programs larger than the flat 24 KB image can use SAMS paging. Set the low 15
bits of the header's second word to the number of 4 KB code pages. For example,
two 8 KB code banks use four pages:

```asm
    REF main
    data fc_magic
    data 0x8004     ; extended header, four 4 KB code pages (two 8 KB banks)
    data 0xFCFC
    data main
    data 0x0000
    data 0x0000
```

Paged code is linked into overlay sections. Bank 0 is mapped at `0xA000`, data
and BSS are mapped from `0xC000`, and ForceCommand allocates the data pages and
the private stack page as well:

```ld
MEMORY
{
  samsbanked (rx) : ORIGIN = 0xA000, LENGTH = 0x2000
  ram        (wx) : ORIGIN = 0xC000, LENGTH = 0x4000
}

SECTIONS
{
  OVERLAY : AT (0x10000)
  {
    .bank0 {
      objects/_header.o(.text)
      objects/b0_*.o(.text .text.*)
    }
    .bank1 {
      objects/b1_*.o(.text .text.*)
    }
  } >samsbanked

  . = 0xC000;

  .data : {
    *(.data)
    *(.data.*)
  } >ram

  .bss ALIGN(2) : {
    *(.bss)
    *(.bss.*)
    *(COMMON)
  } >ram
}
```

The final image is built from padded 8 KB bank pages followed by the data
image, rounded up to a 4 KB boundary:

```make
BIN_ORDER = objects/bank0.page objects/bank1.page objects/data.bin

$(FNAME).bin: $(BIN_ORDER)
	cat $^ > $@

objects/%.page: $(FNAME).elf
	$(OBJCOPY) -O binary -j .$(basename $(@F)) $< $@
	@dd if=/dev/null of=$@ bs=8192 seek=1

objects/data.bin: $(FNAME).elf
	$(OBJCOPY) -O binary -j .data $< $@
	@sz=$$(stat --printf="%s" $@); \
	 sz=$$(( (sz / 4096 + 1) * 4096 )); \
	 dd if=/dev/null of=$@ bs=$$sz seek=1
```

Each source file is assigned to a bank by its prefix (`b0_*.c`, `b1_*.c`,
and so on). Compile each module with a matching `SAMS_CURRENT_BANK`:

```make
objects/%.o: %.c
	@mkdir -p objects
	cd objects && $(CC) -c $(abspath $<) $(CFLAGS) \
	  -DSAMS_CURRENT_BANK=$(shell echo $(basename $<) | cut -c2) \
	  -o $(notdir $@)
```

Cross-bank calls use `FC_SAMS_BANKED` and `FC_SAMS_VOIDBANKED` from
`fc_api.h`; definition side uses `FC_SAMS(bank, function())`. The trampoline
switches banks using the stack. Banked functions accept at most seven
`int`-sized arguments, and they must not be passed pointers to `const` data in
the calling bank. See [samshello](../example/gcc/samshello/README.md) for a
complete two-bank project.

## Compiler and ABI notes

* `int` is 16 bits and `long` is 32 bits. `long long` is not supported.
* `float` and `double` are the console ROM's 64-bit radix-100 format. The SDK
  linker script maps the GCC floating-point helpers to ForceCommand's
  trampolines, so do not link a separate libgcc or libc.
* The API uses the TMS9900 GCC calling convention: the first seven `int`
  arguments are passed in `r1`-`r7`, return values are in `r1`, `r10` is the
  C stack pointer, and `r11` is the return address. ForceCommand enters the
  program with `WP` set to `>8300`.
* Use `-Os` or `-O2`. `-O2` is a good default for speed; `-Os` is useful when
  a flat program approaches the 24 KB limit.
* `-ffreestanding -nostdlib` keep the compiler from assuming a hosted C
  environment. There is no `crt0` or C library to link.
* `-fno-function-cse`, recommended by the compiler maintainers, can help
  avoid unnecessary label address loads. Add it if you see unexpected
  function-pointer code.

The [API Guide](APIGuide.md) covers the call wrappers and the fixed low-memory
entry words. [Executables](Executables.md) covers the loader, executable header,
and SAMS allocation rules. [Memory Map](MemoryMap.md) shows the exact address
ranges available to a program.

## Troubleshooting

**`tms9900-gcc: command not found`** — add the toolchain's `bin` directory to
`PATH`.

**`fc_api.h: No such file or directory`** — `FCSDK` in the Makefile does not
point at the SDK directory. Use an absolute path or `$(abspath ...)`.

**`undefined reference to memcpy` or `memset`** — pass `$(FCSDK)/fc.ld` to the
linker before the project linkfile.

**Program returns with an error or leaves the screen in the wrong mode** — check
the header. The first word must be `>FC03`, the second word must have bit 15 set,
and `0xFCFC` may only be used if the program leaves the display safe.

**The program image does not run** — confirm it is a TIFILES `PROGRAM` file
built for this ForceCommand release. Use the matching `fcsdk` and rebuild it
after a ROM/API change.
