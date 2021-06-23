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
#include "InterfaceDef.h"

#define KEY1_FLASH0_ADDR            (0x7FFC0)
#define KEY2_FLASH0_ADDR            (0x7FFC8)
#define KEY1_FLASH1_ADDR            (0xFFFC0)
#define KEY2_FLASH1_ADDR            (0xFFFC8)

#define INACTIVE_BLOCK_ADDR         (0x80000)
#define PAGE_NUM_PER_BLOCK          (64)
#define PAGE_SIZE                   (8192)
#define BLOCK_SIZE                  (512*1024)  
#define BLOCK_NUM                   (2)
#define FLASH_BLOCK0                0
#define FLASH_BLOCK1                1

#define WORDS_TO_COPY               (0x1000)    //depends on image size

/*
 uncomment this macro when testing with S1
*/
//#define FIRST_SILICON

#ifndef FIRST_SILICON
//for Second silicon, Timeout address is 0xFFFD8 before kernel swap flash.
//user code excecuted after swapped flash if needed
#define KERNEL_DLD_TIMEOUT_ADDR     (0x7FFD8+keys_info[1].block*BLOCK_SIZE)
#define SET_DLD_TIMEOUT_TO_0()  FeeWr(KERNEL_DLD_TIMEOUT_ADDR, 0);\
                                while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
#else
    #define  SET_DLD_TIMEOUT_TO_0() 
#endif



typedef struct
{
    uint32_t key1_value;    //key1 of each block
    uint32_t key2_value;    //key2 of each block
    uint32_t block; //belongs to which block
}KEY_INFO_Type;

extern KEY_INFO_Type keys_info[BLOCK_NUM];  //key information
//Variables declaration

//Function declaration
extern void     get_2block_keyinfo(void);
extern void     copy_active_image(void);
extern void     do_try_run(void);
extern void     env_clr(void);
extern void     swap_block_try_run(uint32_t reg);
extern void     image_update_main(void) __attribute__((noreturn));
extern void     delay(uint32_t t);

KEY_INFO_Type keys_info[BLOCK_NUM];

int main(void)
{

    WdtGo(false);
    ClkSetup(&gClkSetup);
    SystemInit();
    INIT();
    SafetyWait();
    __enable_irq(); //disabled when doing flash swap

    get_2block_keyinfo();   //read key information 


    /* 
        If Flash is  mass erased, initialize Key1 = 1 and Key2 = 0 in block 0
    */
    if ((keys_info[0].key1_value & keys_info[1].key1_value) == 0xFFFFFFFF)
    {
      FeeWr(KEY1_FLASH0_ADDR, 1);
      while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
          ;
      FeeWr(KEY2_FLASH0_ADDR, 0);
      while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
          ;
      get_2block_keyinfo();
      SET_DLD_TIMEOUT_TO_0();
    }
		
		DEBUG_MESSAGE("Key information:");
    DEBUG_MESSAGE("\tLow address block: %u; key1: %x; key2: %x",\
                keys_info[0].block,keys_info[0].key1_value,keys_info[0].key2_value);
    DEBUG_MESSAGE("\tHigh address block: %u; key1: %x; key2: %x",\
                keys_info[1].block,keys_info[1].key1_value,keys_info[1].key2_value);

    image_update_main();
    
}

void image_update_main()
{
    uint32_t rx;
    uint32_t status;

    interfInit();

    while (1)
    {    
        DEBUG_PIN0_TOGGLE();    
        if(interfCmdReceived()==0)
        {
            continue;  
        }

        rx = interfRx();
        switch (rx)
        {
            case CMD_DOWNLOAD:
                interfTx(CMD_DOWNLOAD);
                copy_active_image();   //copy image for later swap and try run
                break;
            case CMD_RESET:
                interfTx(CMD_RESET);
                delay(100000); //simple delay for tx complete
                /* Software reset */
                NVIC_SystemReset();
                //while (1);
            case CMD_SWAP_STATUS:
                status = pADI_FLASH->FEECON1;
                interfTx(status);
                break;
            case CMD_KEY1_STATUS:
                status = keys_info[0].key1_value;
                interfTx(status);
                break;
            case CMD_KEY2_STATUS:
                status = keys_info[0].key2_value;
                interfTx(status);
                break;
            case CMD_TRY_RUN:
                do_try_run();
                while(1);
            case CMD_NORMAL_RUN:
                //set key2 to 0
                FeeWr(KEY2_FLASH0_ADDR, 0); 
                while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);
                SET_DLD_TIMEOUT_TO_0();
                NVIC_SystemReset(); //ADI kernel will do flash swap for us if BM is low
                //while (1);

        }
    }
}

void delay(uint32_t t)
{
  for(uint32_t i=0;i<t;i++);
}

void do_try_run()
{
    uint32_t feecon1;
    env_clr();
    feecon1 = pADI_FLASH->FEECON1;
    feecon1 = feecon1 ^ BITM_FLASH_FEECON1_SWAPPROGRAMCODE; //reverse swap bit to switch to another block
    swap_block_try_run(feecon1);  //this function executed in ISRAM
}

/*
    Clear environment before do try run
    Since do try run just load PC to reset_handler instead of real software reset
*/
#define portNVIC_SYSTICK_CTRL				( ( volatile uint32_t * ) 0xe000e010 )
void     env_clr()
{
    //suspend  scheduler if RTOS used
    //vTaskSuspendAll();
    /* Stop and reset the SysTick. */
   //*( portNVIC_SYSTICK_CTRL ) = 0UL;
    
    //disable perpherals if any used

    //disable cache
   pADI_CACHE->KEY = CACHE_KEY;
   pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN; //disable cache 
   pADI_CACHE->KEY = 0;

    //clear other env for try run

}


/*
    User code running after ADI kernel executed flash swap based on keys.
    this function Read keys from flash and swap registers to know current flash swap status.
*/
void get_2block_keyinfo()
{
    uint32_t feecon1;
    feecon1 = pADI_FLASH->FEECON1;
    for(uint32_t i=0;i<BLOCK_NUM;i++)
    {
        keys_info[i].key1_value = ((uint32_t)*(volatile uint32_t *)(KEY1_FLASH0_ADDR+BLOCK_SIZE*i));
        keys_info[i].key2_value = ((uint32_t)*(volatile uint32_t *)(KEY2_FLASH0_ADDR+BLOCK_SIZE*i));
    }
    if(feecon1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE)    //alreadly swapped, active image running in block 1
    {   
        keys_info[0].block = FLASH_BLOCK1; 
        keys_info[1].block = FLASH_BLOCK0;
    }
    else    //active image running in block 0
    {
        keys_info[0].block = FLASH_BLOCK0; 
        keys_info[1].block = FLASH_BLOCK1;
    }
}

/*
    In real application, new image downloaded from host side through I2C or MDIO.
    for demonstration,this example simplified to just copy exist image in active block 
    to another block.
*/
void copy_active_image()
{
    uint32_t addr;
    uint64_t data;
    
    /* Erase pages */
    for(addr = INACTIVE_BLOCK_ADDR; addr < INACTIVE_BLOCK_ADDR + PAGE_NUM_PER_BLOCK * PAGE_SIZE; addr += PAGE_SIZE)
    {
        FeePErs(addr);
        while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
            ;
    }
    for (addr = 0; addr < WORDS_TO_COPY * 8; addr += 8) //copy image
    {
        data = *(volatile uint64_t *)addr;
        FeeWr(INACTIVE_BLOCK_ADDR + addr, data);
        while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
            ;
    }
    FeeWr(KEY1_FLASH0_ADDR + INACTIVE_BLOCK_ADDR, keys_info[0].key1_value + 1);    //udpate key1 for new image
    while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);

}







