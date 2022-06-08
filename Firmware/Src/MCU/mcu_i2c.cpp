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
    I2cBaud(_pi2c, 0, 90, 110);//80M/(1+0)/(90+110), 400K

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

int I2C_BasicMaster::wait_state_ready() {
    uint64_t lastTime = sys_hrc.current();
    uint64_t nowTime;
    uint64_t delta;
    while (!_state) {
        nowTime = sys_hrc.current();
        delta = nowTime > lastTime ? nowTime - lastTime : lastTime - nowTime;
        if (delta > I2C_TIMEOUT_IN_SECONDS * utils::clock::hrc::TICKS_PER_S) {
            return I2C_RETURN_ERROR;
        }
    }
    return I2C_RETURN_OK;
}
#if 0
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
#endif 
            return I2C_RETURN_ERROR;
        }
    }

    return (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
}
#endif
int I2C_BasicMaster::tx(const uint16_t addr, const uint8_t *datap, size_t len) {
    uint8_t count = 0;
loop:
    _txp = datap;
    _txl = len;
    _txi = 0;
    _state = 0;

    I2cMFifoFlush(_pi2c);

    I2cTx(_pi2c, MASTER, _txp[_txi++]);

    I2cMWrCfg(_pi2c, addr);

    if (I2C_RETURN_OK != wait_state_ready()) {

        count++;
        if (count > 2 * I2C_TRY_COUNT) {

            // _txp = nullptr;
            // _txl = 0;
            // _txi = 0;
            return I2C_RETURN_ERROR; // reset is also invalid, maybye require a reset against chip (ad5272, IMC, ...)

        } else if (count > I2C_TRY_COUNT) {

#if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
#endif
            reset();
        }
        sys_hrc.delay(1);
        goto loop;
    }
    int ret = (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
    // _txp = nullptr;
    // _txl = 0;
    // _txi = 0;
    return ret;
}

#if 0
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
#endif
            reset();
            return I2C_RETURN_ERROR;
        }
    }

    return (_txi >= _txl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
}
#endif

int I2C_BasicMaster::rx(const uint16_t addr, uint8_t *datap, size_t len) {
    uint8_t count = 0;
loop:
    _rxp = datap;
    _rxl = len;
    _rxi = 0;
    _state = 0;

    I2cMFifoFlush(_pi2c);

    I2cMRdCfg(_pi2c, addr, len, len > 256 ? 1 : 0);
    if (I2C_RETURN_OK != wait_state_ready()) {
        count++;
        if (count > 2 * I2C_TRY_COUNT) {
            // _rxp = nullptr;
            // _rxl = 0;
            // _rxi = 0;
            return I2C_RETURN_ERROR; // reset is also invalid, maybye require a reset for chip (ad5272, IMC, ...)
        } else if (count > I2C_TRY_COUNT) {
#if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
#endif
            reset();
        }
        sys_hrc.delay(1);
        goto loop;
    }
    int ret = (_rxi >= _rxl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
    // _rxp = nullptr;
    // _rxl = 0;
    // _rxi = 0;
    return ret;
}

#if 0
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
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
#endif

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

    if (I2C_RETURN_OK != wait_state_ready()) {
        count++;
        if (count > 2 * I2C_TRY_COUNT) {

            // pmRead = false;
            // slaveAddr = 0;
            // pmRLen = 0;
            // _rxp = nullptr;
            // _rxl = 0;
            // _rxi = 0;
            return I2C_RETURN_ERROR; // reset is also invalid, maybye require a reset for chip (ad5272, IMC, ...)
        } else if (count > I2C_TRY_COUNT) {

#if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_I2C_TIMEOUT_RST,1); //flag
#endif
            reset();
        }
        // sys_hrc.wait_us(1000);
        sys_hrc.delay(1);
        goto loop;
    }

    pmRead = false;
    slaveAddr = 0;
    pmRLen = 0;

    int ret = (_rxi >= _rxl) ? I2C_RETURN_OK : I2C_RETURN_ERROR;
    // _rxp = nullptr;
    // _rxl = 0;
    // _rxi = 0;
    return ret;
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
        while(_pi2c->STAT & BITM_I2C_STAT_MRXFSTA){ //RX FIFO is not empty
            if (nullptr != _rxp && _rxi < _rxl) {   //buffer is valid and not full , store FIFO data to buff
                _rxp[_rxi++] = I2cRx(_pi2c, MASTER);    
            } else {
                I2cRx(_pi2c, MASTER); // buffer is full or invalid, just clear the FIFO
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

I2CS_SETUP_t gI2CSIsrSetup;

/*I2C slave setup*/
void i2cSSetupInit() {
    gI2CSIsrSetup.slaveEn = 1;
    gI2CSIsrSetup.earlyTxReq = 1; //transmit request generated just after positive edge of SCL pulse for the direction bit
    gI2CSIsrSetup.rxDmaEn = 0;
    gI2CSIsrSetup.txDmaEn = 0;
    gI2CSIsrSetup.idFifoEn = 1;  //each slave device ID has seperate transmit FIFO
    gI2CSIsrSetup.slaveID[0] = 0x80;
    gI2CSIsrSetup.slaveID[1] = 55;
    gI2CSIsrSetup.slaveID[2] = 66;
    gI2CSIsrSetup.slaveID[3] = 77;
    gI2CSIsrSetup.address10BitEn = 0;   //7 bit address
    gI2CSIsrSetup.slaveID10bit = 0;
    //------------ Interrupt setup ----
    gI2CSIsrSetup.stopIntEn = 1; //stop interrupt enabled
    gI2CSIsrSetup.rxIntEn = 1;   // slave receive request interrupt enable
    gI2CSIsrSetup.txIntEn = 1;   //slave transmit request interrupt enable
    gI2CSIsrSetup.reStartIntEn = 1;
    gI2CSIsrSetup.stretchIntEn = 0; 
    //--------------------- Auto stretch time out --------
    gI2CSIsrSetup.autoStretchTime = 8;
    //following 3 parameters define auto stretch time period
    //Tstretch = Tuclk*(preDiv*256+highTime+lowTime)*2^autoStretchTime
    //for instance, if uclk=160Mhz, preDiv=4,highTime=230,lowTime=246,autoStretchTime=5
    //then Tstretch = 300us
    gI2CSIsrSetup.highTime = 198;
    gI2CSIsrSetup.lowTime = 199;
    gI2CSIsrSetup.preDiv = 1;
    //------------high speed mode -------------
    gI2CSIsrSetup.sclDelay = 0;
    gI2CSIsrSetup.sdaDelay = 0;//no delay between SDAOUT and SDAOEN
    //------------ General call -------
    gI2CSIsrSetup.generalCallEn = 1;   //slave support general call
    gI2CSIsrSetup.HwGeenralCallEn = 1;  //enable hardware general call
    gI2CSIsrSetup.masterAddress = 0;  //7 bit master address in general call, only used when general call enabled,
    //----------- misc -----
    gI2CSIsrSetup.txFifoUpdate = UPDATE_TXFIFO_STATUS_AT_BYTESTART; //update Tx FIFO status at the start of tx byte transmission
    gI2CSIsrSetup.thdDat = 0x32;   //hold time for SDA into device, counted from falling edge of SCL
    gI2CSIsrSetup.glitchFilter = 2;
}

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

    // I2cSFifoFlush(_pi2c, 0xF << 8);  // Flush Master FIFO

    I2cSlaveSetup(_pi2c, &gI2CSIsrSetup);
    I2cBaud(_pi2c, 0, 90, 110);//80M/(1+0)/200, 400K

    if (pADI_I2C0 == _pi2c) {
        // I2C0SIDCfg(devaddr, devaddr, devaddr, devaddr);
        // NVIC_SetPriority(I2C0S_IRQn, 3);
        NVIC_EnableIRQ(I2C0S_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        // I2C2SIDCfg(devaddr, devaddr, devaddr, devaddr);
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
        NVIC_EnableIRQ(I2C0S_IRQn);
    } else if (pADI_I2C1 == _pi2c) {
        NVIC_EnableIRQ(I2C1S_IRQn);
    } else if (pADI_I2C2 == _pi2c) {
        NVIC_EnableIRQ(I2C2S_IRQn);
    }
}

void I2C_BasicSlave::isr(void) {
    int status = I2cSta(_pi2c, SLAVE);  // read I2C0 Slave status
    // uint16_t status = _pi2c->SSTAT; //qdd

    if (status & (1 << 14 /* START Start and matching address. */)) {
    }
    if (status & (1 << 13 /* REPSTART Repeated start and matching address. */)) {
    }
    if (status & (1 << 1 /* STXUR Slave Transmit FIFO Underflow */)) {
    }
    if (status & (1 << 2 /* STXREQ Slave Transmit Request */)) {
        I2cTx(_pi2c, SLAVE, _tx_buf[_tx_idx++]);
        // _pi2c->STX = _tx_buf[_tx_idx++]; //qdd
    }
    if (status & (1 << 3 /* SRXREQ Slave Receive Request */)) {
        _rx_buf[_rx_idx++] = I2cRx(_pi2c, SLAVE);
        // _rx_buf[_rx_idx++] = (_pi2c->SRX & BITM_I2C_SRX_I2CSRX) >> BITP_I2C_SRX_I2CSRX; // qdd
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
        // if (4 <= _rx_idx) {  // write qdd?
            uint16_t regAddr = (_rx_buf[1] << 8) | _rx_buf[0];
            uint16_t val = (_rx_buf[3] << 8) | _rx_buf[2];

            if (app::debug::DDB::within(regAddr)) {
                app::debug::DDB::write(regAddr, val);
            } else if (app::msa::MSA::REG_TYPE::INVALID_REG != abc_polling.abc_within(regAddr)) {
                abc_polling.write_msa(regAddr, val);
            }

        } else if (2 == _rx_idx) {  // read
            uint16_t regAddr = (_rx_buf[1] << 8) | _rx_buf[0];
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
