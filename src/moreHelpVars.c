#include "banks.h"
#define MYBANK BANK(17)

#include "commands.h"
#include "main.h"
#include "globals.h"
#include "moreHelpVars.h"
#include "strutil.h"
#include "terminal.h"
#include <string.h>
#include <conio.h>

static int matchcmd(char* input, char* exp) {
  char stackstr[80];
  int len = 0;
  while(exp[len] != 0) {
    stackstr[len] = exp[len];
    len++;
  }
  stackstr[len] = 0;
  return 0 == bk_strcmpi(input, stackstr);
}

static int wordlen(char* str) {
  int r=0;
  while(!(str[r] == 0 || str[r] == ' ')) {
    r++;
  }
  return r;
}

static void wraptext(char* str) {
  int i=0;
  while(str[i] != 0) {
    if (str[i] == ' ') {
      if ((1 + wherex() + wordlen(str + (i+1))) >= displayWidth) {
        bk_tputc('\n');
      } else {
        bk_tputc(str[i]);
      }
    } else {
      bk_tputc(str[i]);
    }
    i++;
  }
}

int moreHelpVars(char* tok) {
  if (matchcmd(tok, "backspace")) {
    wraptext("==BACKSPACE environment variable==\n\n"
      "BACKSPACE=<true|false>\n\n"
      "Control the FCTN-S (left arrow) key while editing a command line or a filename.\n\n"
      "true - delete the character to the left\n"
      "false - move the cursor left without deleting\n"
    );
  } else if (matchcmd(tok, "clock")) {
    wraptext("==CLOCK environment variable==\n\n"
      "CLOCK=<clock-type>\n\n"
      "Select the clock used by 'date', the display bar, and the prompt time escape.\n"
      "It is set automatically at startup when a supported clock is found.\n\n"
      "Supported values:\n"
      "- PI.CLOCK (default)\n"
      "- CLOCK\n"
      "- IDE.TIME\n"
      "- MBP\n"
    );
  } else if (matchcmd(tok, "configroot")) {
    wraptext("==CONFIGROOT environment variable==\n\n"
      "CONFIGROOT=<directory-path>\n\n"
      "Set at startup to the shared configuration directory on the first drive "
      "ForceCommand finds, for example TIPI.CONFIG.\n\n"
      "Programs can keep configuration files directly in this directory. "
      "CATMAN uses CATMAN/CFG, giving TIPI.CONFIG.CATMAN/CFG.\n"
      "The value includes the trailing dot directory separator.\n"
    );
  } else if (matchcmd(tok, "fctmp")) {
    wraptext("==FCTMP environment variable==\n\n"
      "FCTMP=<directory-path>\n\n"
      "Directory used for the temporary DV80 files passed between pipeline stages.\n"
      "Defaults to the current directory. A trailing '.' is added if missing.\n\n"
      "Files are named FCPIPE0 and FCPIPE1 and are removed when consumed or when "
      "the pipeline ends. The resolved path must fit in an environment variable "
      "value (81 characters).\n"
    );
  } else if (matchcmd(tok, "font")) {
    wraptext("==FONT environment variable==\n\n"
      "FONT=<filepath>\n\n"
      "Character set file loaded when a text screen mode is initialized.\n"
      "Defaults to TIPI.FC.FCFONT. If the file cannot be loaded, the console ROM "
      "font is used.\n"
    );
  } else if (matchcmd(tok, "pipein")) {
    wraptext("==PIPEIN environment variable==\n\n"
      "PIPEIN=<filepath>\n\n"
      "Set by pipelines to the full path of the DV80 file produced by the "
      "previous stage. Read it with '$PIPEIN', for example:\n\n"
      "dir | more\n"
      "dir | type $PIPEIN\n\n"
      "It is cleared when the pipeline finishes.\n"
    );
  } else if (matchcmd(tok, "prompt")) {
    wraptext("==PROMPT environment variable==\n\n"
      "PROMPT=<pattern>\n\n"
      "Set the command prompt text. The default pattern is:\n\n"
      "[\\c\\p]\\n$\\s\n\n"
      "Escapes:\n"
      "\\c - device CRU base in hex followed by '.'\n"
      "\\p - current path\n"
      "\\g - '>'\n"
      "\\b - backspace\n"
      "\\n - newline\n"
      "\\r - '|'\n"
      "\\s - space\n"
      "\\t - current time\n"
    );
  } else if (matchcmd(tok, "status")) {
    wraptext("==STATUS environment variable==\n\n"
      "STATUS=<exit-code>\n\n"
      "Updated after each command with its exit status. 0 means success.\n"
      "In a pipeline, STATUS holds the first nonzero stage status. External "
      "programs can set it with exit(n).\n"
    );
  } else if (matchcmd(tok, "xbaddr")) {
    wraptext("==XBADDR environment variable==\n\n"
      "XBADDR=<address>\n\n"
      "Override the GROM start address used by the 'xb' command when launching "
      "the FinalGROM XB cartridge. The value is decimal. The default is 25458 "
      "(0x6372).\n"
    );
  } else if (matchcmd(tok, "xbmod")) {
    wraptext("==XBMOD environment variable==\n\n"
      "XBMOD=<module>\n\n"
      "Override the FinalGROM module name used by the 'xb' command. The default "
      "is TIXB_G. The name is converted to upper case.\n"
    );
  } else {
    return 0;
  }
  bk_tputc('\n');
  return 1;
}
