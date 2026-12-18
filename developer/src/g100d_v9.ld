ENTRY(_start)

MEMORY {
    /* 0x05340000..0x0537FFFF (256 KiB): verified ALL-FF tail cave -> FAR pool + large BSS */
    FARPOOL (rw) : ORIGIN = 0x05340000, LENGTH = 0x40000
    /* 0x05380000..0x053EFFFF (448 KiB): A:\G100DLDR.BIN image (fixed entry 0x05380000) + remaining BSS */
    LDR (rwx)    : ORIGIN = 0x05380000, LENGTH = 0x70000
}

SECTIONS {
    .text 0x05380000 : {
        KEEP(*(.text.head))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > LDR

    .data : {
        . = ALIGN(4);
        *(.data*)
        . = ALIGN(4);
    } > LDR

    __img_end = .;

    /* Diagnostic state + smaller BSS in LDR tail */
    /* Preserve the v0.90 diagnostic ABI when text shrinks. Fail on overlap. */
    ASSERT(__img_end <= 0x053E50C0, "Image overlaps diagnostic state")
    .bss 0x053E50C0 (NOLOAD) : {
        . = ALIGN(64);
        __bss_start = .;
        KEEP(*(.bss.state))
        . = ALIGN(64);
        *plat_g100d.o(.bss* COMMON)
        *gfx.o(.bss* COMMON)
        *ui_g100d_generated.o(.bss* COMMON)
        *i18n_g100d.o(.bss* COMMON)
        *cube.o(.bss* COMMON)
        *menu_g100d_port.o(.bss* COMMON)
        . = ALIGN(64);
        __bss_end = .;
    } > LDR

    /* FAR pool (can.c 4-slot lease + 12-row band) + large BSS (can.o, feat_host.o, pages_g100d.o) */
    .far (NOLOAD) : {
        . = ALIGN(64);
        __far_start = .;
        *(.far*)
        *(.bss*)
        *(COMMON)
        . = ALIGN(64);
        __far_end = .;
    } > FARPOOL

    /DISCARD/ : {
        *(.ARM.exidx*)
        *(.ARM.extab*)
        *(.comment*)
        *(.note*)
    }
}
