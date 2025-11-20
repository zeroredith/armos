ENTRY(_start)
. = 0x40200000;

SECTIONS {
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss  : { *(.bss*) }
}
