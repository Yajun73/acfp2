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