# TELNET

## Syntax

`telnet <hostname> [port]`

## Examples

```text
telnet thekeep.net 23
```

## Description

Opens a TELNET session to a given host. Supports ANSI terminal features based
on the current display mode.

An 80-column display (V9938/V9958, F18A, or PICO9918) is required for full ANSI
support.

While connected, press FCTN-7(AID) to display operational menu. From there you can CTRL-Q to quit, or FCTN-9 (back) to return to the terminal session.


