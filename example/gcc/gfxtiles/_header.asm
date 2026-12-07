    REF main
    data fc_magic   ; Flag for valid Force Command binary
    data 0x8000   ; SAMS page count; bit 15 marks the extended header
    data 0x0000   ; Changes display modes; let ForceCommand restore the screen
    data main     ; program start address
    data 0x0000   ; GPU blob block - 0 means no blob
    data 0x0000   ; GPU blob length - 0 means no blob
