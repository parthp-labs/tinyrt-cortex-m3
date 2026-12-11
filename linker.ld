ENTRY (Reset_Handler)

MEMORY 
{
    FLASH(rx) : ORIGIN = 0x00000000, LENGTH = 256K
    SRAM(rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}

_heap_size = 4K;

SECTIONS {
    .isr_vector : 
    {
        *(.isr_vector)
    }> FLASH AT> FLASH

    .text : 
    {
        *(.text)
        *(.rodata)
        _text_end = .;
    } > FLASH AT> FLASH

    _data_la = LOADADDR(.data);

    .data :
    {
        _data_start = .;
        *(.data)
        _data_end = .;
    } > SRAM AT> FLASH

    .bss :
    {
        _bss_start = .;
        *(.bss)
        _bss_end = .;
    }

    .heap : ALIGN(8)
    {
        _heap_start = .;
        . = . + _heap_size;
        _heap_end = .;
    } > SRAM
}