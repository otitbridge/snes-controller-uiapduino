/* SPDX-License-Identifier: MIT */
ENTRY(updater_entry)
MEMORY {
    FLASH (rx) : ORIGIN = 0x08003800, LENGTH = 2K
    RAM (rw) : ORIGIN = 0x20000000, LENGTH = 2K
}
SECTIONS {
    .text : {
        KEEP(*(.init))
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
    } > FLASH
    .data : { *(.data .data.* .sdata .sdata.*) } > RAM AT> FLASH
    .bss (NOLOAD) : {
        *(.bss .bss.* .sbss .sbss.* COMMON)
    } > RAM
    PROVIDE(__global_pointer$ = ORIGIN(RAM) + 0x3fc);
    PROVIDE(scratchpad = ORIGIN(RAM) + 0x100);
    PROVIDE(runwordpad = ORIGIN(RAM) + 0x180);
    PROVIDE(_eusrstack = ORIGIN(RAM) + LENGTH(RAM));
    /DISCARD/ : { *(.secret_address .boot_firmware .comment) }
}
ASSERT(updater_entry == ORIGIN(FLASH), "unexpected updater entry");
ASSERT(SIZEOF(.data) == 0, "updater startup expects zero-initialized data");
ASSERT(ADDR(.bss) + SIZEOF(.bss) <= scratchpad, "USB state overlaps transfer buffer");
