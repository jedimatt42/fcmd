# Shell Features

Beyond the commands themselves, ForceCommand provides aliases, output
redirection, pipelines, paging, command status, and history.

## Aliases

`alias <name> <value>` defines an alias. The value may contain arguments for a
built-in command or executable. Additional arguments on the command line are
appended after the alias value.

```text
alias ll dir /w
alias games cd TIPI.GAMES.
ll
```

The alias value is the rest of the line; it is not split into quoted
arguments.

`alias <name>` removes an alias, and `alias` with no arguments lists all
defined aliases.

## Output redirection

`>` replaces an existing file and `>>` appends. The target is a
DISPLAY/VARIABLE 80 file. Records break at 80 characters, line feed, carriage
return, or CRLF.

```text
dir >DSK1.DIR
echo hello >>DSK1.LOG
more DSK1.README >DSK1.COPY
```

Use `\>` for a literal `>` character. Screen output is suppressed while
redirection is active.

Only output written through the ForceCommand terminal layer is captured.
Direct screen writes, TUI, graphics, and raw VDP output are outside redirection.

`>>` requires an existing target to already be DISPLAY/VARIABLE 80.

## Pipelines

`|` runs each stage to completion. A non-final stage's output is written to a
temporary DV80 file; the next stage reads it through `$PIPEIN`.

```text
dir | type $PIPEIN
dir | type $PIPEIN >DSK1.LIST
dir /w | more
```

Set `FCTMP` to a writable directory path prefix (the current path is used by
default):

```text
FCTMP=TIPI.TMP.
dir | more
```

Temporary files are named `FCPIPE0` and `FCPIPE1` and are removed when consumed
or when the pipeline ends. Stages alternate between the two slots. Only the
final stage may use `>` or `>>`. Use `\|` for a literal pipe.

Nested pipelines are rejected, and pipelines cannot run inside an already-active
redirection. `STATUS` holds the first nonzero stage status.

## Paging with `more`

`more <filepath>` reads a DISPLAY/VARIABLE file one screen at a time. With no
file argument it reads `$PIPEIN`:

```text
more DSK1.README
dir /w | more
```

It pages to fit the current screen. Press any key for the next page, or `Q` to
stop. If output is redirected, `more` prints the whole input without pausing so
the target receives the complete text.

## Command status

Every built-in returns a status, and `STATUS` is updated after every command.
`STATUS` is `0` on success. In a pipeline it holds the first nonzero stage
status. Executables can return a status with `exit(n)`; a nonzero status also
prints `error result: n`.

Some older built-ins (notably `copy` and scripts) still return 0 after printing
an error, so pipeline status is most useful with external programs and commands
that report failures.

See [Variables](Variables.md#status) for the `STATUS` variable.

## History

`history` lists previous commands, numbered most recent first. Press the up and
down arrows, FCTN-8 (redo), or FCTN-E/FCTN-X to move through history. `!n`
recalls item `n` into the edit buffer.

History is stored in SAMS (two 4 KB pages) and works independently of the
display mode. When history is full, the oldest entry is discarded.
