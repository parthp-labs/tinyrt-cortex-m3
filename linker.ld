ENTRY (Reset_Handler)

MEMORY 
{
    FLASH(rx) : ORIGIN = 0x00000000, LENGTH = 256K
    SRAM(rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}

_heap_size = 4K;
_stack_size = 4K;

_stack_region_start = ORIGIN(SRAM) + LENGTH(SRAM) - _stack_size;

SECTIONS {
    .isr_vector : 
    {
        *(.isr_vector)
    }> FLASH AT> FLASH

    .text : 
    {
        *(.text)
        *(.rodata)
        . = ALIGN(4);
        _text_end = .;
    } > FLASH AT> FLASH

    _data_la = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _data_start = .;
        *(.data)
        . = ALIGN(4);
        _data_end = .;
    } > SRAM AT> FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > SRAM

    .heap ALIGN(8) (NOLOAD):
    {
        _heap_start = .;
        . = . + _heap_size;
        _heap_end = .;
    } > SRAM

    .stack _stack_region_start (NOLOAD) :
    {
        _stack_bottom = .;
        . = . + _stack_size;
        _stack_top = .;
    } > SRAM

    ASSERT(_heap_end <= _stack_bottom,
           "SRAM overflow: heap overlaps stack")
}