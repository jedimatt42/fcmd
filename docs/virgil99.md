# VIRGIL99

TI-99/4A Gemini Protocol Browser

* Gemini Protocol Project => https://gemini.circumlunar.space/

## About

This is a text mode browser for the text friendly `gemini` protocol over TLS. 

## Requirements

* TI-99/4A
* SAMS
* An 80-column display: V9938/V9958, F18A, or PICO9918
* TIPI
* USB mouse connected to TIPI
* ForceCommand 3.0

VIRGIL99 uses the active screen height instead of assuming 80×30, and refuses
to start in 40-column modes.

## Usage

```
VIRGIL99 gemini://gemini.circumlunar.space/
```

This will open the gemini url given, and display the page.

