# Scripting

Scripts are sequences of ForceCommand commands in a DISPLAY/VARIABLE 80 text
file. Run a script by entering its name when it is on `PATH`, or by entering its
fully qualified path. Scripts may run other scripts and return to the caller
when the nested script finishes.

`PATH` is a `;`-separated list of device and directory paths searched for
scripts and external executables. By default `PATH` is not set. Path entries
are usually device or directory names ending in `.`, but the trailing period is
optional.

```text
PATH=TIPI.BIN.;DSK5.
```

Script names are case sensitive, and a built-in command name takes precedence
over a script of the same name.

## Comments

Lines beginning with `REM` or `::` are ignored. `REM` must be the first word on
the line and is case insensitive. `::` may be followed by any text.

```text
REM This is a comment
:: This is also a comment
```

## Labels and goto

A label starts with a colon, matching MS-DOS:

```text
:name
```

Branch to it with `goto name`. The old trailing-colon form (`name:`) is no
longer supported.

## Conditionals

`if` evaluates an expression and runs the rest of the line when it is true:

```text
if <expr> then <command>
```

The expression syntax is:

```text
[not] <lvalue> <operator> <rvalue>
```

`lvalue` and `rvalue` are strings that may contain variable references, and the
supported operator is `==`.

## Variables

Variables may be used in any command with `$NAME`, or `$(NAME)` when the name
needs to be separated from following text. Substitutions and escapes are
processed before an assignment, so `A=$B` stores the expanded value.

```text
NAME1=FLINSTONE
echo $NAME1
echo $(NAME1)A99
```

See [Variables](Variables.md) for the system variables and prompt escapes.

## Example

This script sets the colors, displays a prompt, reads a key, and branches to a
label based on the key:

```text
color 1 7
cls
:BEGIN
echo How are you? 1: happy, 2: sad
readkey K
if $K == 1 then goto HAPPY
if $K == 2 then goto SAD
echo Now I am mad
goto BEGIN
:HAPPY
echo Glad to hear that!
goto BEGIN
:SAD
echo Sorry to hear that.
goto BEGIN
```

Press FCTN-4 (Ctrl-C/Break) or Alt-4 to break out of a running script.

## AUTOCMD - running a script on startup

If the first device on the system has a file named `AUTOCMD`, ForceCommand runs
it immediately instead of displaying the title screen and playing the startup beeps.

The `drives` command lists devices in their search order. The first device in
that list is where `AUTOCMD` must reside.

Use `f18a` in `AUTOCMD` to select F18A mode on a V9938/F18A hybrid card.

## Script example: a menu

This example can be saved to a DISPLAY/VARIABLE 80 file and run from
ForceCommand. It shows colors, variables, ANSI escape sequences, key input,
conditionals, labels, cartridge switching, EA5 loading, TIPI mappings, and
looping:

```text
color 1 7
cls
CLA=2
CLB=25
CLC=50
echo \e[2;20HJedimatt's TI-99/4A
echo \e[4;$(CLA)HX - Extended Basic
echo \e[6;$(CLA)HF - fbForth
echo \e[8;$(CLA)HT - Telnet
echo \e[4;$(CLB)HP - Parsec
echo \e[6;$(CLB)HD - Tunnels of Doom
echo \e[8;$(CLB)HC - Old Dark Caves
echo \e[4;$(CLC)HA - TI Artist Plus
echo \e[20;$(CLC)HQ - Quit
:INPUT
echo /n \e[24;1H
readkey K
if $(K) == X then fg99 TIXB_G
if $(K) == F then goto LFB
if $(K) == T then load TIPI.NET.TELNET
if $(K) == P then load TIPI.GAMES.EA5.PARSEC1
if $(K) == D then goto TOD
if $(K) == A then goto ARTIST
if $(K) == C then goto CAVES
if $(K) == Q then goto END
goto INPUT

:LFB
tipimap DSK1 TIPI.FB4TH210
fg99 FBFORTH

:TOD
tipimap DSK1 TIPI.GAMES.TOD
load TIPI.GAMES.TODM.TOD:1

:ARTIST
tipimap DSK1 TIPI.DISKS.INSCEBOT
fg99 TIXB_G

:CAVES
tipimap DSK1 TIPI.DISKS.CAVES
fg99 TIXB_G

:END
color 15 4
cls
ver
```
