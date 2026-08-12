PHDRS
{
	code PT_LOAD FLAGS(5);
	data PT_LOAD FLAGS(6);
}
SECTIONS
{
	. = 0x40000000;
	.text : { *(.text*) } :code
	. = 0x40002000;
	.data : { *(.data) } :data
	.bss  : { *(COMMON) *(.bss); LONG(0) } :data
}
