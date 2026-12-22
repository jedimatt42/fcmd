Date and clock access. Force Command resolves a real-time clock once at boot
(TIPI's `PI.CLOCK`, a CorComp-style `CLOCK` DSR, a Kaal IDE card `IDE.TIME`,
or the Myarc RAMdisk BCD chip) and `time_get` reads through it.
