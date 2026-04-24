#pragma once

#include <cstddef>

#include "DioLib.h"
#include "DmaLib.h"
#include "SpiLib.h"

namespace mcu {
namespace spi {

static constexpr int  SPI_TIMEOUT_IN_SECONDS = 2;
static constexpr int  SPI_TRY_COUNT = 3;
static constexpr int  SPI_RETURN_OK = 0;
static constexpr int  SPI_RETURN_ERROR = 9;

class SPI_BasicMaster {
   public:
    SPI_BasicMaster(ADI_SPI_TypeDef *spi);
    ~SPI_BasicMaster() = default;

    int tx(const uint8_t *, size_t);
    int rx(uint8_t *, size_t);
    int xic(const uint8_t *, uint8_t *, size_t); 
    void isr();
    
    int configure(uint32_t iConfig);
    uint16_t configure() { return _spi->CTL;}
    uint16_t status(void) { return _spi->STAT; }
    int baudrate(int clk_div);
    void reset();

   private:
    ADI_SPI_TypeDef *_spi;
    const uint8_t *_tx_ptr;
    size_t _tx_len;
    size_t _tx_idx;
    uint8_t *_rx_ptr;
    size_t _rx_len;
    size_t _rx_idx;
    int _state;
    bool rxTrig = false;
    int wait_state_ready();
};

}  // namespace spi
}  // namespace mcu

extern mcu::spi::SPI_BasicMaster spim0;

// extern mcu::spi::SPI_BasicMaster spim1;
extern mcu::spi::SPI_BasicMaster spim2;