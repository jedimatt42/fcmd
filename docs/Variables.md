# ForceCommand Environment Variables

Variable names are case insensitive and may be up to 10 characters. Values may
be up to 80 characters. Set a variable by assigning it a value:

```text
NAME1=FLINSTONE
```

Use variables in commands with `$NAME` or `$(NAME)`. Substitutions are processed
before assignment, so `A=$B` stores the expanded value.

The `env` command lists all variables and their values. Command aliases are
managed with the separate [`alias`](Commands.md#aliases) command.

## System variables

### BACKSPACE

Control what FCTN-S (left arrow) does while editing a command line or a
filename.

* `true` — delete the character to the left
* `false` — move the cursor left without deleting

```text
BACKSPACE=false
```

### CONFIGROOT

The shared configuration directory, set at startup from the first drive
ForceCommand finds:

```text
CONFIGROOT=TIPI.CONFIG.
```

Programs can keep per-program configuration files or directories in this directory.
For example, CATMAN stores its settings in `CATMAN/CFG`, giving the full path
`TIPI.CONFIG.CATMAN/CFG`. The value includes the trailing dot directory
separator.

If a program only has one config file, it is recommended that it is a file in the 
config root. If a program has more than one config file, it is recommended that
the program create a directory within the CONFIGROOT and keep its files in that
directory.

### CLOCK

Select the clock used by `date`, the display bar, and the `\t` prompt escape.

Supported values:

* `PI.CLOCK` — TIPI network time (default)
* `CLOCK` — CorComp-compatible clock
* `IDE.TIME` — IDE controller running Fred Kaal's DSR
* `MBP` — MBP and MBPII real-time clock boards

ForceCommand auto-detects a clock at startup and sets `CLOCK` if it finds one.
If more than one clock is present, set the variable to choose one.

Note: MBP/MBPII support is limited and does not track the current year.

### FCTMP

The directory used for the temporary DV80 files passed between pipeline stages.
It defaults to the current directory. A trailing `.` is added if missing.
Trailing periods can be omitted in path settings.

```text
FCTMP=TIPI.TMP.
```

The temporary files are named `FCPIPE0` and `FCPIPE1`, and are removed when
consumed or when the pipeline ends. The resolved path must fit in a variable
value (80 characters).

See [Shell Features](Shell.md#pipelines) for pipelines.

### FONT

The character set file loaded when a text screen mode is initialized. The value
is a file path. If it is not set, `TIPI.FC.FCFONT` is used. If the file cannot
be loaded, the console ROM font is used.

```text
FONT=TIPI.FC.MDOSANSI
```

ForceCommand ships several fonts in `FC/BIN`, including `FCMDANSI`, `MDOSANSI`,
`MDOSFONT`, and `MSXFONT`. The [`FONT`](font.md) utility can load XB256-format
fonts and save character patterns back to a PROGRAM image file.

### PATH

The search path for scripts and external executables when a command is not a
built-in. Entries are separated by `;` and are usually device or directory
paths. A trailing period is optional.

```text
PATH=DSK5.;TIPI.BIN.;TIPI.FC.BIN;1000.DSK4.;
```

### PIPEIN

Set by pipelines to the full path of the DV80 file produced by the previous
stage. Read it with `$PIPEIN`:

```text
dir | type $PIPEIN
dir | more
```

It is cleared when the pipeline finishes.

### PROMPT

Customize the interactive command prompt. The default pattern is:

```text
[\c\p]\n$\s
```

which produces:

```text
[1100.DSK1.]
$
```

Escape codes:

| Code | Description |
| ---- | ----------- |
| `\c` | CRU base followed by `.` |
| `\p` | drive and directory, including the trailing `.` |
| `\b` | backspace |
| `\g` | greater-than symbol `>` |
| `\n` | new line |
| `\r` | pipe character `\|` |
| `\s` | space |
| `\t` | 12-hour clock with AM/PM |

Example:

```text
PROMPT=\p\g
```

produces:

```text
DSK1.>
```

### STATUS

Updated after every command with its exit status. `0` means success. In a
pipeline, `STATUS` holds the first nonzero stage status. External programs can
set it with `exit(n)`.

See [Shell Features](Shell.md#command-status).

### XBMOD

Override the FinalGROM module name used by the `xb` command. The default is
`TIXB_G`, and the name is converted to uppercase.

See [XB](Commands.md#run-xb-program).

### XBADDR

Override the GROM start address used by the `xb` command. The value is decimal.
The default is `25458` (`0x6372`), the start address of standard TI Extended
BASIC 110.

See [XB](Commands.md#run-xb-program).
