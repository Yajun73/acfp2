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

/**
 * @brief M200C-L, Inphi's low power, SD-FEC compatible coherent DSP.
 *
 */

#pragma once

#include "prj_common.h"

#include "app_msa.h"
#include "app_debug.h"
#include "app_vio.h"
#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_debug.h"
#include "util_rtos.h"
#include <stdint.h>


#define DSP_MUTEX_EN    1
#define API_DELAY_EN    1

#define WAIT osWaitForever
#define NOWAIT 0
#define DSP_API_COMMAND_SUCCESS 0

#define HIGHLEVEL_WAIT_IN_SEC   3      

#define DSP_TYPE_CANOPUS    0
#define DSP_TYPE_DENEB      1

#define HOST_PAM4           0
#define HOST_NRZ            1

#define DSP_PATH_INGRESS           1
#define DSP_PATH_EGRESS            2

namespace ec {
namespace dsp {

using U32 = uint32_t;
using U16 = uint16_t;
using U8 = uint8_t;



static constexpr U16 DSP_FRAME_TX_POS_LENGTH = 0;
static constexpr U16 DSP_FRAME_TX_SIZ_LENGTH = 2; // word, 2-bytes
static constexpr U16 DSP_FRAME_TX_POS_COMMAND = 2;
static constexpr U16 DSP_FRAME_TX_SIZ_COMMAND = 1; // byte
static constexpr U16 DSP_FRAME_TX_POS_TAG = 3;
static constexpr U16 DSP_FRAME_TX_SIZ_TAG = 1; // byte
static constexpr U16 DSP_FRAME_TX_POS_MAXRESP = 4;
static constexpr U16 DSP_FRAME_TX_SIZ_MAXRESP = 2; // byte
static constexpr U16 DSP_FRAME_TX_POS_PARAM = 6;
static constexpr U16 DSP_FRAME_TX_SIZ_PARAM = 4; // byte

static constexpr U16 DSP_FRAME_RX_POS_LENGTH = 0;
static constexpr U16 DSP_FRAME_RX_SIZ_LENGTH = 2; // word, 2-bytes
static constexpr U16 DSP_FRAME_RX_POS_STATUS = 2;
static constexpr U16 DSP_FRAME_RX_SIZ_STATUS = 1; // byte
static constexpr U16 DSP_FRAME_RX_POS_TAG = 3;
static constexpr U16 DSP_FRAME_RX_SIZ_TAG = 1; // byte
static constexpr U16 DSP_FRAME_RX_POS_PARAM = 4;
static constexpr U16 DSP_FRAME_RX_SIZ_PARAM = 4; // byte

enum opcode {
    REG_READ_ADDR_TRANS_OR_WRITE = 1,   // register level read, send target addr
                                        // to DSP; register level write
    HL_REQUEST,                         // api level write, send to DSP
    REG_READ_OUT,                       // reggister level read, DSP feedback result process
    POLLING,                            // polling DSP status
    HL_RESPONSE,                        // Response
};

enum dsp_mode { CANOPUS_MODE_200G_QPSK = 0,
                CANOPUS_MODE_200G_16QAM_PS,
                CANOPUS_MODE_400G_16QAM_SDFEC,
                CANOPUS_MODE_400G_16QAMps_67Gbd,
                CANOPUS_MODE_400G_16QAMps_69Gbd,
                CANOPUS_MODE_400G_16QAM_ZR_400GE, 
                CANOPUS_MODE_400G_16QAM_ZR_4x100GE,
                CANOPUS_MODE_300G_16QAMps,
                DENEB_MODE_400G_16QAM_ZR = 16,
                DENEB_MODE_100G_QPSK_OpenZR_Plus,
                DENEB_MODE_200G_QPSK_OpenZR_Plus,
                DENEB_MODE_300G_8QAM_OpenZR_Plus,
                DENEB_MODE_400G_16QAM_OpenZR_Plus,
                DENEB_MODE_100G_QPSK_OpenRoadm,
                DENEB_MODE_200G_16QAM_OpenRoadm,
                DENEB_MODE_200G_QPSK_OpenRoadm,
                DENEB_MODE_300G_8QAM_OpenRoadm,
                DENEB_MODE_400G_16QAM_OpenRoadm,
                MODE_MAX,
                };
#if 0
enum canopus_signal_type { 
                ST_DISABLE = 0, 
                ST_OTL,
                ST_FLEXO, 
                ST_100GEBA,
                ST_100GEBJSR,
                ST_100GEBJLR, 
                ST_400GE,
                MAX,
                };
enum deneb_signal_type { 
                ST_DISABLE = 0, 
                ST_OTL,
                ST_FLEXO, 
                ST_100GEBA,
                ST_100GEBJSR,
                ST_100GEBJLR, 
                ST_400GE,
                ST_FLEXO_LITE,
                MAX,
                };
#endif

bool dsp_is_ready();
void dsp_bring_up();
void dsp_power_up();
void dsp_power_down();
int dsp_state(void);
void reset_state();
void avs();

class DSP {
  public:
    static constexpr U32 SPI_TIMEOUT = 100;
    static constexpr U8 DSP_READ = 0x00;
    static constexpr U8 DSP_WRITE = 0x01;

    DSP(mcu::spi::SPI_BasicMaster &, utils::rtos::mutex &, mcu::gpio::ID);

    bool res_acquire(uint32_t timeout);
    void res_release();

    inline __attribute__((always_inline)) int state(void) { return state_; }
    void state(uint8_t state);
    inline __attribute__((always_inline)) void reset_state() { state(0); }
    inline __attribute__((always_inline)) bool isReady() { return 9 == state(); }

    void bringup_registerlevel_write(uint32_t addr, uint32_t val);
    void registerlevel_write(uint32_t addr, uint32_t val);
    void registerlevel_write_bits(uint32_t addr, uint32_t mask, uint32_t val); 
    void registerlevel_BurstWrite(uint32_t addr, uint16_t byteNum, uint8_t *src);

    void registerlevel_SendReadAddress(uint32_t addr);
    uint32_t registerlevel_ReadOut(void);
    uint32_t registerlevel_read(uint32_t addr);
    
    void registerlevel_BurstReadAddrSend(uint32_t addr, uint16_t byteNum);
    void registerlevel_BurstReadOut(uint16_t byteNum, uint8_t *result);  
    void registerlevel_BurstRead(uint32_t addr, uint16_t byteNum, uint8_t *result);
        
    uint16_t poll_transaction(void);
    void wait_voltage_get_steady(app::vio::AIN::ID id, app::vio::DIO::ID en_id, float min, float max);

    // virtual void dsp_bring_up();
    void dsp_power_up();
    void dsp_power_down();
    bool fw_download_via_hostspi();
    // uint8_t step_start_dsp();
    // virtual uint8_t step_config_dsp();
    // virtual bool echo_test();

  protected:
    int state_;
    mcu::spi::SPI_BasicMaster &_spi;
    utils::rtos::mutex &_mutex;
    mcu::gpio::Pin _cs;

    int tx(const uint8_t *data, size_t len);
    int rx(uint8_t *data, size_t len);

    bool wait_registerlevel();
};

} // namespace dsp
} /* namespace ec */
