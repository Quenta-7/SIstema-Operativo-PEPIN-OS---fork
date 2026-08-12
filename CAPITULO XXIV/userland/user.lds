PHDRS
{
	code PT_LOAD FLAGS(5);
	data PT_LOAD FLAGS(6);
}
SECTIONS
{
	. = 0x40000000;
	.text : { *(.text) } :code
	.data : { *(.data) *(.rodata*) } :code
	.bss  : { *(.bss) *(COMMON) } :data
}