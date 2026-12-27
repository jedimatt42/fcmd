#ifndef _MAIN_H
#define _MAIN_H 1


#define APP_VER "3.0.0"

/* ForceCommand executable header magic: 0xFC00 | major version. */
#define FC_EXE_MAGIC 0xFC03

void cartmain();
void initGlobals();
void sleep(int jiffies);
void titleScreen();
void checkBackspaceVar();

inline void reboot() {
  __asm__(
    "blwp @>0000"
  );
}

#endif
