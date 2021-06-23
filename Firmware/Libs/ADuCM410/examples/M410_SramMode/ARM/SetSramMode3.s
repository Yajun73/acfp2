
SRAMCON_ADDR          EQU      0x40065000
USERKEY_ADDR          EQU      0x40002134
USERKEY               EQU      0x8D5F9FEC
CACHESETUP_ADDR       EQU      0x40044004
CACHE_KEY             EQU      0xF123F456
CACHE_KEY_ADDR        EQU      0x40044008
CACHE_STATUS_ADDR     EQU      0x40044000
	   
		
		EXPORT    SetupSram
		AREA    |.text|, CODE, READONLY
                THUMB

SetupSram
        LDR     R4, =USERKEY_ADDR
        LDR     R5, =USERKEY
        STR     R5, [R4]        ;write user key
        LDR     R6, =SRAMCON_ADDR
        MOV     R9, LR			;save previous lr
        BL      Disable_Cache
        STR     R5, [R4]     ;write user key
        MOV     R2, #3       ;SRAM0 as system sram, cache as SRAM
        STR     R2, [R6]
		BX      R9
		
		
Disable_Cache
        LDR   R0, =CACHESETUP_ADDR
        LDR   R1, [R0]
        UBFX  R2, R1, #0, #1 ;get current bit0 value
        CMP   R2, #0
        BEQ   CacheWapDone   ; cache already disabled.
        BFC   R1, #0, #1  ;clear bit0
        LDR   R7, = CACHE_KEY_ADDR
        LDR   R8, = CACHE_KEY
        STR   R8, [R7]     ;write cache key
        STR   R1, [R0]
        LDR   R7, = CACHE_STATUS_ADDR
CacheWip
        LDR   R8, [R7]	;read cache status
        UBFX  R0, R8, #3, #1	;BIT3 of cache status register ind
        CMP   R0, #1
        BNE   CacheWip  	; Cache is wapping
CacheWapDone
        LDR   R8, [R7]	;read cache status
        UBFX  R0, R8, #3, #1	;BIT3 of cache status register ind
        CMP   R0, #0
        BNE   CacheWapDone  	; Cache wapping done		
        MOV   R7, #0
        MOV   R8, #0
        BX    LR
      
Enable_Cache
        LDR   R0, =CACHESETUP_ADDR
        LDR   R1, [R0]
        MOV   R7, #1
        BFI   R1, R7, #0, #1  ;SET bit0
        LDR   R7, = CACHE_KEY_ADDR
        LDR   R8, = CACHE_KEY
        STR   R8, [R7]     ;write cache key
        STR   R1, [R0]
        MOV   R7, #0
        MOV   R8, #0
        BX    LR
		
		ALIGN
		
		END