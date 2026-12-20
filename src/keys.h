#ifndef _KEYS_H
#define _KEYS_H 1

/* Key codes used by ForceCommand's editor, TUI, and utilities. The TI-99/4A has
   no END key, so CTRL-S and CTRL-D stand in for BEGIN and END (they sit under
   the left and right arrow keys). CTRL-E and CTRL-X page up and down, which
   pairs with FCTN-E and FCTN-X for UP and DOWN. */

#define KEY_AID 1
#define KEY_BREAK 2
#define KEY_DELETE 3
#define KEY_INSERT 4
#define KEY_REDO 6
#define KEY_ERASE 7
#define KEY_LEFT 8
#define KEY_RIGHT 9
#define KEY_DOWN 10
#define KEY_UP 11
#define KEY_PROCD 12
#define KEY_ENTER 13
#define KEY_BACK 15
#define KEY_SPACE 32
#define KEY_TILDE 126
#define KEY_CTRL_C 131
#define KEY_CTRL_D 132
#define KEY_CTRL_E 133
#define KEY_CTRL_J 138
#define KEY_QUIT 145
#define KEY_CTRL_R 146
#define KEY_CTRL_S 147
#define KEY_CTRL_X 152
#define KEY_SAVE 151

#define KEY_ESC KEY_BACK

#endif
