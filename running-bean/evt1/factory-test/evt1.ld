ENTRY(reset)
MEMORY {
    FLASH (rx) : ORIGIN = 0, LENGTH = 4K
}
SECTIONS {
    .vectors : { KEEP(*(.vectors)) } > FLASH
    .text : { *(.text*) *(.rodata*) } > FLASH
    .ram : { *(.data*) *(.bss*) *(COMMON) } > FLASH
    ASSERT(SIZEOF(.ram) == 0, "No RAM initialization in reset()")
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) }
}
