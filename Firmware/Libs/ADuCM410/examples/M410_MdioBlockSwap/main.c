/*!
 *****************************************************************************
 * @file:
 * @brief:
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2019 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/

#include "ADuCM410.h"
#include "WdtLib.h"
#include "common.h"
#include "DioLib.h"
#include "MdLib.h"
#include "ClkLib.h"
#include "FeeLib.h"

#define ACTIVE_KEY1_ADDR            (0x7FFC0)
#define ACTIVE_KEY2_ADDR            (0x7FFC8)
#define INACTIVE_KEY1_ADDR          (0xFFFC0)
#define INACTIVE_KEY2_ADDR          (0xFFFC8)

#define MDIO_CMD_TRIAL_RUN_SUCCESS  (0x02)
#define MDIO_CMD_TRIAL_RUN_EXEC     (0x04)
#define MDIO_CMD_COPY               (0x08)
#define MDIO_CMD_RESET              (0x10)

#define INACTIVE_BLOCK_ADDR         (0x80000)
#define PAGES_TO_ERASE              (16)
#define PAGE_SIZE                   (8192)
#define WORDS_TO_COPY               (0x1000)

typedef struct
{
    uint32_t op;
    uint16_t data;
	  uint16_t padding;
} MDIO_FRAME_Type;

typedef enum
{
    OP_ADDRESS = 0,
    OP_WRITE,
    OP_READ,
    OP_POST_READ_INC_ADD,
} MDIO_OP_Type;

//Variables declaration
extern MDIO_FRAME_Type mdioFrame;

//Function declaration
extern void     Br512k  (void);
uint32_t        SwSta   (void);
void MdioInit(void);

MDIO_FRAME_Type mdioFrame;

void MdioInit()
{
    /* GPIO mux */
    DioCfgPin(pADI_GPIO3,PIN5,P3_5_MCK);
    DioCfgPin(pADI_GPIO3,PIN6,P3_6_MDIO);
    /* Address pins are not used */
    DioCfgPin(pADI_GPIO3,PIN0,P3_0_MDADDR0);
    DioCfgPin(pADI_GPIO3,PIN1,P3_1_MDADDR1);
    DioCfgPin(pADI_GPIO3,PIN2,P3_2_MDADDR2);
    DioCfgPin(pADI_GPIO3,PIN3,P3_3_MDADDR3);
    DioCfgPin(pADI_GPIO3,PIN4,P3_4_MDADDR4);

    MdSetup(&gMdioSetup);

}

int main(void)
{
    uint32_t    addr;
    uint64_t    data;
    uint32_t     active_key1;
    uint32_t     inactive_key1;
    uint32_t    status;
    uint32_t    mdrxd;

    WdtGo(false);

    ClkSetup(&gClkSetup);

    INIT();
    SafetyWait();

    MdioInit();

    active_key1 = ((uint32_t)*(volatile uint32_t *)ACTIVE_KEY1_ADDR);
    inactive_key1 = ((uint32_t)*(volatile uint32_t *)INACTIVE_KEY1_ADDR);

    /* If Flash is erased, initialize Key1 = 1 and Key2 = 0 */
    if ((active_key1 == 0xFFFFFFFF) && (inactive_key1 == 0xFFFFFFFF))
    {
      FeeWr(ACTIVE_KEY1_ADDR, 1);
      while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
          ;
      active_key1 = ((uint32_t)*(volatile uint32_t *)ACTIVE_KEY1_ADDR);

      FeeWr(ACTIVE_KEY2_ADDR, 0);
      while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
          ;
    }

    if (inactive_key1 > active_key1)
    {
        /* Trial run */
        MdTxd(SwSta());
        while (1)
        {
            status = pADI_MDIO->MDSTA;
            if (!(status & BITM_MDIO_MDSTA_MD_WRF))
            {
                continue;
            }

            mdrxd = MdRxd();
            switch (mdrxd)
            {
                case MDIO_CMD_TRIAL_RUN_SUCCESS:
                    /* Set other block's Key2 to 0 */
                    MdTxd(SwSta());
                    FeeWr(INACTIVE_KEY2_ADDR, 0);
                    while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
                        ;
                    break;
                case MDIO_CMD_TRIAL_RUN_EXEC:
                    /* Run above 512K */
                    Br512k();
                    MdTxd(SwSta());
                    break;
                case MDIO_CMD_RESET:
                    /* Software reset */
                    SCB->AIRCR = 0x05FA0004;
                    while (1)
                        ;
                    //break;
            }
        }
    }
    else
    {
        /* Normal run */
        MdTxd(SwSta());
        while (1)
        {           
            status = pADI_MDIO->MDSTA;
            if (!(status & BITM_MDIO_MDSTA_MD_WRF))
            {
                continue;
            }

            mdrxd = MdRxd();
            switch (mdrxd)
            {
                case MDIO_CMD_COPY:
                    MdTxd(SwSta());
                    /* Erase other block's key page */
                    FeePErs(INACTIVE_KEY1_ADDR);
                    while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
                        ;

                    /* Erase 16 pages */
                    for(addr = INACTIVE_BLOCK_ADDR; addr < INACTIVE_BLOCK_ADDR + PAGES_TO_ERASE * PAGE_SIZE; addr += PAGE_SIZE)
                    {
                        FeePErs(addr);
                        while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
                            ;
                    }
                    for (addr = 0; addr < WORDS_TO_COPY * 8; addr += 8)
                    {
                        data = *(volatile uint64_t *)addr;
                        FeeWr(INACTIVE_BLOCK_ADDR + addr, data);
                        while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
                            ;
                    }
                    data = (uint64_t)*(volatile uint64_t *)ACTIVE_KEY1_ADDR;
                    FeeWr(INACTIVE_KEY1_ADDR, data + 1);
                    while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
                        ;
                    break;
                case MDIO_CMD_RESET:
                    /* Software reset */
                    SCB->AIRCR = 0x05FA0004;
                    while (1)
                        ;

            }
         }
    }

    //return EXIT_SUCCESS;
}


#if defined(__ICCARM__)
#define __IAR_FT _Pragma("inline=forced") __intrinsic
__IAR_FT uint32_t __current_pc() {
    uint32_t res;
    __ASM volatile ("MOV PC, %0" : "=r" (res));
    return res;
  }
#endif

/* Get switch status */
uint32_t SwSta(void)
{
    uint32_t     active_key1;
    uint32_t     inactive_key1;
    uint32_t    retval = 0;

    active_key1 = ((uint32_t)*(volatile uint32_t *)ACTIVE_KEY1_ADDR);
    inactive_key1 = ((uint32_t)*(volatile uint32_t *)INACTIVE_KEY1_ADDR);

    retval += (__current_pc() >> 7) & 0xF000;
    retval += ((pADI_FLASH->FEECON1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE) >> BITP_FLASH_FEECON1_SWAPPROGRAMCODE) << 8;
    retval += ((inactive_key1 > active_key1)? 1u: 0u) << 4;
    retval += active_key1 & 0xF;

    return retval;
}


