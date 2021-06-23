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

#include <cassert>

#include "app_debug.h"
#include "app_msa.h"
#include "mcu_i2c.h"
#include "bd_ltc3884.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_imc.h"
#include "util_abc.h"
#include "util_log.h"




static bool i2c0_stop = false;
static bool i2c1_stop = false;

namespace mcu {
namespace i2c {

/**
 * @brief I2C Startup
 *
 * The following steps are required to run the I2C peripheral:
 * 1. Configure the I2C clock in CLKCON1[10:8], CLKCON5[4] for I2C1, and
 * CLKCON5[3] for I2C0.
 * 2. Configure digital pins (P0.4/P0.5, P0.6/P0.7) for I2C operation via
 * the GP0CON register.
 * 3. Configure I2C registers as required for slave or master operation.
 * 4. Enable the I2C slave or master interrupt source as required.
 *
 * Note that the user should disable the internal pull-up resistors on the
 * I2C pins via the GP0PUL register when using I2C.
 */
I2CM_SETUP_t gI2CMSetup = {
    // Master configuration
    .MasterEn = 1,         // Master enable
    .competeEn = 1,        // compete for ownership
    .loopBackEn = 0,       // loopback disabled
    .rxDmaEn = 0,          // no DMA
    .txDmaEn = 0,          // no DMA
    .autoStretchTime = 9,  // enable master auto stretch
    //-----------------high speed mode -------------
    .sclDelay = 0,
    .sdaDelay = 0,
    // -----------Interrupt------------
    .rxIntEn = 1,  // receive interrupt enable
    .txIntEn = 1,  // transmit interrupt enable
    .ArbitrLostIntEn = 1,
    .NACKIntEn = 1,
    .StopIntEn = 1,
    // ----------- misc------------
    .thdDat = 50,
    .glitchFilter = 2,  // glitch width smaller than 2*UCLK will be ignored
    .txFifoUpdate = UPDATE_TXFIFO_STATUS_AT_BYTESTART,
};

I2C_BasicMaster::I2C_BasicMaster(ADI_I2C_TypeDef *pi2c)
    : _pi2c{pi2c},
      _txp{nullptr},
      _rxp{nullptr},
      _txl{0},
      _rxl{0},
      _txi{0},
      _rxi{0} {
    if (pADI_I2C0 == _pi2c) {
        DioPulPin(pADI_GPIO0, PIN4, 0);
        DioPulPin(pADI_GPIO0, PIN5, 0);
        DioCfgPin(pADI_GPIO0, PIN4, 1);
        DioCfgPin(pADI_GPIO0, PIN5, 1);
    } else if (pADI_I2C2 == _pi2c) {
        DioPulPin(pADI_GPIO0, PIN6, 0);
        DioPulPin(pADI_GPIO0, PIN7, 0);
        DioCfgPin(pADI_GPIO0, PIN6, 1);
        DioCfgPin(pADI_GPIO0, PIN7, 1);
    } else {
        assert(false);
    }

    I2cMFifoFlush(_pi2c);  // Flush Master FIFO
    I2cMasterSetup(_pi2c, &gI2CMSetup);
    // setup I2C SCL frequency
    // Uclk=160MHz, 160/1/(180+220) = 400KHz
    I2cBaud(_pi2c, 1, 90, 110);//80M/1/(90+110), 400K
    // I2cBaud(_pi2c, 1, 180, 220);//80M/1/400, 200K

    if (pADI_I2C0 == _pi2c) {
        //        NVIC_SetPriority(I2C0M_IRQn, 4);
        NVIC_EnableIRQ(I2C0M_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        //        NVIC_SetPriority(I2C1M_IRQn, 4);
        NVIC_EnableIRQ(I2C2M_IRQn);
    }
}


void I2C_BasicMaster::reset(void) {
    if (pADI_I2C0 == _pi2c) {
        NVIC_DisableIRQ(I2C0M_IRQn);
    } else if (pADI_I2C1 == _pi2c) {
        NVIC_DisableIRQ(I2C1M_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        NVIC_DisableIRQ(I2C2M_IRQn);
    }
    _pi2c->MCTL &= ~BITM_I2C_MCTL_MASEN;
    sys_hrc.wait_us(10000);
    _pi2c->SHCTL |= 1;//
    sys_hrc.wait_us(10000);
    _pi2c->MCTL |= BITM_I2C_MCTL_MASEN;
    sys_hrc.wait_us(10000);
    if (pADI_I2C0 == _pi2c) {
        //        NVIC_SetPriority(I2C0M_IRQn, 0);
        NVIC_EnableIRQ(I2C0M_IRQn);
    } else if (pADI_I2C1 == _pi2c) {
        //        NVIC_SetPriority(I2C1M_IRQn, 0);
        NVIC_EnableIRQ(I2C1M_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        //        NVIC_SetPriority(I2C2M_IRQn, 0);
        NVIC_EnableIRQ(I2C2M_IRQn);
    }
}

int I2C_BasicMaster::tx(const uint16_t addr, const uint8_t *datap, size_t len) {
    uint8_t count = 0;
    _txp = datap;
    _txl = len;
    _txi = 0;
    _state = 0;

    I2cMFifoFlush(_pi2c);

    I2cTx(_pi2c, MASTER, _txp[_txi++]);

    I2cMWrCfg(_pi2c, addr);

    uint64_t startTime = sys_hrc.current();
    while (!_state){        
        if(sys_hrc.gettime_diff(startTime) > I2C_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
            count++;
            reset();
#if defined(MCU_MAIN)
#if HAS_LOGGER
            logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_I2C_TX, count, addr);
#endif
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_I2C,1); //flag
#endif 
            return I2C_RETURN_ERROR;
        }
    }

    return (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
}

int I2C_BasicMaster::rx(const uint16_t addr, uint8_t *datap, size_t len) {
    uint8_t count = 0;
    _rxp = datap;
    _rxl = len;
    _rxi = 0;
    _state = 0;

    I2cMFifoFlush(_pi2c);

    I2cMRdCfg(_pi2c, addr, len, len > 256 ? 1 : 0);
    uint64_t startTime = sys_hrc.current();
    while (!_state){               
        if(sys_hrc.gettime_diff(startTime) > I2C_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
            count++;
            
#if defined(MCU_MAIN)
#if HAS_LOGGER
            logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_I2C_TX, count, addr);
#endif
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_I2C,1); //flag
#endif
            reset();
            return I2C_RETURN_ERROR;
        }
    }

    return (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
}

int I2C_BasicMaster::rrx(const uint16_t addr, const uint16_t regaddr,
                         uint8_t *rx_datap, size_t rx_len, int regl) {
    uint8_t count = 0;
loop:
    _rxp = rx_datap;
    _rxl = rx_len;
    _rxi = 0;
    _state = 0;
    //    i2c_busy();
    I2cMFifoFlush(_pi2c);

    pmRead = true;
    slaveAddr = addr;
    pmRLen = rx_len;
    I2cTx(_pi2c, MASTER, regaddr & 0xff);
    if (regl > 1) {
        I2cTx(_pi2c, MASTER, regaddr >> 8);
    }
    I2cMWrCfg(_pi2c, addr);

    uint64_t startTime = sys_hrc.current();
    while (!_state) {
        if(sys_hrc.gettime_diff(startTime) > I2C_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
            count++;
            
    #if defined(MCU_MAIN)
    #if HAS_LOGGER
            logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_I2C_RRX, count, addr);
    #endif
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_I2C,1); //flag
    #endif 
            pmRead = false;
            slaveAddr = 0;
            pmRLen = 0;
            reset();
            return I2C_RETURN_ERROR;
            // if (delta > 10*I2C_TIMEOUT_IN_SECONDS * utils::clock::hrc::TICKS_PER_S) return I2C_RETURN_ERROR;            
            // goto loop;
        }
    }

    pmRead = false;
    slaveAddr = 0;
    pmRLen = 0;

    return (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
}

void I2C_BasicMaster::isr(void) {
    int status = I2cSta(_pi2c, MASTER);
    int state = 0;
    if (status & (1 << 2 /* MTXREQ */)) {
        if ((nullptr != _txp) && (_txi < _txl)) {
            I2cTx(_pi2c, MASTER, _txp[_txi++]);
            if(_txi >= _txl)
                 _pi2c->MSTAT |= (1 << 2 /* MTXREQ */);
        }
        else if (pmRead) {
            pmRead = false;
            I2cMRdCfg(_pi2c, slaveAddr, pmRLen, pmRLen > 256 ? 1 : 0);
        } 
    }
    if (status & (1 << 3 /* MRXREQ */)) {
        if (_rxi >= _rxl) {
            state |= 1 << 3;
        }
#if 1
        while(_pi2c->STAT & BITM_I2C_STAT_MRXFSTA){
            if (nullptr != _rxp && _rxi < _rxl) {
                _rxp[_rxi++] = I2cRx(_pi2c, MASTER);
            }
        }
#else
        if (nullptr != _rxp && _rxi < _rxl) {
            _rxp[_rxi++] = I2cRx(_pi2c, MASTER);
        }
#endif
    }
    if (status & (1 << 4 /* NACKADDR */)) {
        state |= 1 << 4;
    }
    if (status & (1 << 5 /* ALOST */)) {
        state |= 1 << 5;
    }
    if (status & (1 << 6 /* MBUSY */)) {
    }
    if (status & (1 << 7 /* NACKDATA */)) {
        state |= 1 << 7;
    }
    if (status & (1 << 8 /* TCOMP */)) {
        state |= 1 << 8;       
    }
    if (status & (1 << 9 /* MRXOF */)) {
        if (nullptr != _rxp && _rxi < _rxl) _rxp[_rxi++] = I2cRx(_pi2c, MASTER);
    }
    if (status & (1 << 10 /* LINEBUSY */)) {
//         state |= 1 << 10;
    }
    if (status & (1 << 11 /* MSTOP */)) {
        // state |= 1 << 11;
    }
    if (status & (1 << 12 /* MTXUF */)) {
        //        if (nullptr != _txp && _txi < _txl)
        //            I2cTx(_pi2c, MASTER, _txp[_txi++]);
    }
    _state = state;
}
I2CS_SETUP_t gI2CSSetup;

/*I2C slave setup*/
void i2cSSetupInit() {
    gI2CSSetup.slaveEn = 1;
    gI2CSSetup.earlyTxReq =
        1;  // transmit request generated just after positive edge of SCL pulse
            // for the direction bit
    gI2CSSetup.rxDmaEn = 0;
    gI2CSSetup.txDmaEn = 0;
    gI2CSSetup.idFifoEn = 0;  // each slave device ID has seperate transmit FIFO
    gI2CSSetup.slaveID[0] = 0xA0;
    gI2CSSetup.slaveID[1] = 0xA1;
    gI2CSSetup.slaveID[2] = 0xA2;
    gI2CSSetup.slaveID[3] = 0xA3;
    gI2CSSetup.address10BitEn = 0;  // 7 bit address
    gI2CSSetup.slaveID10bit = 0;
    //------------ Interrupt setup ----
    gI2CSSetup.stopIntEn = 0;  // stop interrupt enabled
    gI2CSSetup.rxIntEn = 1;    // slave receive request interrupt enable
    gI2CSSetup.txIntEn = 1;    // slave transmit request interrupt enable
    gI2CSSetup.reStartIntEn = 0;
    gI2CSSetup.stretchIntEn = 0;
    //--------------------- Auto stretch time out --------
    gI2CSSetup.autoStretchTime = 8;
    // following 3 parameters define auto stretch time period
    // Tstretch = Tuclk*(preDiv*256+highTime+lowTime)*2^autoStretchTime
    // for instance, if uclk=160Mhz,
    // preDiv=4,highTime=230,lowTime=246,autoStretchTime=5 then Tstretch = 300us
    gI2CSSetup.highTime = 198;
    gI2CSSetup.lowTime = 199;
    gI2CSSetup.preDiv = 1;
    //------------high speed mode -------------
    gI2CSSetup.sclDelay = 0;
    gI2CSSetup.sdaDelay = 0;  // no delay between SDAOUT and SDAOEN
    //------------ General call -------
    gI2CSSetup.generalCallEn = 1;    // slave support general call
    gI2CSSetup.HwGeenralCallEn = 1;  // enable hardware general call
    gI2CSSetup.masterAddress = 0;  // 7 bit master address in general call, only
                                   // used when general call enabled,
    //----------- misc -----
    gI2CSSetup.txFifoUpdate =
        UPDATE_TXFIFO_STATUS_AT_BYTESTART;  // update Tx FIFO status at the
                                            // start of tx byte transmission
    gI2CSSetup.thdDat = 0x10;  // hold time for SDA into device, counted from
                               // falling edge of SCL
    gI2CSSetup.glitchFilter = 2;
}

// I2CS_SETUP_t gI2CSSetup = {
//     gI2CSSetup.slaveEn = 1,
//     gI2CSSetup.earlyTxReq = 1,  // transmit request generated just after positive edge of SCL pulse
//                         // for the direction bit
//     .rxDmaEn = 0,
//     .txDmaEn = 0,
//     .idFifoEn = 0,  // each slave device ID has seperate transmit FIFO
//     .slaveID[0] = 0xA0,
//     .slaveID[1] = 0xA1,
//     .slaveID[2] = 0xA2,
//     .slaveID[3] = 0xA3,
//     .address10BitEn = 0,  // 7 bit address
//     .slaveID10bit = 0,
//     //------------ Interrupt setup ----
//     .stopIntEn = 0,  // stop interrupt enabled
//     .rxIntEn = 1,    // slave receive request interrupt enable
//     .txIntEn = 1,    // slave transmit request interrupt enable
//     .reStartIntEn = 0,
//     .stretchIntEn = 0,
//     //--------------------- Auto stretch time out --------
//     .autoStretchTime = 8,
//     // following 3 parameters define auto stretch time period
//     // Tstretch = Tuclk*(preDiv*256+highTime+lowTime)*2^autoStretchTime
//     // for instance, if uclk=160Mhz,
//     // preDiv=4,highTime=230,lowTime=246,autoStretchTime=5 then Tstretch = 300us
//     .highTime = 198,
//     .lowTime = 199,
//     .preDiv = 1,
//     //------------high speed mode -------------
//     .sclDelay = 0,
//     .sdaDelay = 0,  // no delay between SDAOUT and SDAOEN
//     //------------ General call -------
//     .generalCallEn = 1,    // slave support general call
//     .HwGeenralCallEn = 1,  // enable hardware general call
//     .masterAddress = 0,  // 7 bit master address in general call, only
//                                    // used when general call enabled,
//     //----------- misc -----
//     .txFifoUpdate =
//         UPDATE_TXFIFO_STATUS_AT_BYTESTART,  // update Tx FIFO status at the
//                                             // start of tx byte transmission
//     .thdDat = 0x10,  // hold time for SDA into device, counted from
//                                // falling edge of SCL
//     .glitchFilter = 2,

// };

I2C_BasicSlave::I2C_BasicSlave(ADI_I2C_TypeDef *pi2c, uint16_t devaddr)
    : _pi2c{pi2c}, _rx_buf{0}, _tx_buf{0}, _rx_idx{0}, _tx_idx{0} {
    i2cSSetupInit();

    if (pADI_I2C0 == _pi2c) {
        DioPulPin(pADI_GPIO0, PIN4, 0);
        DioPulPin(pADI_GPIO0, PIN5, 0);
        DioCfgPin(pADI_GPIO0, PIN4, 1);
        DioCfgPin(pADI_GPIO0, PIN5, 1);
    } else if (pADI_I2C2 == _pi2c) {
        DioPulPin(pADI_GPIO0, PIN6, 0);
        DioPulPin(pADI_GPIO0, PIN7, 0);
        DioCfgPin(pADI_GPIO0, PIN6, 1);
        DioCfgPin(pADI_GPIO0, PIN7, 1);
    } else {
        assert(false);
    }

    I2cSFifoFlush(_pi2c, 0xF << 8);  // Flush Master FIFO

    I2cSlaveSetup(_pi2c, &gI2CSSetup);
    // setup I2C SCL frequency
    // Uclk=160MHz, 160/(180+220) = 400KHz
    I2cBaud(_pi2c, 0, 180, 220);

    if (pADI_I2C0 == _pi2c) {
        I2C0SIDCfg(devaddr, devaddr, devaddr, devaddr);
        // NVIC_SetPriority(I2C0S_IRQn, 3);
        NVIC_EnableIRQ(I2C0S_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        I2C2SIDCfg(devaddr, devaddr, devaddr, devaddr);
        // NVIC_SetPriority(I2C2S_IRQn, 3);
        NVIC_EnableIRQ(I2C2S_IRQn);
    }
}

void I2C_BasicSlave::reset(void) {
    if (pADI_I2C0 == _pi2c) {
        NVIC_DisableIRQ(I2C0S_IRQn);
    } else if (pADI_I2C1 == _pi2c) {
        NVIC_DisableIRQ(I2C1S_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        NVIC_DisableIRQ(I2C2S_IRQn);
    }
    _pi2c->SCTL &= ~BITM_I2C_SCTL_SLVEN;
    sys_hrc.wait_us(10000);
    _pi2c->SHCTL |= 1;//
    sys_hrc.wait_us(10000);
    _pi2c->SCTL |= BITM_I2C_SCTL_SLVEN;
    sys_hrc.wait_us(10000);
    if (pADI_I2C0 == _pi2c) {
        // NVIC_SetPriority(I2C0S_IRQn, 3);
        NVIC_EnableIRQ(I2C0S_IRQn);
    } else if (pADI_I2C1 == _pi2c) {
        //        NVIC_SetPriority(I2C1S_IRQn, 3);
        NVIC_EnableIRQ(I2C1S_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        //        NVIC_SetPriority(I2C2S_IRQn, 3);
        NVIC_EnableIRQ(I2C2S_IRQn);
    }
}

void I2C_BasicSlave::isr(void) {
    int status =
        I2cSta(_pi2c, SLAVE);  // read I2C0 Slave status

    if (status & (1 << 14 /* START Start and matching address. */)) {
    }
    if (status & (1 << 13 /* REPSTART Repeated start and matching address. */)) {
    }
    if (status & (1 << 1 /* STXUR Slave Transmit FIFO Underflow */)) {
    }
    if (status & (1 << 2 /* STXREQ Slave Transmit Request */)) {
        I2cTx(_pi2c, SLAVE, _tx_buf[_tx_idx++]);
    }
    if (status & (1 << 3 /* SRXREQ Slave Receive Request */)) {
        _rx_buf[_rx_idx++] = I2cRx(_pi2c, SLAVE);
        writeFlag = true;
    }
    if (status & (1 << 4 /* SRXOF Slave Receive FIFO Overflow */)) {
    }
    if (status & (1 << 5 /* NOACK Slave ACK not generated */)) {
    }
    if (status & (1 << 7 /* GCINT General Call Interrupt */)) {
    }
    if (status & (1 << 10 /* STOP Stop after start and matching address. */)) {
        if (4 == _rx_idx) {  // write
            uint16_t regAddr = (_rx_buf[1] << 8) | _rx_buf[0];
#if 0            // on-demand
            if (app::debug::DDB::DDB_BASEADDR == regAddr) {
                app::debug::DDB::_regs[0] = 0x0203; //set busy flag
            }

            if (app::debug::DDB::within(regAddr)) {
                app::debug::DDB::write(regAddr, (_rx_buf[3] << 8) | _rx_buf[2]);
            }
#else
            uint16_t val = (_rx_buf[3] << 8) | _rx_buf[2];
            if (app::debug::DDB::within(regAddr)) {
                app::debug::DDB::write(regAddr, val);
            } else if (app::msa::MSA::REG_TYPE::INVALID_REG != abc_polling.abc_within(regAddr)) {
                abc_polling.write_msa(regAddr, val);
            }
#endif
        } else if (2 == _rx_idx) {  // read
            uint16_t regAddr = (_rx_buf[1] << 8) | _rx_buf[0];
#if 0            
            if (app::debug::DDB::within(regAddr)) {
                uint16_t val = app::debug::DDB::read(regAddr);
                _tx_buf[1] = val >> 8;
                _tx_buf[0] = val & 0xFF;
            }
            // app::debug::DDB::_regs[0] = ((uint8_t)app::debug::DDB::DDB_STATUS::CMD_COMPLETED_SUCCEED << 8) |
            //            ((uint8_t)app::debug::DDB::DDB_CCS_MESSAGE::NO_SPECIFIC_MSG);
#else
            uint16_t val;
            if (app::debug::DDB::within(regAddr)) {
                val = app::debug::DDB::read(regAddr);
            } else if (app::msa::MSA::REG_TYPE::INVALID_REG != abc_polling.abc_within(regAddr)) {
                val = abc_polling.read_msa(regAddr);
            } else {
                val = 0xffff; // should not reach here!
            }
            _tx_buf[1] = val >> 8;
            _tx_buf[0] = val & 0xFF;
#endif
        }
        _tx_idx = 0;
        _rx_idx = 0;
        writeFlag = false;
        I2cSFifoFlush(_pi2c, 0xF << 8);  // Flush Master FIFO
    }
}

}  // namespace i2c
}  // namespace mcu

extern "C" {
//main
void I2C0_Master_Int_Handler() {
#if defined(MCU_MAIN)
    i2cm0.isr();
#endif
}
//slave
void I2C0_Slave_Int_Handler() {
#if defined(MCU_ABC)
    i2cs0.isr();
#endif
}
//main and slave
void I2C2_Master_Int_Handler() {
    i2cm2.isr();
}

}// end of extern "C" 
