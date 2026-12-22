#ifndef _KSCAN_H
#define _KSCAN_H 1

// Address to set the scan mode (see KSCAN_MODE_xxx defines)
/**
 * Memory-mapped keyboard scan mode register (`>8374`).
 */
#define KSCAN_MODE	*((volatile unsigned char*)0x8374)

// Address to read back the detected key. 0xFF if no key was pressed.
/**
 * Memory-mapped detected key register (`>8375`); `0xFF` when no key is pressed.
 */
#define KSCAN_KEY	*((volatile unsigned char*)0x8375)

// Address to read back the joystick X axis (scan modes 1 and 2 only)
/**
 * Memory-mapped joystick Y axis register (`>8376`), scan modes 1 and 2.
 */
#define KSCAN_JOYY	*((volatile unsigned char*)0x8376)

// Address to read back the joystick Y axis (scan modes 1 and 2 only)
/**
 * Memory-mapped joystick X axis register (`>8377`), scan modes 1 and 2.
 */
#define KSCAN_JOYX	*((volatile unsigned char*)0x8377)

// Address to check the status byte. KSCAN_MASK is set if a key was pressed
/**
 * Memory-mapped keyboard status register (`>837C`).
 */
#define KSCAN_STATUS *((volatile unsigned char*)0x837c)
// STATUS mask for new key press (vs held key)
/**
 * Status bit set when a new key press occurred.
 */
#define KSCAN_MASK	0x20

//*********************
// KSCAN modes
//*********************

/**
 * Scan mode: last mode scanned.
 */
#define KSCAN_MODE_LAST		0		// last mode scanned
/**
 * Scan mode: left side of the keyboard and joystick 1.
 */
#define KSCAN_MODE_LEFT		1		// left side of keyboard and joystick 1 (fire is a key of 18)
/**
 * Scan mode: right side of the keyboard and joystick 2.
 */
#define KSCAN_MODE_RIGHT	2		// right side of keyboard and joystick 2 (fire is a key of 18)
/**
 * Scan mode: upper-case only, TI-99/4 compatible results.
 */
#define KSCAN_MODE_994		3		// upper-case only, 99/4 compatible results
/**
 * Scan mode: Pascal key mapping.
 */
#define KSCAN_MODE_PASCAL	4		// PASCAL mapping, different control keys
/**
 * Scan mode: normal TI-99/4A BASIC mode.
 */
#define KSCAN_MODE_BASIC	5		// Normal 99/4A BASIC mode


//*********************
// Joystick return values
//*********************

/**
 * Joystick direction value for `Left`.
 */
#define JOY_LEFT	0xfc
/**
 * Joystick direction value for `Right`.
 */
#define JOY_RIGHT	0x04
/**
 * Joystick direction value for `Up`.
 */
#define JOY_UP		0x04
/**
 * Joystick direction value for `Down`.
 */
#define JOY_DOWN	0xfc

// BASIC mode 5 keyboard codes
// for 0-9, A-Z, a-z, and symbols, the standard ASCII char value is used. 
/**
 * Function-key code for FCTN-A.
 */
#define KEY_FCTN_A 124
/**
 * Function-key code for FCTN-B.
 */
#define KEY_FCTN_B 190
/**
 * Function-key code for FCTN-C.
 */
#define KEY_FCTN_C 96
/**
 * Function-key code for FCTN-D.
 */
#define KEY_FCTN_D 9
/**
 * Function-key code for FCTN-E.
 */
#define KEY_FCTN_E 11
/**
 * Function-key code for FCTN-F.
 */
#define KEY_FCTN_F 123
/**
 * Function-key code for FCTN-G.
 */
#define KEY_FCTN_G 125
/**
 * Function-key code for FCTN-H.
 */
#define KEY_FCTN_H 192
/**
 * Function-key code for FCTN-I.
 */
#define KEY_FCTN_I 63
/**
 * Function-key code for FCTN-J.
 */
#define KEY_FCTN_J 192
/**
 * Function-key code for FCTN-K.
 */
#define KEY_FCTN_K 193
/**
 * Function-key code for FCTN-L.
 */
#define KEY_FCTN_L 194
/**
 * Function-key code for FCTN-M.
 */
#define KEY_FCTN_M 195
/**
 * Function-key code for FCTN-N.
 */
#define KEY_FCTN_N 196
/**
 * Function-key code for FCTN-O.
 */
#define KEY_FCTN_O 39
/**
 * Function-key code for FCTN-P.
 */
#define KEY_FCTN_P 34
/**
 * Function-key code for FCTN-Q.
 */
#define KEY_FCTN_Q 197
/**
 * Function-key code for FCTN-R.
 */
#define KEY_FCTN_R 91
/**
 * Function-key code for FCTN-S.
 */
#define KEY_FCTN_S 8
/**
 * Function-key code for FCTN-T.
 */
#define KEY_FCTN_T 93
/**
 * Function-key code for FCTN-U.
 */
#define KEY_FCTN_U 95
/**
 * Function-key code for FCTN-V.
 */
#define KEY_FCTN_V 127
/**
 * Function-key code for FCTN-W.
 */
#define KEY_FCTN_W 126
/**
 * Function-key code for FCTN-X.
 */
#define KEY_FCTN_X 10
/**
 * Function-key code for FCTN-Y.
 */
#define KEY_FCTN_Y 198
/**
 * Function-key code for FCTN-Z.
 */
#define KEY_FCTN_Z 92
/**
 * Control-key code for CTRL-A.
 */
#define KEY_CTRL_A 129
/**
 * Control-key code for CTRL-B.
 */
#define KEY_CTRL_B 130
/**
 * Control-key code for CTRL-C.
 */
#define KEY_CTRL_C 131
/**
 * Control-key code for CTRL-D.
 */
#define KEY_CTRL_D 132
/**
 * Control-key code for CTRL-E.
 */
#define KEY_CTRL_E 133
/**
 * Control-key code for CTRL-F.
 */
#define KEY_CTRL_F 134
/**
 * Control-key code for CTRL-G.
 */
#define KEY_CTRL_G 135
/**
 * Control-key code for CTRL-H.
 */
#define KEY_CTRL_H 136
/**
 * Control-key code for CTRL-I.
 */
#define KEY_CTRL_I 137
/**
 * Control-key code for CTRL-J.
 */
#define KEY_CTRL_J 138
/**
 * Control-key code for CTRL-K.
 */
#define KEY_CTRL_K 139
/**
 * Control-key code for CTRL-L.
 */
#define KEY_CTRL_L 140
/**
 * Control-key code for CTRL-M.
 */
#define KEY_CTRL_M 141
/**
 * Control-key code for CTRL-N.
 */
#define KEY_CTRL_N 142
/**
 * Control-key code for CTRL-O.
 */
#define KEY_CTRL_O 143
/**
 * Control-key code for CTRL-P.
 */
#define KEY_CTRL_P 144
/**
 * Control-key code for CTRL-Q.
 */
#define KEY_CTRL_Q 145
/**
 * Control-key code for CTRL-R.
 */
#define KEY_CTRL_R 146
/**
 * Control-key code for CTRL-S.
 */
#define KEY_CTRL_S 147
/**
 * Control-key code for CTRL-T.
 */
#define KEY_CTRL_T 148
/**
 * Control-key code for CTRL-U.
 */
#define KEY_CTRL_U 149
/**
 * Control-key code for CTRL-V.
 */
#define KEY_CTRL_V 150
/**
 * Control-key code for CTRL-W.
 */
#define KEY_CTRL_W 151
/**
 * Control-key code for CTRL-X.
 */
#define KEY_CTRL_X 152
/**
 * Control-key code for CTRL-Y.
 */
#define KEY_CTRL_Y 153
/**
 * Control-key code for CTRL-Z.
 */
#define KEY_CTRL_Z 154
/**
 * Left arrow key.
 */
#define KEY_LEFT 8
/**
 * Right arrow key.
 */
#define KEY_RIGHT 9
/**
 * Down arrow key.
 */
#define KEY_DOWN 10
/**
 * Up arrow key.
 */
#define KEY_UP 11
/**
 * Delete key (FCTN-1).
 */
#define KEY_DELETE 3
/**
 * Insert key (FCTN-2).
 */
#define KEY_INSERT 4
/**
 * Erase key (FCTN-3).
 */
#define KEY_ERASE 7
/**
 * Begin key.
 */
#define KEY_BEGIN 14
/**
 * Proceed key.
 */
#define KEY_PROCD 12
/**
 * AID key (FCTN alone).
 */
#define KEY_AID 1
/**
 * Break key (FCTN-4).
 */
#define KEY_BREAK 2
/**
 * Redo key.
 */
#define KEY_REDO 6
/**
 * Back/escape key (FCTN-9).
 */
#define KEY_BACK 15
/**
 * Space key.
 */
#define KEY_SPACE 0x20
/**
 * Tilde key.
 */
#define KEY_TILDE 0x7E
/**
 * Enter key.
 */
#define KEY_ENTER 13
/**
 * Quit key (alias for `KEY_CTRL_Q`).
 */
#define KEY_QUIT KEY_CTRL_Q
/**
 * Tab key (alias for `KEY_CTRL_I`).
 */
#define KEY_TAB KEY_CTRL_I
/**
 * Escape key (alias for `KEY_BACK`).
 */
#define KEY_ESC KEY_BACK


#endif
