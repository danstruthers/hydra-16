; ****************************************************************************
; kdevroot.inc - HydraOS's root, #/ (the base's kdev.s includes this, with KDEV_ROOT): an empty directory for each mount
; point of the default namespace (/lib/namespace), so ls / and ls /dev show them, in this order.  The names after are
; those the base's kdev.s hasn't.

tree_root:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_bin,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_dev,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_env,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_lib,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_mnt,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_pc,      0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_proc,    0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_ram,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_rom,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_sd,      0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_sram,    0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_tmp,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_ask,     2,   SK_DIR,  0,         SM_READ,            0     ; (In dev: its mount points)
            SRV_ENTRY   s_gpio,    2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_i2c,     2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_mod,     2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_seg,     2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_sd,      2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_spi,     2,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_vid,     2,   SK_DIR,  0,         SM_READ,            0
            .word       0
s_lib:      .byte       "lib", 0
s_mnt:      .byte       "mnt", 0
s_pc:       .byte       "pc", 0
s_sram:     .byte       "sram", 0
s_tmp:      .byte       "tmp", 0
s_ask:      .byte       "ask", 0
s_gpio:     .byte       "gpio", 0
s_i2c:      .byte       "i2c", 0
s_spi:      .byte       "spi", 0
s_vid:      .byte       "vid", 0
