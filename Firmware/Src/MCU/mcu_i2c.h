#pragma once

#include <DioLib.h>
#include <I2cLib.h>
#include <cstddef>


// i2c dev_addr, 0x40(PCAL6416), 0x5e(AD5272), 0x60(LTC3884), 0x80(Slave MCU) 

namespace mcu {
namespace i2c {

static constexpr int I2C_TIMEOUT_IN_SECONDS = 2;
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

