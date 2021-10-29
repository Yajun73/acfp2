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
#include "ADuCM410.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "FreeRTOS.h"
#include "GptLib.h"
#include "IntLib.h"
#include "prj_common.h"
#include "task.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <debugio.h>

#include "app_vio.h"
#include "bd_ad527x.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "util_clock.h"
#include "util_crc.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_version.h"

#if defined(MCU_MAIN)
#include "app_ddm.h"
#include "app_debug.h"
#include "app_dip.h"
#include "app_msa.h"
#include "app_pm.h"
#include "app_polling.h"
#include "bd_ad5592.h"
#include "bd_ltc3884.h"
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "mcu_mdio.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "util_apc.h"
#include "util_log.h"
#include "util_trace_tone.h"
#elif defined(MCU_ABC)
#include "bd_ad5668.h"
#include "bd_cdmdrv.h"
#include "util_abc.h"
#endif

#include "app_odcc.h"

namespace app {
namespace odcc {

bool cb_9400(uint16_t val, uint16_t oldVal) {
    uint8_t channel = BITS(val, 15, 12);
    uint8_t map_level = BITS(val, 11, 8);
    uint8_t dm_subfield = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);

    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }

    if (action == 0) {
        return true;
    }

    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetOtnOhpDmMode_rsp_t _buf, *rsp;
        ec::dsp::canopus::IPHI_RunOtnOhpDm_rsp_t _buf1, *rsp1;

        sys_msa.internal_write_bitx(0x9400, 1, 0, 0); // clear status
        if (action == 2) {
            rsp = dsp_canopus.GetOtnOhpDmMode(channel, map_level, dm_subfield, &_buf);
            if (rsp == NULL) {
                goto err;
            }
            sys_msa.internal_write(0x9401, rsp->dm_mode);
        } else if (action == 1) {
            uint8_t dm_mode = sys_msa.internal_read(0x9401);
            if (!dsp_canopus.SetOtnOhpDmMode(channel, map_level, dm_subfield, dm_mode)) {
                goto err;
            }
        } else if (action == 3) {
            sys_msa.internal_write_bitx(0x9400, 1, 0, 2);                                                            // in progress
            sys_msa.internal_write_uint32(0x9402, 0, pdBIG_ENDIAN);                                                  // clear result
            rsp1 = dsp_canopus.RunOtnOhpDm(channel, map_level, dm_subfield, CANOPUS_IPHI_OH_DM_ACTION_OH_DM_ACTION__START, &_buf1); // run
            if (rsp1 == NULL) {
                goto err;
            }
            utils::rtos::delay(50);
            rsp1 = dsp_canopus.RunOtnOhpDm(channel, map_level, dm_subfield, CANOPUS_IPHI_OH_DM_ACTION_OH_DM_ACTION__READ, &_buf1); // read result
            if (rsp1 == NULL) {
                goto err;
            }
            if (rsp1->dm_result != CANOPUS_IPHI_OH_DM_RESULT_OH_DM_RESULT__SUCCESS) { // invalid result
                goto err;
            }
            sys_msa.internal_write_uint32(0x9402, rsp1->dm_measure, pdBIG_ENDIAN);
        }
    }
    sys_msa.internal_write_bitx(0x9400, 1, 0, 1); // successful
    return true;

err:
    sys_msa.internal_write_bitx(0x9400, 1, 0, 3); // failed
    sys_msa.write_command_error(0x9400, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9400, oldVal);
    return false;
}


} // namespace odcc
} // namespace app
