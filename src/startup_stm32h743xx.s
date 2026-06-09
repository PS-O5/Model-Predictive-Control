.syntax unified
  .cpu cortex-m7
  .fpu fpv5-d16
  .thumb

  /* Define the end of the stack (Top of 128KB DTCM: 0x20000000 + 0x20000) */
  .equ  _estack, 0x20020000

  .section .text.Reset_Handler
  .weak Reset_Handler
  .type Reset_Handler, %function
Reset_Handler:
  /* 1. Set Stack Pointer */
  ldr   sp, =_estack

  /* 2. Copy standard .data segment from Flash to RAM */
  ldr   r0, =_sdata
  ldr   r1, =_edata
  ldr   r2, =_sidata
  b     LoopCopyDataInit

CopyDataInit:
  ldr   r3, [r2], #4
  str   r3, [r0], #4
LoopCopyDataInit:
  cmp   r0, r1
  bcc   CopyDataInit

  /* 3. Zero fill the standard .bss segment */
  ldr   r2, =_sbss
  ldr   r4, =_ebss
  movs  r3, #0
  b     LoopFillZerobss

FillZerobss:
  str   r3, [r2], #4
LoopFillZerobss:
  cmp   r2, r4
  bcc   FillZerobss

  /* 4. Branch to Phase 2 C++ main() */
  bl    main

LoopForever:
  b     LoopForever

  .size Reset_Handler, .-Reset_Handler

  /* --- Minimum Cortex-M7 Vector Table --- */
  .section .isr_vector,"a",%progbits
  .type g_pfnVectors, %object
  .size g_pfnVectors, .-g_pfnVectors

g_pfnVectors:
  .word  _estack
  .word  Reset_Handler
  .word  NMI_Handler
  .word  HardFault_Handler
  .word  MemManage_Handler
  .word  BusFault_Handler
  .word  UsageFault_Handler
  .word  0
  .word  0
  .word  0
  .word  0
  .word  SVC_Handler
  .word  DebugMon_Handler
  .word  0
  .word  PendSV_Handler
  .word  SysTick_Handler
  
  /* External Interrupts (Padding omitted for brevity; standard tools 
     expect 150+ vectors here for the H7. You can fill the rest of this 
     table with Default_Handler as you implement TIM1, TIM2, and EXTI in Phase 3) */

  /* --- Default Fault Handlers --- */
  .section .text.Default_Handler,"ax",%progbits
Default_Handler:
Infinite_Loop:
  b  Infinite_Loop

  .weak NMI_Handler
  .thumb_set NMI_Handler,Default_Handler

  .weak HardFault_Handler
  .thumb_set HardFault_Handler,Default_Handler

  .weak MemManage_Handler
  .thumb_set MemManage_Handler,Default_Handler

  .weak BusFault_Handler
  .thumb_set BusFault_Handler,Default_Handler

  .weak UsageFault_Handler
  .thumb_set UsageFault_Handler,Default_Handler

  .weak SVC_Handler
  .thumb_set SVC_Handler,Default_Handler

  .weak DebugMon_Handler
  .thumb_set DebugMon_Handler,Default_Handler

  .weak PendSV_Handler
  .thumb_set PendSV_Handler,Default_Handler

  .weak SysTick_Handler
  .thumb_set SysTick_Handler,Default_Handler
