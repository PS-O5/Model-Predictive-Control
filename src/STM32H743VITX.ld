/* STM32H743VITX.ld - Complete Bare-Metal Linker Script */

ENTRY(Reset_Handler)

/* Highest address of the user mode stack (End of DTCM) */
_estack = ORIGIN(DTCMRAM) + LENGTH(DTCMRAM); 

/* Minimum heap and stack sizes */
_Min_Heap_Size = 0x200;  
_Min_Stack_Size = 0x400; 

MEMORY
{
  FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 2048K
  ITCMRAM (xrw)   : ORIGIN = 0x00000000, LENGTH = 64K
  DTCMRAM (xrw)   : ORIGIN = 0x20000000, LENGTH = 128K
  RAM_D1 (xrw)    : ORIGIN = 0x24000000, LENGTH = 512K
  RAM_D2 (xrw)    : ORIGIN = 0x30000000, LENGTH = 288K
  RAM_D3 (xrw)    : ORIGIN = 0x38000000, LENGTH = 64K
}

SECTIONS
{
  /* 1. The Startup Vector Table goes first into Flash */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  /* 2. Standard Program Code and Read-Only Data */
  .text :
  {
    . = ALIGN(4);
    *(.text)           /* .text sections (code) */
    *(.text*)          /* .text* sections (code) */
    *(.glue_7)         /* glue arm to thumb code */
    *(.glue_7t)        /* glue thumb to arm code */
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;        /* define a global symbols at end of code */
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)        /* .rodata* sections (constants, strings, etc.) */
    . = ALIGN(4);
  } >FLASH

  /* --- CUSTOM TCM SECTIONS --- */

  /* 3. Instruction TCM (ITCM) - Hot Loop Execution */
  .itcm_text : ALIGN(4)
  {
    PROVIDE(_sitcm_text = .);
    *(.itcm_text)
    *(.itcm_text*)
    . = ALIGN(4);
    PROVIDE(_eitcm_text = .);
  } >ITCMRAM AT> FLASH
  
  /* Export the load address (in Flash) for the startup copy routine */
  PROVIDE(_sitcm_text_load = LOADADDR(.itcm_text));

  /* 4. Data TCM (DTCM) - High Speed Matrix Data */
  .dtcm_data : ALIGN(4)
  {
    PROVIDE(_sdtcm_data = .);
    *(.dtcm_data)
    *(.dtcm_data*)
    . = ALIGN(4);
    PROVIDE(_edtcm_data = .);
  } >DTCMRAM AT> FLASH

  /* Export the load address (in Flash) for the startup copy routine */
  PROVIDE(_sdtcm_data_load = LOADADDR(.dtcm_data));

  /* --- STANDARD DATA & BSS --- */

  /* Used by the startup to initialize standard data */
  _sidata = LOADADDR(.data);

  /* 5. Standard Initialized Data (.data) */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;        /* create a global symbol at data start */
    *(.data)           /* .data sections */
    *(.data*)          /* .data* sections */

    . = ALIGN(4);
    _edata = .;        /* define a global symbol at data end */
  } >DTCMRAM AT> FLASH

  /* 6. Standard Uninitialized Data (.bss) */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;         /* define a global symbol at bss start */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;         /* define a global symbol at bss end */
    __bss_end__ = _ebss;
  } >DTCMRAM

  /* 7. User Heap and Stack verification */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >DTCMRAM

  /* Remove information from the standard libraries */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }
}
