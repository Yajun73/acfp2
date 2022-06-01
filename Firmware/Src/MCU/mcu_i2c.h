/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

#pragma once

#include <DioLib.h>
#include <I2cLib.h>
#include <cstddef>


// i2c dev_addr, 0x40(PCAL6416), 0x5e(AD5272), 0x60(LTC3884), 0x80(Slave MCU) 

namespace mcu {
namespace i2c {

static constexpr int I2C_TIMEOUT_IN_SECONDS = 2;
static constexpr int I2C_TRY_COUNT = 3;
static constexpr int I2C_CHIP_TRY_COUNT = 3;
static constexpr int I2C_RETURN_ERROR = -9;
static constexpr int I2C_RETURN_OK = 0;


#define          I2C0SHCON                                   (*(volatile unsigned short int *) 0x40003050)
#define          I2C1SHCON                                   (*(volatile unsigned short int *) 0x40003450)


class I2C_BasicMaster {
  public:
    I2C_BasicMaster(ADI_I2C_TypeDef *);
    int tx(const uint16_t addr, const uint8_t *datap, size_t len);
    int rx(const uint16_t addr, uint8_t *datap, size_t len);
    int rrx(const uint16_t addr, const uint16_t regaddr, uint8_t *rx_datap, size_t rx_len, int regl = 1);
    bool is_for_imc() { return _pi2c == pADI_I2C0; }

    void isr(void);
    void reset(void);
    int wait_state_ready();

  private:
    ADI_I2C_TypeDef *_pi2c;
    const uint8_t *_txp;
    int _txl;
    volatile int _txi;
    uint8_t *_rxp;
    int _rxl;
    volatile int _rxi;
    volatile int _state;
    volatile bool pmRead = false;
    uint8_t slaveAddr = 0;
    uint16_t pmRLen = 0;
};

class I2C_BasicSlave {
  public:
    I2C_BasicSlave(ADI_I2C_TypeDef *, uint16_t);

    void isr(void);
    void reset(void);    

  private:
    ADI_I2C_TypeDef *_pi2c;
    uint8_t _rx_buf[4];
    volatile int _rx_idx;
    uint8_t _tx_buf[2];
    volatile int _tx_idx;
    volatile bool writeFlag = false;
};

} // namespace i2c
} // namespace mcu

#if defined(MCU_MAIN)

extern mcu::i2c::I2C_BasicMaster i2cm0;
extern mcu::i2c::I2C_BasicMaster i2cm2;

#else

extern mcu::i2c::I2C_BasicSlave i2cs0;
extern mcu::i2c::I2C_BasicMaster i2cm2;

#endif

