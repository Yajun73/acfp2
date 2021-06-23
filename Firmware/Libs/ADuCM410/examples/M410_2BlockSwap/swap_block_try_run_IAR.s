;
;THIS SOFTWARE IS PROVIDED BY ANALOG DEVICES INC. ``AS IS'' AND ANY EXPRESS OR
;IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
;MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT, ARE
;DISCLAIMED. IN NO EVENT SHALL ANALOG DEVICES INC. BE LIABLE FOR ANY DIRECT,
;INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
;ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
;POSSIBILITY OF SUCH DAMAGE.

;IT IS THE RESPONSIBILITY OF THE PERSON INTEGRATING THIS CODE INTO AN APPLICATION
;TO ENSURE THAT THE RESULTING PRODUCT PERFORMS AS REQUIRED AND IS SAFE.

;YOU ASSUME ANY AND ALL RISK FROM THE USE OF THIS CODE OR SUPPORT FILE.

; Ported from the ADuCM320 software support package.

    #define FLASH_ADDR_BASE            0x40048000
    #define FEECON1_KEY_ADDR_OFFSET    0x20
    #define FEECON1_KEY_VALUE          0xF123F456
    #define FEECON1_ADDR_OFFSET        0x38
    #define CPU_VTOR_ADDR              0xE000ED08

    EXPORT swap_block_try_run

    
    SECTION ISRAM_REGION:CODE:REORDER:ROOT(2)  
    THUMB

swap_block_try_run:
	ldr.n	r1  , =FLASH_ADDR_BASE  ; 
        ldr.w   r3  , =FEECON1_KEY_VALUE
        str.n   r3  , [r1, #FEECON1_KEY_ADDR_OFFSET]  ;unlock flash key
        str.n   r0  , [r1, #FEECON1_ADDR_OFFSET]  ;do flash swap
        movs.n  r0  , #0
        str.n   r0  , [r1, #FEECON1_KEY_ADDR_OFFSET]  ;lock key

        ;clear environment before load PC 
        ldr.w    r1 , =CPU_VTOR_ADDR
        ldr.w    r2 , [r1]
        ldr.w    r4,  [r2]
        msr      msp , r4 
        mrs      r5, control		/* r5 = CONTROL. */
	    bfc      r5, #1, #1	     	/* r5 = r5 & (~2). */
	    msr      control, r5        /* USE MSP*/   
        mov.n    r2 , r0
        mov.n    r3 , r0
        mov.n    r4 , r0
        mov.n    r5 , r0
        mov.n    r6 , r0
        mov.n    r7 , r0
        mov.n    r8 , r0
        mov.n    r9 , r0
        mov.n    r10 , r0
        mov.n    r11 , r0
        mov.n    r12 , r0
        mov.n    r1  , r0
        isb
        dsb

        ;load PC for try run 
        ldr.w    pc  , [r2, #4]
loop:
        b.n loop

    END