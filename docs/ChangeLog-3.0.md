# ForceCommand 3.0 changelog (unreleased)

Changes since **v2.6**. Features already shipped in the v2.x releases are not
repeated; that includes the v2.6 TIPIMAP `CS1`/`DSK5`–`DSK9` mappings.

## System requirements

- **SAMS memory is required.** ForceCommand now halts at boot with an error
  message if no SAMS is detected or fewer than 128 KB is available. Plain 32K
  systems are no longer supported.
- The no-SAMS VDP command history was removed; history now always uses the
  SAMS-backed list.

## User-visible features

### Shell and scripting

- **Script comments** with `REM <text>` or `::<text>`.
  - `REM` must be the first word on the line and is case insensitive.
  - `::` may be followed by any text.
- **Script labels now use a leading colon**, matching MS-DOS: `:name` defines a
  label and `goto name` branches to it. The old trailing-colon form (`name:`)
  is no longer supported.
- **Command aliases** with the new `alias` command.
  - `alias name value` defines an alias; the value may include arguments.
  - Additional command-line arguments are appended to the alias value.
  - `alias name` removes an alias; `alias` with no arguments lists all aliases.
- **Output redirection** with `>` (replace) and `>>` (append).
  - Writes terminal output to a DISPLAY/VARIABLE 80 file.
  - Records break at 80 columns, LF, CR, or CRLF.
  - Screen output is suppressed while redirected; `\>` produces a literal `>`.
- **Pipelines** with `|`.
  - Each stage runs to completion and hands its output to the next stage through
    a temporary DV80 file.
  - The next stage reads the file through `$PIPEIN`; the temp location can be
    set with `FCTMP`.
  - Temp files are `FCPIPE0`/`FCPIPE1`, removed when consumed or when the
    pipeline ends.
  - `\|` is a literal pipe; nested pipelines and pipelines inside an active
    redirection are rejected.
- **New `more` command** for screen-at-a-time text paging.
  - `more <filepath>` reads a DISPLAY/VARIABLE file; `more` with no argument
    reads the pipeline input from `$PIPEIN`, so `dir | more` works directly.
  - Page size adapts to the active screen.
  - Any key advances; `Q` stops. Output is not paged when redirected, so
    `more $PIPEIN >file` still copies the complete text.
- **Command exit status** is now carried through the shell.
  - Every built-in returns a status, and the `STATUS` variable is updated after
    every command.
  - `STATUS` reflects the first non-zero status in a pipeline.
  - Some older built-ins (notably `copy` and scripts) still return 0 after
    printing an error, so pipeline status is most useful with commands that
    report failures.
  - Executables can call `exit(n)` to leave immediately and return a status;
    non-zero statuses still print `error result: n`.
  - `exec_cmd` returns the command's result code to the caller.
- **Variable expansion before assignment**: substitutions and escapes are
  processed before an assignment, so `A=$B` stores the expanded value.
- **Help topics expanded and separated**.
  - Shell topics (`autocmd`, `label`, `path`, `pipeline`, `redirect`, `f18a`)
    are listed separately from commands.
  - Added help for aliases, redirection, pipelines, and the `f18a` command.
- **`dir` enhancements**.
  - `dir /d` lists directory entries only.
  - `/w` listings mark directories with `[]`.
  - Options can be combined (`dir /wd`).
  - Long names and wide listings wrap without splitting columns.
- **New `f18a` command**.
  - Switches a V9938/F18A hybrid card to the F18A personality and starts its
    80×30 color text mode.
  - Intended for use from `AUTOCMD`; a power cycle is required to return a
    hybrid card to V9938 mode.
- **`DSK.` device support**: `DSK.` is treated as unit 0 for PICO cart-style
  devices.
- **Diagnostics**:
  - `drives /a` shows DSR routine addresses and marks devices with CPU-buffer
    support as `{c}`.
  - `lvl2 /a` shows level-2 routine addresses.
  - `sysinfo` reports the GCC patch level when the toolchain provides it.
  - `ver` identifies the running build as `8-bit CART` or `16-bit ROM`.
  - The hidden `debug` command can dump VDP status registers with `S` and
    control registers with `V`. The `V` read uses the F18A SR15 mechanism and
    never unlocks the F18A.

### Display, hardware, and I/O

- **Console ROM replacement build**.
  - New 512 KB `FCMD_0000.bin` image places ForceCommand in console ROM space
    and retains the original console ROM at the top of the image.
  - `FCMDG1.bin` is a patched GROM 1 that autoboots ForceCommand.
  - `FC/BOOT` is an EA5 utility that clears the console-ROM bank and returns to
    ForceCommand after running a cartridge.
- **Removed the ANSI-art startup banner.** The text title screen and startup
  beeps remain, and `AUTOCMD` still suppresses them.
- **Improved VDP detection and initialization**.
  - Detection first determines the apparent VDP type without unlocking an
    F18A or running the VRAM bank test.
  - An apparent 9938/9958 is initialized with the EVPC 4A-compatible register
    table and palette.
  - An apparent 9918A is left in its 9918-safe state for the `F`-skip path.
    The VRAM bank test runs only when ForceCommand is actually launching, and
    applies the EVPC initialization only if a hidden 9938 is found.
  - The GPL boot stubs do not initialize the VDP; skipping ForceCommand with
    `F` leaves the console's VDP state untouched.
  - F18A probing is never automatic. The `f18a` command is the only path that
    unlocks an F18A.
  - `f18a` now selects 80x24 text with per-character color attributes instead
    of automatically selecting 80x30.
  - Added `height <24|26|30|48|60>`:
    - 24 is available on all supported modes.
    - 26 is available on 9938/9958 displays, including 40-column mode.
    - 30 is available on F18A displays, including 40-column mode.
    - 48 and 60 are available in 80-column mode on a PICO9918.
  - A detected PICO9918 is reported as `VDP_PICO9918` by `gfx_get_info` and
    `sys_info`, and `SYSINFO` displays `PICO9918`. `VDP_IS_F18A()` matches both
    F18A and PICO9918.
  - All text modes use the F18A/PICO9918 GPU BLKCPY scroll when available.
  - The F18A/PICO9918 GPU is also set up in every TMS9918A-compatible graphics
    mode with a setup routine (Graphics 1, Graphics 2, and Multicolor), and
    `GFX_CAP_F18A_GPU` is reported in those modes. Graphics 2's tables were
    rearranged so the GPU workspace at `>3F00–>3F6B` no longer overlaps its
    sprite patterns or other tables.
  - The F18A GPU base is staged at VRAM `>3F30` with the bootstrap at `>3F10`,
    clear of the 80x48 and 80x60 filesystem buffers; the 80x60 file buffer now
    ends at `>3CFF`. The public GPU API accepts every F18A/PICO9918 text mode,
    including 80x24/48/60, not just 80x30.
  - `gfx_get_info` now reports the live name, pattern, colour and sprite table
    addresses and the current screen size. Previously it cached the tables of
    the mode in which it was first called, so an application that queried the
    display before a `height` change kept writing tiles and attributes at the
    old mode's addresses; changing from 80x60 to 80x48 made those writes land in
    the character generator.
    - The live mode is re-classified on every call, so `height` changes update
      `mode`, `color_model`, and capabilities. The F18A/PICO9918 80x24, 80x48,
      and 80x60 attribute layouts report new mode constants plus
      `GFX_CAP_ATTRIBUTES`, `GFX_CAP_TILES`, `GFX_CAP_SPRITES`,
      `GFX_CAP_SPRITE_STATUS`, and `GFX_CAP_F18A_GPU`; 40x30 now reports
      indexed colour without the attribute/tile/sprite capabilities.
  - `gfx_tile`, `gfx_pattern_define`, the sprite routines, and sprite status
    now work in all 80-column F18A/PICO9918 attribute text modes
    (80x24/30/48/60), not only 80x30. `gfx_sprite_enable` writes
    `R0x33 = >FF` for these modes; the TIPI pointer uses `2` because it only
    enables the two sprites it needs.
    - `height 30` is allowed on the CaDD hybrid even though current CaDD
      firmware does not display T80x30 correctly; `height 24` recovers.
  - `gfx_screen` explicitly selects the F18A ECM 80x24 attribute text mode,
    and the PICO9918 80x48/80x60 modes, all requiring 16x16 sprites.
  - `GFX_MODE_TEXT80` now selects standard V9938/V9958 Text80 at 80x24;
    `GFX_MODE_TEXT80X26` selects the 80x26 variant. Neither uses F18A ECM.
  - `color` now keeps the selected foreground/background in ForceCommand's
    canonical text colors in every mode, so `width`, `height`, `f18a`, and
    `f18a lock` no longer reset them. Returning from an executable restores the
    user's colors as well.
  - V9938/V9958 palette writes use the palette data port at `>8C04`.
  - After detection, ForceCommand programs every VDP control register and
    clears all VDP memory it can address. The same full initialization runs
    when returning from an executable that was not screen-safe.
- **Improved PAL/NTSC detection** by measuring the VDP interrupt rate over ten
  frames with the CRU timer, giving a wider and more reliable threshold.
- **SAMS performance**: SAMS wait states are disabled when the hardware supports
  it.
- **CPU-buffer I/O**.
  - File, direct-input/output, and sector I/O use CPU-side PAB buffers when the
    storage card supports them.
  - Supported/detected devices include TIPI, Horizon RamDisk, Myarc HFDC, IDE,
    and SCSI controllers.
  - Non-CPU-buffer cards fall back to the VDP path.
- **Font/tool packaging**.
  - Added `FC/BIN/FCMDANSI` (the default ForceCommand ANSI font) and
    `FC/BIN/MSXFONT` (MSX font).
  - `FC/BIN/CHARSET` is now shipped.
  - MDOS fonts moved under `FC/BIN`.
  - The release archive now contains the console-ROM image, patched GROM, RPK,
    cartridge image, support files under `FC/BIN`, and the C SDK.

### Fixes to existing 2.x behavior

- Fixed the EA5 `LOAD` command.
- Fixed path parsing so `delete` without a filename can no longer act like a
  wildcard delete.
- Fixed heap allocation overwriting the environment dictionary (variables and
  aliases).
- Fixed `str_cmp`/`str_cmp_icase` to compare the first character as well.
- Fixed command history overflow: when full, the oldest entry is discarded
  instead of the entire history being wiped.
- Fixed list/history records to be word-aligned. The TMS9900 cannot read the
  16-bit length word at an odd address, which corrupted history traversal after
  commands with odd-length record sizes.
- Restored `!n` command-history recall in the command-line editor.
- Fixed history storage for full-width (80 column) command lines by keeping a
  terminating NUL in the editor line buffer.
- Fixed built-in editor edge cases exposed by the taller PICO9918 modes:
  Enter in overwrite mode no longer grows the buffer past its line limit, a
  zero-length file opens with one editable line, joining lines at the top of a
  scrolled view keeps the cursor on screen, and a file is no longer read one
  record past the line array before the line limit is reported. Line deletion
  also stops copying the slot past the end of the buffer and keeps the cursor
  and viewport on real lines; a real load error now aborts the edit instead of
  opening a partial file, and the save prompt starts with a cleared filename
  buffer. Joining two lines whose combined length is exactly 80 columns is now
  accepted.
- Removed the spurious `DEVICE NOT FOUND`/`No parent folder` messages printed
  during ordinary path resolution at boot.
- Fixed full-screen editor Ctrl-C/Break falling through to delete the current
  line.
- Fixed the `ed` command's path buffers, its screen-clear call (no longer
  passes a stack array through the 128-byte ROM-string helper), and SAMS
  restore on exit; it now refuses to start when six SAMS pages are not
  available. A failed save reports the error instead of failing silently.
- The command-line editor now saves and restores the SAMS page mapped at
  `0xA000` and refuses to start if a page is unavailable, instead of leaving
  the freed prompt page mapped.
- `ESC[S` scrolling now starts at the active bottom row instead of the
  hardcoded row 23.
- `term_gets` now requires a buffer of `limit + 1` bytes, truncates initial
  text at `limit`, and never writes past it. The debug console and FTP
  login/password buffers were enlarged to satisfy the contract; the SDK
  documents the `limit + 1` requirement.

## Architectural changes

### Source layout and build

- Source tree reorganized into `src/`, `src/libti99/`, `scripts/`, and `FC/`.
- Build products moved into `build_0x6000/` (cartridge) and `build_0x0000/`
  (console ROM); both are built by default.
- ROM bank assignment now comes from each source file's `#define MYBANK
  BANK(n)`. `scripts/gen-linkfile-m4.py` generates the linker script, replacing
  the old bank-name convention.
- The cartridge and console-ROM images now use 32 8 KB banks (256 KB) instead
  of 16 (128 KB). The FinalGROM99 supports the larger image, and the console
  ROM bank latch already uses 6-bit bank numbers. Graphics primitives and
  sprite attribute helpers moved to bank 16; their API bank declarations were
  updated so the generated API table follows them.
- The builtin editor now redraws only the edited line while typing, uses the
  F18A/PICO9918 GPU scroll (with a CPU fallback) for vertical paging, and
  reserves the bottom screen row for a status line with the filename,
  line/column, and insert/overwrite mode.
- New build and packaging scripts:
  - `scripts/gen-linkfile-m4.py` for bank layout.
  - `scripts/makeapi.py` for the API table and SDK header.
  - `scripts/patch_grom1.py` for console-ROM autoboot.
  - `scripts/api_coverage.py` for API coverage.
- The release build now compiles the ROM, support tools, SDK, and all example
  and test programs, and packages everything into `forcecmd_3.0.zip`.
- Switch to `-Os` and removal of `__packed__` from structs recovered ROM space
  and removed alignment/packing differences between the ROM and executables.

### Console ROM and banking

- Added a complete console-ROM build path with:
  - a 512 KB image layout,
  - a patch to GROM 1 that jumps to the ForceCommand entry point on power-up,
  - a console-ROM variant of the bank-switch trampoline,
  - console-ROM trampolines for KSCAN and other console services while the
    console ROM is banked out,
  - interrupt-safe entry/exit and EA5 launching,
  - `FC/BOOT` to return from a cartridge to the console-ROM build.
- Both cartridge and console-ROM images use the same API table layout, with the
  entry point at `>2000` and the API index/trampoline data word at `>2002`.

### Executables and API ABI

- API calls are inter-bank calls through a common trampoline replicated at the
  front of every ROM bank.
- The API index moved from `r0` to the fixed word `>2002`, removing a source of
  dispatch corruption when the compiler used `r0` while setting up a call.
- Banked-callable functions are limited to seven `int` arguments. APIs that need
  more parameters now take a struct pointer (for example `gfx_copy`), and
  variadic APIs were removed.
- External executable callbacks passed to `dsr_catalog` and
  `term_set_identify_hook` now run through the common trampoline with bank 0
  mapped, so they may call ForceCommand APIs. ROM callbacks remain direct calls.
- Program exit is no longer limited to returning from `main`: `fc_exit`/`exit`
  restores the saved `runExecutable` stack and returns the requested status.
- Each executable runs on its own SAMS page mapped at `0x3000`, so nested
  executables each get a full 4 KB stack and the shell's/stack caller's page is
  preserved. `fc_exit` and normal return both restore the caller's page first.
- API functions, the SDK header, and the API table are generated together, so
  the ROM and all executables must be rebuilt as a unit.

### Runtime and compiler support

- Added libgcc-compatible double/float runtime support in ROM bank 0:
  add, subtract, multiply, divide, comparisons (`<`, `<=`, `>`, `>=`, `==`,
  `!=`), integer-to-double, and double-to-integer.
- Added `memcpy` and `memset` runtime routines.
- Moved `ftoa` into the ROM and added better float formatting and
  `str_from_float`.
- `fc.ld` is generated from the ROM mapfile so executables resolve runtime
  symbols through branch-table addresses instead of hard-coded cartridge
  addresses.
- Added runtime support for the ForceCommand Expanse compiler: SAMS page mapping and
  dereferencing of 32-bit SAMS heap handles, plus a SAMS-backed `malloc`/`free`.
- Public structures are no longer packed; `DateTime.dayOfWeek` moved to the end
  of the structure.
- Public API structs are shared between the ROM, SDK, and executables, so all
  sides must be recompiled together.

### I/O and display integration

- VDP filesystem buffers are now relocatable instead of fixed addresses. Each
  successful graphics mode change reserves PAB, parameter, and file buffers and
  updates DSR/level-2/system-information users to the new addresses.
- Command history is stored in SAMS and works independently of the display
  mode; the former no-SAMS VDP history buffer was removed.
- Graphics modes reset the console hooks: terminal output becomes inert in
  bitmap/multicolor modes, scrolling is disabled, and `term_kscan` runs with
  interrupts disabled.
- CPU-buffer support was threaded through DSR, level-2, clock, TIPIMAP, XB, and
  other file-reading paths.
- Mouse pointer sprite patterns moved from VIRGIL99 into the ROM, so the TUI and
  other applications share the same normal/busy/scroll/page pointers.

### Tests and documentation

- Added 39 API test/demo programs covering all 204 API entries.
- Added the shared `apitest` harness, `scripts/api_coverage.py`, and the
  `APITEST.DSK` build target.
- Ported the bundled examples and tools (VIRGIL99, FCMENU, FTP, TELNET, etc.) to
  the v3 API and CPU-buffer I/O.
- Added `internal-docs/api-calling.md`, `graphics.md`, `tui.md`, and
  `soundplayer.md`, plus CaDD VDP and TI technical reference material.
- Updated the README with redirection/pipeline behavior, the `FC/BIN` layout,
  the console-ROM boot utility, emulator setup, and build/deploy instructions.

## API support

### Breaking changes

- The GCC API is **not source or binary compatible with ForceCommand 2.x**.
  - Legacy `fc_` prefixes were removed and names normalized to subsystem
    prefixes. The new `fc_exit` is the exception.
  - API table indices were reordered.
  - The calling convention now uses the fixed index word at `>2002`.
  - Public structures changed layout (packing removed, fields reordered).
  - `display_info` was removed; use `gfx_get_info` and `sys_info`.
- Examples of the rename pattern:
  - `fc_tputs` → `term_puts`, `fc_tputc` → `term_putc`, `fc_getstr` →
    `term_gets`, `fc_kscan` → `term_kscan`
  - `fc_vars_get`/`fc_vars_set` → `var_get`/`var_set`
  - `fc_exec` → `exec_cmd`
  - `fc_uint2str` → `str_from_uint`, `fc_uint2hex` → `hex_from_uint`,
    `fc_atoi` → `str_to_int`, `fc_htoi` → `hex_to_int`
  - `fc_tipi_mouse` → `mouse_read`, `fc_tipi_mouse_move` → `mouse_move`,
    `fc_tipi_mouse_enable` → `mouse_show`, `fc_tipi_mouse_disable` →
    `mouse_hide`
  - `fc_datetime` → `time_get`
  - `fc_detect_speech` → `speech_detect`, `fc_say_vocab`/`fc_say_data` →
    `speech_say_vocab`/`speech_say_data`
  - `fc_init_socket_buffer`/`fc_readline`/`fc_readstream` → `sockbuf_init`/
    `sockbuf_readline`/`sockbuf_readstream`
- Existing 2.x executables must be recompiled against the v3 SDK before they can
  run with a v3 ROM.

### New API areas

- **Graphics (`gfx_*`, 27 functions)**
  - Modes for TMS9918A Graphics 1/2/Multicolor, V9938/V9958 Graphics 3–7 and
    Text80, V9958 YJK, and F18A Text80×30.
  - Capability/error reporting (`GFX_OK`, `GFX_ERR_*`, capability bits) and
    `gfx_get_info`.
  - Pixels, lines, boxes, circles, ellipses, paint, vector strings (`gfx_draw`),
    page selection, and overlapping-safe `gfx_copy`.
  - Horizontal runs in lines, filled boxes, and paint spans update whole VRAM
    bytes instead of one `gfx_pset` per pixel. Contiguous bitmap interiors use
    a block fill, and a uniform GRAPHICS2/3 screen fill rewrites the pattern and
    color tables with large F18A GPU BLKCPY fills when the GPU is available.
  - Tiles and sprites, including partial sprite updates (`gfx_sprite_loc`,
    `gfx_sprite_color`, `gfx_sprite_pattern_index`, hide/enable/status).
  - F18A palette writes (`gfx_palette_set`).
- **Text UI (`tui_*`, 65 functions)**
  - Caller-provided memory pool; no ROM-side allocation.
  - Windows, borders, titles, scrolling, and window-relative output.
  - Widgets include buttons, checkboxes, labels, lists, menus, progress bars,
    text fields, and windows.
  - Dialogs: message box, confirm box, and input box.
  - Focus navigation, non-blocking event polling/dispatch, and mouse clicks.
- **Sound lists (`snd_*`, 5 functions)**
  - `snd_start`, `snd_tick`, `snd_playing`, `snd_stop`, and `snd_play` for
    VDP sound lists.
- **Mouse (`mouse_*`, 5 functions)**
  - The old `tipi_mouse_*` calls are now `mouse_read`, `mouse_move`,
    `mouse_show`, and `mouse_hide`; `mouse_set_pointer` is new.
  - Pointer styles for normal, busy, scroll, and page actions.
  - Button bits are masked to `MB_LEFT`/`MB_RIGHT`/`MB_MID`.
  - The pointer works in every F18A/PICO9918 text mode, including 40-column,
    80x24/30, and the PICO9918 80x48/60 layouts.
  - In 48/60-row modes the pointer uses unused control-character patterns so
    it does not corrupt the blank-padding glyph.
  - Pointer-row conversion accounts for the PICO9918's halved sprite Y in the
    48/60-row modes, so click and hover zones cover the whole screen.
- **SAMS**
  - Added `sams_read_page` so programs can save/restore a mapped page when
    mixing direct SAMS page use with the heap.
  - The existing alloc/free/map operations are available as
    `sams_alloc_pages`, `sams_free_pages`, and `sams_map_page`.
- **Filesystem and CPU-buffer I/O**
  - Added `dsr_scratch` and `dsr_read_cpu`; `dsr_find` replaces `find_dsr`.
  - Added `lvl2_input_cpu`, `lvl2_output_cpu`, and `lvl2_format`; `path_parse`
    replaces the old path-parsing helper.
  - The DSR, level-2, and sector capabilities remain available under the new
    names.
- **Program control**
  - Added `fc_exit` (also available as `exit`) for non-local exit with status.
  - `exec_cmd` now returns the executed command's result code.
- **TUI mouse**
  - Added `tui_mouse_enable` and `tui_mouse_disable`.
  - The pointer stays hidden after `tui_mouse_enable` until the mouse is moved
    or clicked; the first click is consumed so it cannot activate the widget
    under the centre of the screen.
  - Dialog helpers enable/disable the mouse automatically; applications using
    their own event loop can enable it explicitly.
- **VIRGIL99**
  - The browser now uses the active screen height instead of assuming 80x30.
  - It requires an 80-column text mode and refuses to start in 40-column modes.

### Smaller API changes

- `tui_win_printf` is no longer variadic. Its signature is
  `tui_win_printf(win, fmt, count, args)`.
- `var_set` now returns a `VAR_*` status code instead of printing errors.
  The shell's assignment path prints the user-facing messages.
- `hex_from_uint`, `hex_to_int`, `str_from_uint`, `str_from_basic`, and
  `str_from_float` replace and extend the old conversion helpers.
- `str_cmp`/`str_cmp_icase` now compare the first character correctly.
- The SDK header is generated into `fcsdk/fc_api.h`, which the examples and
  utilities compile against.
- `fc.ld` now provides the runtime symbols (`memcpy`, `memset`, double/float
  helpers) expected by the compiler.

## Upgrade notes

- Rebuild the ForceCommand ROM and **all** executables together. The executable
  magic is now `0xFC03` (2.x used `0xFCFC`), so v2 executables are rejected by the
  v3 loader instead of running with mismatched API dispatch. `fc.ld` provides
  the value as the symbol `fc_magic` so headers do not hardcode it.
- Rename API calls to the v3 names. A search-and-replace of the `fc_` prefix is
  not sufficient; use the generated `fc_api.h` as the reference.
- Convert any API call with more than seven arguments to a struct pointer; the
  same limit applies to callbacks.
- Recompile programs that use public structures; packing and some field orders
  changed.
- Rebuild programs that use `str_from_float`, `memcpy`, `memset`, or
  float/double arithmetic against the new SDK so they link through the generated
  `fc.ld`.
- Console-ROM users must deploy both `FCMD_0000.bin` and the patched
  `FCMDG1.bin`; `FC/BOOT` provides a way back from a cartridge.
- Cartridge images and menu entries now carry a `3`: `FCMD3C.bin`/`FCMD3G.bin`
  and `FCMD3.RPK`, with `AUTOCMD3` and `FORCE CMD3` in the cartridge menu. This
  lets a ForceCommand 3 image coexist with a ForceCommand 2 image
  (`FCMDC.bin`/`FCMDG.bin`) on the same FinalGROM99 SD card or multi-cart.
- Update the TIPI `FC` directory preserving subdirectories; bundled utilities
  and fonts now live under `FC/BIN`.
