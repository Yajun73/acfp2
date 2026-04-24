#pragma once

#include <cstddef>
#include "UrtLib.h"
#include <DioLib.h>


namespace mcu {
namespace uart {

static constexpr int UART_RETURN_OK = 0;
static constexpr int UART_RETURN_ERROR = 1;
// static constexpr int UART_CHIP_TRY_COUNT = 9;

class UART {
   public:
    UART(ADI_UART_TypeDef* uart);
    ~UART() = default;
    int write(const uint8_t *datap, size_t len);
    void clear_rx(uint16_t maxtimes = 10); 
    int read(uint8_t *datap, size_t len);
    void isr();
    void baud_rate(uint32_t baud);
    uint32_t baud_rate();
    // void irq_en();

   private:
    ADI_UART_TypeDef * _uart;
    const uint8_t *_txp;
    int _txl;
    int _txi;
    uint8_t *_rxp;
    int _rxl;
    int _rxi;
    int _state;
    bool timeOutEnable = true;
    static uint32_t _baud_rate; 
};



}  // namespace uart
}  // namespace mcu
extern mcu::uart::UART uart1;
