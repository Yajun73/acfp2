/*****************************************************************************
 * Copyright (c) 2015 Rowley Associates Limited.                             *
 *                                                                           *
 * This file may be distributed under the terms of the License Agreement     *
 * provided with this software.                                              *
 *                                                                           *
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTY OF ANY KIND, INCLUDING THE   *
 * WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. *
 *                                                                           *
 *****************************************************************************/

/*****************************************************************************
 *                         Preprocessor Definitions                          *
 *                         ------------------------                          *
 * NO_STACK_INIT                                                             *
 *                                                                           *
 *   If defined, the stack pointer will not be initialised.                  *
 *                                                                           *
 * NO_SYSTEM_INIT                                                            *
 *                                                                           *
 *   If defined, the SystemInit() function will not be called. By default    *
 *   SystemInit() is called after reset to enable the clocks and memories to *
 *   be initialised prior to any C startup initialisation.                   *
 *                                                                           *
 * NO_VTOR_CONFIG                                                            *
 *                                                                           *
 *   If defined, the vector table offset register will not be configured.    *
 *                                                                           *
 * NO_WATCHDOG_DISABLE                                                       *
 *                                                                           *
 *   If defined, the watchdog will not be disabled.                          *
 *                                                                           *
 * MEMORY_INIT                                                               *
 *                                                                           *
 *   If defined, the MemoryInit() function will be called. By default        *
 *   MemoryInit() is called after SystemInit() to enable an external memory  *
 *   controller.                                                             *
 *                                                                           *
 * STACK_INIT_VAL                                                            *
 *                                                                           *
 *   If defined, specifies the initial stack pointer value. If undefined,    *
 *   the stack pointer will be initialised to point to the end of the        *
 *   RAM segment.                                                            *
 *                                                                           *
 * VECTORS_IN_RAM                                                            *
 *                                                                           *
 *   If defined, the exception vectors will be copied from Flash to RAM.     *
 *                                                                           *
 *****************************************************************************/

  .syntax unified

  .global Reset_Handler
  .global SetupSram
  .extern _vectors

  .section .init, "ax"
  .thumb_func

  .equ VTOR_REG, 0xE000ED08

#ifndef STACK_INIT_VAL
#define STACK_INIT_VAL __SRAM_segment_end__
#endif

Reset_Handler:
//  ldr r0, =SetupSram
//  blx r0
#ifndef NO_STACK_INIT
  /* Initialise main stack */
  ldr r0, =STACK_INIT_VAL
  bic r0, #0x7
  mov sp, r0
#endif

#ifndef NO_SYSTEM_INIT
  /* Initialise system */
  ldr r0, =SystemInit
  blx r0
#endif

#ifdef MEMORY_INIT
  ldr r0, =MemoryInit
  blx r0
#endif

#ifdef VECTORS_IN_RAM
  /* Copy exception vectors into RAM */
  ldr r0, =__vectors_start__
  ldr r1, =__vectors_end__
  ldr r2, =__vectors_ram_start__
1:
  cmp r0, r1
  beq 2f
  ldr r3, [r0]
  str r3, [r2]
  adds r0, r0, #4
  adds r2, r2, #4
  b 1b
2:
#endif

#ifndef NO_VTOR_CONFIG
  /* Configure vector table offset register */
  ldr r0, =VTOR_REG
#ifdef VECTORS_IN_RAM
  ldr r1, =_vectors_ram
#else
  ldr r1, =_vectors
#endif
  str r1, [r0]
#endif

  /* Jump to program start */
  b _start

  .equ SRAMCON_ADDR, 0x40065000
  .equ USERKEY_ADDR, 0x40002134
  .equ USERKEY, 0x8D5F9FEC
  .equ CACHESETUP_ADDR, 0x40044004
  .equ CACHE_KEY, 0xF123F456
  .equ CACHE_KEY_ADDR, 0x40044008
  .equ CACHE_STATUS_ADDR, 0x40044000
   
  .weak SetupSram
SetupSram:
	ldr     r4, =USERKEY_ADDR
	ldr     r5, =USERKEY
	str     r5, [r4]    // write user key
	ldr     r6, =SRAMCON_ADDR
	mov     r9, lr      // save previous lr
	bl      Disable_Cache
	str     r5, [r4]    // write user key
	mov     r2, #2      // SRAM Mode 1 (no cache, cache as SRAM)
	str     r2, [r6]
	bx      r9								

Disable_Cache:
  ldr   r0, =CACHESETUP_ADDR
  ldr   r1, [r0]
  ubfx  r2, r1, #0, #1 // get current bit0 value
  cmp   r2, #0
  beq   CacheWapDone  // cache already disabled.
  bfc   r1, #0, #1  // clear bit0
  ldr   r7, = CACHE_KEY_ADDR
  ldr   r8, = CACHE_KEY
  str   r8, [r7]  // write cache key
  str   r1, [r0]
// CacheWip:
//   ldr   r8, [r7]  // read cache status
//   ubfx  r0, r8, #0, #1  // BIT0 of cache status register ind
//   cmp   r0, #1
//   bne   CacheWip  // Cache is wapping
CacheWapDone:
//  ldr   r7, = CACHE_STATUS_ADDR
//  ldr   r8, [r7]  // read cache status
//  ubfx  r0, r8, #0, #1  // BIT0 of cache status register ind
//  cmp   r0, #0
//  bne   CacheWapDone  // Cache wapping done		
  mov   r7, #0
  mov   r8, #0
  bx    lr
      
Enable_Cache:
  ldr   r0, =CACHESETUP_ADDR
  ldr   r1, [r0]
  mov   r7, #1
  bfi   r1, r7, #0, #1  // SET bit0
  ldr   r7, = CACHE_KEY_ADDR
  ldr   r8, = CACHE_KEY
  str   r8, [r7]  // write cache key
  str   r1, [r0]
  mov   r7, #0
  mov   r8, #0
  bx    lr
