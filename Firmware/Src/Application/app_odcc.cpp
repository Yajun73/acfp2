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
#include "app_cdb.h"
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

// using namespace ec::dsp;

namespace app {
namespace odcc {

int16_t GetfloatExponent(float num, float *mantissa)
{
   int exp=0;
   if (num<0.) num=-num;
   if(num == 0.0) return 0;
   if (num<10 && num>=1.) return 0;
   if (num>=10) {
      while (num>=10.) {
         exp++;
         num/=10.;
      }
   } else {
      while (num<1.) {
         exp--;
         num*=10.;
      }
   }
   *mantissa = num;
   return exp;
}

uint16_t reg_val_from_exponent_odcc(float val) {
    float mantissa = 0.0f;
    int16_t exp = GetfloatExponent(val, &mantissa);
    uint16_t reg_val = 0;
    if(abs(exp)<=31) {
        if(exp < 0) {
            reg_val |= (1<<15); //bit 15
        }
        reg_val |= (abs(exp) & 0x1f) << 10; //bit 14-10

        reg_val |= (uint16_t)(mantissa *10) & 0x3ff; //bit 9-0, unit 0.1
    }
    return reg_val;
}

float exponent_from_reg_val_odcc(uint16_t reg_val) {

    float mantissa = (reg_val & 0x3ff)/10;
    int exp_polarity = 1;
    if (reg_val >> 15 &0b1) {
        exp_polarity = -1;
    }  
    int exp = exp_polarity * ((reg_val >> 10) & 0x1f);
    float exponent = mantissa * pow(10.0f, (float)exp);
    return  exponent;
}

uint16_t getRegMask(uint16_t addr) {
    uint16_t mask = 0;
    if (addr == 0x9400 || addr == 0x9404 || addr == 0x9415 || addr == 0x9426 ||addr == 0x9464) {
        return 0x0003;
    } else if (addr == 0x9445) {
        return 0x000F;
    } else if ( addr == 0x9446
        || (addr >=0x9402 && addr <=0x9403)
        || (addr >=0x9427 && addr <=0x942E)
        || (addr >=0x942F && addr <=0x9436)
        || (addr >=0x9441 && addr <=0x9442)
        || (addr >=0x9466)) {
        return 0xFFFF;
    } else if (addr == 0x9463) {
        return 0xFF00;
    }
    return 0;
}

uint8_t get_canopus_map_level(uint8_t odcc_map_level) {
    if (odcc_map_level == 0) {
        return CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_HOST;
    } else if (odcc_map_level == 1) {
        return CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_LINE;
    } else if (odcc_map_level == 2) {
        return CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_MAP1;
    } else if (odcc_map_level == 3) {
        return CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_MAP2;
    } else {
        return 0xFF; // unsupported
    }
}

bool cb_9400(uint16_t val, uint16_t oldVal) {
    uint8_t channel = BITS(val, 15, 12);
    uint8_t map_level = BITS(val, 11, 8);
    uint8_t dm_subfield = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);

    if (channel > 4 || map_level > 5 || dm_subfield > 6) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x9400, 1, 0, ODCC_CMD_IN_PROGRESS);
    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetOtnOhpDmMode_rsp_t _buf, *rsp;
        ec::dsp::canopus::IPHI_RunOtnOhpDm_rsp_t _buf1, *rsp1;
        if ((map_level = get_canopus_map_level(map_level)) == 0xFF) {
            goto err;
        }
        if (action == ODCC_ACTION_GET) {
            rsp = dsp_canopus.GetOtnOhpDmMode(channel, map_level, dm_subfield, &_buf);
            if (rsp == NULL) {
                goto err;
            }
            sys_msa.internal_write(0x9401, rsp->dm_mode);
        } else if (action == ODCC_ACTION_SET) {
            uint8_t dm_mode = sys_msa.internal_read(0x9401);
            if (!dsp_canopus.SetOtnOhpDmMode(channel, map_level, dm_subfield, dm_mode)) {
                goto err;
            }
        } else if (action == 3) {
            sys_msa.internal_write_uint32(0x9402, 0, pdBIG_ENDIAN);                                                                 // clear result
            rsp1 = dsp_canopus.RunOtnOhpDm(channel, map_level, dm_subfield, CANOPUS_IPHI_OH_DM_ACTION_OH_DM_ACTION__START, &_buf1); // run
            if (rsp1 == NULL) {
                goto err;
            }
            for (uint8_t i = 0; i < 10; i++) {
                utils::rtos::delay(100);
                rsp1 = dsp_canopus.RunOtnOhpDm(channel, map_level, dm_subfield, CANOPUS_IPHI_OH_DM_ACTION_OH_DM_ACTION__READ, &_buf1); // read result
                if (rsp1 == NULL) {
                    goto err;
                }
                if (rsp1->dm_result == CANOPUS_IPHI_OH_DM_RESULT_OH_DM_RESULT__SUCCESS) { // invalid result
                    break;
                }
            }
            if (rsp1->dm_result != CANOPUS_IPHI_OH_DM_RESULT_OH_DM_RESULT__SUCCESS) {
                goto err;
            }
            sys_msa.internal_write_uint32(0x9402, rsp1->dm_measure, pdBIG_ENDIAN);
        }
    }
    sys_msa.internal_write_bitx(0x9400, 1, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9400, 3, 2, 0); // clear action
    return true;

err:
    sys_msa.internal_write_bitx(0x9400, 1, 0, ODCC_CMD_FAILED);
    sys_msa.write_command_error(0x9400, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    // sys_msa.internal_write(0x9400, oldVal);
    return false;
}

bool cb_9404(uint16_t val, uint16_t oldVal) {
    uint8_t channel = BITS(val, 15, 12);
    uint8_t field_level = BITS(val, 11, 8);
    uint8_t map_level = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);
    uint8_t tti_sapi[16], tti_dapi[16], tti_os[32];

    if (channel > 4 || map_level > 5 || field_level > 7) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x9404, 1, 0, ODCC_CMD_IN_PROGRESS);
    if (sys_ddm.is_canopus()) {
        if ((map_level = get_canopus_map_level(map_level)) == 0xFF) {
            goto err;
        }
        ec::dsp::canopus::IPHI_GetOtnOhpSourceTti_rsp_t _buf, *rsp;
        if (action == ODCC_ACTION_GET) { //Get TTI Current Framer Config
            rsp = dsp_canopus.GetOtnOhpSourceTti(channel, field_level, map_level, &_buf);
            if (rsp == NULL) {
                goto err;
            }
            sys_msa.internal_write_string(0x9405, rsp->tti_sapi, 16, pdBIG_ENDIAN); // 0x9405 - 0x940c,//big-endian
            sys_msa.internal_write_string(0x940D, rsp->tti_dapi, 16, pdBIG_ENDIAN); // 0x940d - 0x9414
            sys_msa.internal_write_string(0xBC00, rsp->tti_os, 32, pdBIG_ENDIAN); // 0xbc00 - 0xbc0f
        } else if (action == ODCC_ACTION_SET) { //Set and Enable TTI Config
            sys_msa.internal_read_string(0x9405, 8, tti_sapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0x940D, 8, tti_dapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0xBC00, 16, tti_os, pdBIG_ENDIAN);
            if (!dsp_canopus.SetOtnOhpSourceTti(channel, field_level, map_level, tti_sapi, tti_dapi, tti_os, CANOPUS_IPHI_ENABLE_ENABLE)) {
                goto err;
            }
        } else if (action == 3) { // disable //Disable the TTI generation for Configed settings
            sys_msa.internal_read_string(0x9405, 8, tti_sapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0x940D, 8, tti_dapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0xBC00, 16, tti_os, pdBIG_ENDIAN);
            if (!dsp_canopus.SetOtnOhpSourceTti(channel, field_level, map_level, tti_sapi, tti_dapi, tti_os, CANOPUS_IPHI_ENABLE_DISABLE)) {
                goto err;
            }
        } else {
            goto err;
        }
    }
    sys_msa.internal_write_bitx(0x9404, 1, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9404, 3, 2, 0); // clear action
    return true;
err:
    sys_msa.internal_write_bitx(0x9404, 1, 0, ODCC_CMD_FAILED);
    sys_msa.write_command_error(0x9404, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    return false;
}

bool cb_9415(uint16_t val, uint16_t oldVal) {
    uint8_t channel = BITS(val, 15, 12);
    uint8_t field_level = BITS(val, 11, 8);
    uint8_t map_level = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);
    uint8_t tti_sapi[16], tti_dapi[16], tti_os[32];
    uint16_t tti_sapi_expected_mask, tti_dapi_expected_mask;
    uint32_t tti_os_expected_mask;

    if (channel > 4 || map_level > 5 || field_level > 7) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x9415, 1, 0, ODCC_CMD_IN_PROGRESS);
    if (sys_ddm.is_canopus()) {
        if ((map_level = get_canopus_map_level(map_level)) == 0xFF) {
            goto err;
        }
        ec::dsp::canopus::IPHI_GetOtnOhpSinkTtiExpected_rsp_t _buf, *rsp;
        if (action == ODCC_ACTION_GET) {
            rsp = dsp_canopus.GetOtnOhpSinkTtiExpected(channel, field_level, map_level, &_buf);
            if (rsp == NULL) {
                goto err;
            }
            sys_msa.internal_write_string(0x9416, rsp->tti_sapi_expected, 16, pdBIG_ENDIAN); // 0x9416 - 0x941D
            sys_msa.internal_write_string(0x941E, rsp->tti_dapi_expected, 16, pdBIG_ENDIAN); // 0x941E - 0x9425
            sys_msa.internal_write_string(0xBC10, rsp->tti_os_expected, 32, pdBIG_ENDIAN); // 0xbc10 - 0xbc1f
            sys_msa.internal_write(0xbc30, rsp->tti_sapi_expected_mask);
            sys_msa.internal_write(0xbc31, rsp->tti_dapi_expected_mask);
            sys_msa.internal_write_uint32(0xbc32, rsp->tti_os_expected_mask, pdBIG_ENDIAN);
        } else if (action == ODCC_ACTION_SET) {
            sys_msa.internal_read_string(0x9416, 8, tti_sapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0x941E, 8, tti_dapi, pdBIG_ENDIAN);
            sys_msa.internal_read_string(0xBC10, 16, tti_os, pdBIG_ENDIAN);
            tti_sapi_expected_mask = sys_msa.internal_read(0xbc30);
            tti_dapi_expected_mask = sys_msa.internal_read(0xbc31);
            tti_os_expected_mask = sys_msa.internal_read_uint32(0xbc32, pdBIG_ENDIAN);
            if (!dsp_canopus.SetOtnOhpSinkTtiExpected(channel, field_level, map_level, tti_sapi, tti_dapi, tti_os, tti_sapi_expected_mask, tti_dapi_expected_mask, tti_os_expected_mask)) {
                goto err;
            }
        } else {
            goto err;
        }
    }
    sys_msa.internal_write_bitx(0x9415, 1, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9415, 3, 2, 0); // clear action
    return true;
err:
    sys_msa.internal_write_bitx(0x9415, 1, 0, ODCC_CMD_FAILED);
    sys_msa.write_command_error(0x9415, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    return false;
}

bool cb_9426(uint16_t val, uint16_t oldVal) {
    uint8_t channel = BITS(val, 15, 12);
    uint8_t field_level = BITS(val, 11, 8);
    uint8_t map_level = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);
    uint8_t tti_sapi[16], tti_dapi[16], tti_os[32];

    if (channel > 4 || map_level > 5 || field_level > 7) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x9426, 1, 0, ODCC_CMD_IN_PROGRESS);
    if (sys_ddm.is_canopus()) {
        if ((map_level = get_canopus_map_level(map_level)) == 0xFF) {
            goto err;
        }
        ec::dsp::canopus::IPHI_GetOtnOhpSinkTtiAccepted_rsp_t _buf, *rsp;
        if (action == ODCC_ACTION_GET) {
            rsp = dsp_canopus.GetOtnOhpSinkTtiAccepted(channel, field_level, map_level, &_buf);
            if (rsp == NULL) {
                goto err;
            }
            sys_msa.internal_write_string(0x9427, rsp->tti_sapi_accepted, 16, pdBIG_ENDIAN); // 0x9427 - 0x942E
            sys_msa.internal_write_string(0x942F, rsp->tti_dapi_accepted, 16, pdBIG_ENDIAN); // 0x942F - 0x9436
            sys_msa.internal_write_string(0xBC20, rsp->tti_os_accepted, 32, pdBIG_ENDIAN); // 0xbc20 - 0xbc2f
        } else {
            goto err;
        }
    }
    sys_msa.internal_write_bitx(0x9426, 1, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9426, 3, 2, 0); // clear action
    return true;
err:
    sys_msa.internal_write_bitx(0x9426, 1, 0, ODCC_CMD_FAILED);
    sys_msa.write_command_error(0x9426, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    return false;
}

bool func_SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetEthernetIdleTrafficTimer(channel, val)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9437(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetIdleTrafficTimer(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x9437, val, oldVal);
}

bool cb_9438(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetIdleTrafficTimer(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x9438, val, oldVal);
}

bool cb_9439(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetIdleTrafficTimer(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x9439, val, oldVal);
}

bool cb_943A(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetIdleTrafficTimer(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x943A, val, oldVal);
}

bool cb_943B(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetIdleTrafficTimer(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x943B, val, oldVal);
}

bool func_SetPcsMode(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (val > 5) {
            goto err;
        }
        if (!dsp_canopus.SetPcsMode(channel, val)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_943C(uint16_t val, uint16_t oldVal) {
    return func_SetPcsMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x943C, val, oldVal);
}

bool cb_943D(uint16_t val, uint16_t oldVal) {
    return func_SetPcsMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x943D, val, oldVal);
}

bool cb_943E(uint16_t val, uint16_t oldVal) {
    return func_SetPcsMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x943E, val, oldVal);
}

bool cb_943F(uint16_t val, uint16_t oldVal) {
    return func_SetPcsMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x943F, val, oldVal);
}

bool cb_9440(uint16_t val, uint16_t oldVal) {
    return func_SetPcsMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9440, val, oldVal);
}

bool cb_9445(uint16_t val, uint16_t oldVal) { // LLDP
    // uint16_t frame_size;
    // uint16_t remaining_bytes;
    uint8_t channel;
    uint8_t direction;
    uint8_t clean_memory = 0;
    uint8_t action;
    uint64_t mac_source_address;
    uint64_t mac_source_address_mask;
    uint64_t mac_destination_address;
    uint64_t mac_destination_address_mask;
    uint16_t mac_ethertype;
    uint16_t mac_ethertype_mask;
    uint16_t rw_start_addr = 0xAC02;

    channel = BITS(val, 15, 12);
    direction = BITS(val, 11, 8);
    action = BITS(val, 7, 4);
    if (channel > 4 || direction < 1 || direction > 2 || action > 5) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x9445, 3, 0, ODCC_CMD_IN_PROGRESS);
    if (sys_ddm.is_canopus()) {
        if (action == ODCC_ACTION_GET) {
            ec::dsp::canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *rsp,buff;
            rsp = dsp_canopus.GetEthernetPacketTrapConfig(channel, direction, &buff);
            if (rsp != NULL) {
                sys_msa.internal_write_uint48(0xAC04, rsp->mac_source_address, pdBIG_ENDIAN);
                sys_msa.internal_write_uint48(0xAC07, rsp->mac_destination_address, pdBIG_ENDIAN);
                sys_msa.internal_write(0xAC0A, rsp->mac_ethertype & 0xffff);
                sys_msa.internal_write_uint48(0x90D4,rsp->mac_source_address_mask,pdBIG_ENDIAN); //LLDP_mac_source_address_mask
                sys_msa.internal_write_uint48(0x90D7,rsp->mac_destination_address_mask,pdBIG_ENDIAN); //LLDP_mac_destination_address_mask
                sys_msa.internal_write(0x90DA,rsp->mac_ethertype_mask);  //LLDP_mac_ethertype_mask
            } else {
                goto err;
            }
        } else if (action == ODCC_ACTION_SET) {
            mac_source_address = sys_msa.internal_read_uint48(0xAC04, pdBIG_ENDIAN);
            mac_destination_address = sys_msa.internal_read_uint48(0xAC07, pdBIG_ENDIAN);
            mac_ethertype = sys_msa.internal_read(0xAC0A);
            mac_source_address_mask = sys_msa.internal_read_uint48(0x90D4, pdBIG_ENDIAN);
            mac_destination_address_mask = sys_msa.internal_read_uint48(0x90D7, pdBIG_ENDIAN);
            mac_ethertype_mask = sys_msa.internal_read(0x90DA);
            if(!dsp_canopus.SetEthernetPacketTrapConfig(channel, direction, mac_source_address, mac_source_address_mask,
                                                    mac_destination_address, mac_destination_address_mask, mac_ethertype,
                                                    mac_ethertype_mask)) {
                goto err;
            }
        } else if (action == 3) { //READ packet
            #if 0
            ec::dsp::canopus::IPHI_ReadEthernetPacketTrap_rsp_t _buf, *rsp; 
            rsp = dsp_canopus.ReadEthernetPacketTrap(channel, direction, clean_memory, &_buf);
            if (rsp != NULL) {
                sys_msa.internal_write(0xAC02, rsp->frame_size);
                sys_msa.internal_write(0xAC03, rsp->remaining_bytes);
                for (int i = 0; i < 128; i++) {
                    // sys_msa.internal_write(0xAC0B, (rsp->data[2 * i] << 8) | rsp->data[2 * i + 1]); //big-endian
                    sys_msa.internal_write(0xAC0B + i, (rsp->data[2 * i + 1] << 8) | rsp->data[2 * i]);  //little-endian
                }
            }
            #endif
            uint8_t direct_idx = direction ==1? 0: 1; //0:ingress(1), 1:egress(2)
            uint8_t framer_idx = channel;
            app::odcc::LLDP_ReadEthernetPacketTrap_rsp_t *rsp, _buf;
            memset(&_buf, 0, sizeof(_buf));
            if(sys_odcc.ReadEthernetPacketTrapWrapper(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], clean_memory, &_buf)) {
                rsp = &_buf;
                sys_cdb.internal_write(0xAC01, rsp->data_size/2 + 9);
                sys_cdb.internal_write(0xAC02, rsp->frame_size);
                sys_cdb.internal_write(0xAC03, rsp->remaining_bytes);
                // memcpy(&sys_cdb._regs[11], rsp->data, sizeof(rsp->data));  //little-endian, ADDR: 0XAC0B ~ 0XAFFD
                uint8_t status_bit = direct_idx==0? /*ingress*/(4 - framer_idx) + 8: /*egress*/(4 - framer_idx);
                // sys_msa.internal_write_bit(0x9446, status_bit, rsp->frame_size == 0? 0:1); //data-captured flag 
                sys_msa.internal_write(0x9446, (rsp->frame_size == 0? 0:1)<< status_bit);  
                if(rsp->frame_size !=0) {
                    sys_msa.internal_write_bitx(0x9445, 3, 0, 3);   // Captured Packed is available and placed in 0xAC00 address locations
                    sys_msa.internal_write_bitx(0x9445, 7, 4, 0);   // clear action
                    return true;
                } 
            } else {
                goto err;
            }

        } else {
            goto err; // unsupport disable/enable LLDP at present
        }
    }

    sys_msa.internal_write_bitx(0x9445, 3, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9445, 7, 4, 0); // clear action
    return true;
err:
    sys_msa.internal_write_bitx(0x9445, 3, 0, 0xf); // ODCC_CMD_FAILED
    sys_msa.write_command_error(0x9445, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    return false;
}

bool func_SetPcsTestPatternGeneratorConfig(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t enable = BITS(val, 15, 12);
    uint8_t direction = BITS(val, 11, 8);
    uint8_t pcs_signal_type = BITS(val, 7, 0);
    if( enable > 1
        ||direction<1 || direction >2
        ||pcs_signal_type >2) {
        goto err;       //invalid value
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetPcsTestPatternGeneratorConfig(channel, direction, pcs_signal_type, enable ? 1 : 0)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9447(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x9447, val, oldVal);
}

bool cb_9448(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x9448, val, oldVal);
}

bool cb_9449(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x9449, val, oldVal);
}

bool cb_944A(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x944A, val, oldVal);
}

bool cb_944B(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x944B, val, oldVal);
}

bool func_SetPcsTestPatternCheckerConfig(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t enable = BITS(val, 15, 12);
    uint8_t direction = BITS(val, 11, 8);
    uint8_t pcs_signal_type = BITS(val, 7, 0);
    if( enable > 1
        ||direction<1 || direction >2
        ||pcs_signal_type >2) {
        goto err;       //invalid value
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetPcsTestPatternCheckerConfig(channel, direction, pcs_signal_type, enable ? 1 : 0)) {
            goto err;
        } else {
            sys_ddm.pcs_tpcheck_stat_frm_dir_odcc[channel][direction==1? 0: 1] = enable ? 1 : 0;  //0:Ingress(direction=1) ,1:Egress(direction=2)
            if(enable) {
                sys_ddm.pcs_tpcheck_stat_frm_dir_odcc[channel][direction==1? 1: 0] = 0;              //only one direction  
            }
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_944C(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x944C, val, oldVal);
}

bool cb_944D(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x944D, val, oldVal);
}

bool cb_944E(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x944E, val, oldVal);
}

bool cb_944F(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x944F, val, oldVal);
}

bool cb_9450(uint16_t val, uint16_t oldVal) {
    return func_SetPcsTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9450, val, oldVal);
}

bool func_SetOtuServerTestPatternGeneratorConfig(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t enable = BITS(val, 15, 8);
    uint8_t signal_type = BITS(val, 7, 0);
    uint8_t signal_type_canopus = 0;
    if(signal_type < 3) {
        signal_type_canopus = signal_type;
    } else if (signal_type <= 12 && signal_type > 3) {
        signal_type_canopus = signal_type - 1;
    } else { //unsupported
        goto err;
    }

    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetOtuServerTestPatternGeneratorConfig(channel, signal_type_canopus, enable ? 1 : 0)) { //The OTU Server Generator works in Egress path toward line side
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9451(uint16_t val, uint16_t oldVal) {
    return func_SetOtuServerTestPatternGeneratorConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9451, val, oldVal);
}

bool func_SetOtuServerTestPatternCheckerConfig(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t enable = BITS(val, 15, 8);
    uint8_t signal_type = BITS(val, 7, 0);
    uint8_t signal_type_canopus = 0;
    if(signal_type < 3) {
        signal_type_canopus = signal_type;
    } else if (signal_type <= 12 && signal_type > 3) {
        signal_type_canopus = signal_type - 1;
    } else { //unsupported
        goto err;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetOtuServerTestPatternCheckerConfig(channel, signal_type_canopus, enable ? 1 : 0)) { //The OTU Server Checker works in Ingress path
            goto err;
        } else {
            sys_ddm.otu_server_tpcheck_stat_frm_dir_odcc[channel][0] = enable ? 1 : 0;  //0:Ingress(only) ,1:Egress
            sys_ddm.otu_server_tpcheck_stat_frm_dir_odcc[channel][1] = 0;  
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9452(uint16_t val, uint16_t oldVal) {
    return func_SetOtuServerTestPatternCheckerConfig(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9452, val, oldVal);
}

bool func_SetLoopbackMode(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t enable = BITS(val, 15, 8);
    uint8_t lpbk_mode = BITS(val, 7, 0);
    if (reg >= 0x9453 && reg <= 0x9457) {
        if (lpbk_mode != 1 && lpbk_mode != 2 && lpbk_mode != 4) {
            goto err;
        }
    } else {
        if (lpbk_mode != 6 && lpbk_mode != 7) {
            goto err;
        }
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if(enable) { //DISABLE ALL FRAMER LOOPBACK before enable
            for(uint8_t frame; frame<5; frame ++) {
                dsp_canopus.SetLoopbackMode(lpbk_mode, channel, 0);
                utils::rtos::delay(DSP_DELAY_MS);
            }
        }
        if (!dsp_canopus.SetLoopbackMode(lpbk_mode, channel, enable ? 1 : 0)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9453(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x9453, val, oldVal);
}

bool cb_9454(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x9454, val, oldVal);
}

bool cb_9455(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x9455, val, oldVal);
}

bool cb_9456(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x9456, val, oldVal);
}

bool cb_9457(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9457, val, oldVal);
}

bool cb_9458(uint16_t val, uint16_t oldVal) {
    return func_SetLoopbackMode(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x9458, val, oldVal);
}

bool func_SetEthernetFec(uint8_t channel, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint8_t corr_en = val >> 8 & 0xff;
    uint8_t indi_en = val >> 0 & 0xff;
    if (corr_en > 1 || indi_en >1) {
        sys_msa.internal_write(reg, oldVal);
        goto err;
    }
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (!dsp_canopus.SetEthernetFec(channel, corr_en? 1 : 0, indi_en? 1 : 0)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_945A(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetFec(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 0x945A, val, oldVal);
}

bool cb_945B(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetFec(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B, 0x945B, val, oldVal);
}

bool cb_945C(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetFec(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C, 0x945C, val, oldVal);
}

bool cb_945D(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetFec(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D, 0x945D, val, oldVal);
}

bool cb_945E(uint16_t val, uint16_t oldVal) {
    return func_SetEthernetFec(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 0x945E, val, oldVal);
}


void init_945F() {
    uint16_t val_945F = 0;
    if((sys_ddm.ddm_common_inram.dsp_mode & 0xff) == 1) { //2: 200Gbs 50GHz HP (1:200G 16QAMps)
        val_945F = 2;
    } else if((sys_ddm.ddm_common_inram.dsp_mode & 0xff) == 0) { //6: 200Gbs 75GHz HP (0:200G QPSK)   
        val_945F = 6;
    } else if((sys_ddm.ddm_common_inram.dsp_mode & 0xff) == 2) { //14: 400Gbs 75GHz HP (2:400G 16QAM)   
        val_945F = 14;
    } else if((sys_ddm.ddm_common_inram.dsp_mode & 0xff) == 3) { //16:400Gbs 87.5GHz HP (3:400G 16QAMps 67Gbd)
        val_945F = 16;
    }
    sys_msa.internal_write(0x945F, val_945F);
}

bool cb_945F(uint16_t val, uint16_t oldVal) {
    uint16_t val_900B = sys_msa.internal_read(0x900B);
    uint16_t oldval_900B = val_900B;
    uint16_t val_9462 = sys_msa.internal_read(0x9462);
    if(val == 2) {  //2: 200Gbs 50GHz HP (1:200G 16QAMps)
        val_900B &= 0xFF00;
        val_900B |= 1;
    } else if(val == 6) {  //6: 200Gbs 75GHz HP (0:200G QPSK) 
        val_900B &= 0xFF00;
        val_900B |= 0;
    } else if (val == 14) {  //14: 400Gbs 75GHz HP (2:400G 16QAM)   
        val_900B &= 0xFF00;
        val_900B |= 2;
    } else if (val == 16) {  //16:400Gbs 87.5GHz HP (3:400G 16QAMps 67Gbd)   
        val_900B &= 0xFF00;
        val_900B |= 3;
    } else { //unsupported
        sys_msa.internal_write(0x945f, oldVal);
        goto err;
    }
    if(U16ToU8(val_9462) < 2) {
        val_900B &= 0x0FFF;
        val_900B |= val_9462 << 12;
    }
    if (!app::msa::cb_900B(val_900B, oldval_900B)) {
        goto err;
    }
    return true;
err:
    sys_msa.write_command_error(0x945F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x945F, oldVal);
    return false;
}

void init_9460_9461(){
    uint16_t val_9460 = U16ToU8(sys_ddm.ddm_other_inram.signal_type[0]) << 8 | U16ToU8(sys_ddm.ddm_other_inram.signal_type[1]);
    uint16_t val_9461 = U16ToU8(sys_ddm.ddm_other_inram.signal_type[2]) << 8 | U16ToU8(sys_ddm.ddm_other_inram.signal_type[3]);

    sys_msa.internal_write(0x9460, val_9460);  
    sys_msa.internal_write(0x9461, val_9461);   
}

bool cb_9460(uint16_t val, uint16_t oldVal) {
    uint16_t val_9003 = sys_msa.internal_read(0x9003);
    uint16_t oldval_9003 = val_9003;
    uint16_t val_9461 = sys_msa.internal_read(0x9461);
    uint8_t signal_type[4] = {0};
    signal_type[0] = (val >> 8) & 0xff;
    signal_type[1] = (val >> 0) & 0xff;
    signal_type[2] = (val_9461 >> 8) & 0xff;
    signal_type[3] = (val_9461 >> 0) & 0xff;
    uint16_t mask_9003[4] = {0xfff0, 0xff0f, 0xf0ff, 0x0fff};
    for(uint8_t i = 0; i<4; i++) {
        if(signal_type[i] < 8) {
            val_9003 &= mask_9003[i];
            val_9003 |= signal_type[i] << (4*i); 
        }
    }
    if (!app::msa::cb_9003(val_9003, oldval_9003)) {
        goto err;
    }
    return true;
err:
    sys_msa.write_command_error(0x9460, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9460, oldVal);
    return false;

}

bool cb_9461(uint16_t val, uint16_t oldVal) {
    uint16_t val_9003 = sys_msa.internal_read(0x9003);
    uint16_t oldval_9003 = val_9003;
    uint16_t val_9460 = sys_msa.internal_read(0x9460);
    uint8_t signal_type[4] = {0};
    signal_type[0] = (val_9460 >> 8) & 0xff;
    signal_type[1] = (val_9460 >> 0) & 0xff;
    signal_type[2] = (val >> 8) & 0xff;
    signal_type[3] = (val >> 0) & 0xff;
    uint16_t mask_9003[4] = {0xfff0, 0xff0f, 0xf0ff, 0x0fff};
    for(uint8_t i = 0; i<4; i++) {
        if(signal_type[i] < 8) {
            val_9003 &= mask_9003[i];
            val_9003 |= signal_type[i] << (4*i); 
        }
    }
    if (!app::msa::cb_9003(val_9003, oldval_9003)) {
        goto err;
    }
    return true;
err:
    sys_msa.write_command_error(0x9461, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9461, oldVal);
    return false;
}

void init_9462() {
    sys_msa.internal_write(0x9462, sys_ddm.ddm_other_inram.host_modulation);
}

bool cb_9462(uint16_t val, uint16_t oldVal){
    uint16_t val_900B = sys_msa.internal_read(0x900B);
    uint16_t oldval_900B = val_900B;
    if(U16ToU8(val) < 2) {
        val_900B &= 0x0FFF;
        val_900B |= val << 12;
    } else {
        goto err;
    }
    if (!app::msa::cb_900B(val_900B, oldval_900B)) {
        goto err;
    }
    return true;
err:
    sys_msa.write_command_error(0x9462, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9462, oldVal);
    return false;
}


#if 0
bool cb_945F(uint16_t val, uint16_t oldVal) {
    uint8_t dsp_mode;
    if (!task_fsm.is_LowPwr() || val > 18) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        if (val == 2) {
            dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS;
        } else if (val == 6) {
            dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK; // or HP?
        } else if (val == 14) {
            dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC;
        } else if (val == 16) {
            dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd;
        } else {
            goto err; // unsupported
        }
        uint16_t old_val = sys_msa.internal_read(0x900B);
        if (!app::msa::cb_900B(old_val & 0xff00 | dsp_mode, old_val)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(0x945F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x945F, oldVal);
    return false;
}

bool func_set_signal_type(bool is_for_AB, uint16_t reg, uint16_t val, uint16_t oldVal) {
    uint16_t old_val, new_val;
    uint8_t signal_type_hi, signal_type_lo;
    if (!task_fsm.is_LowPwr()) {
        goto err;
    }
    signal_type_hi = val >> 8;   // A (C)
    signal_type_lo = val & 0xff; // B (D)
    if (signal_type_hi > 0xf || signal_type_lo > 0xf) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        old_val = sys_msa.internal_read(0x9003);
        if (is_for_AB) {
            new_val = old_val & 0xff00 | signal_type_lo << 4 | signal_type_hi; // DCBA
        } else {
            new_val = old_val & 0x00ff | signal_type_lo << 12 | signal_type_hi << 8; // DCBA
        }
        if (!app::msa::cb_9003(new_val, old_val)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(reg, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(reg, oldVal);
    return false;
}

bool cb_9460(uint16_t val, uint16_t oldVal) {
    return func_set_signal_type(true, 0x9460, val, oldVal);
}

bool cb_9461(uint16_t val, uint16_t oldVal) {
    return func_set_signal_type(false, 0x9461, val, oldVal);
}

bool cb_9462(uint16_t val, uint16_t oldVal) {
    uint8_t dsp_mode;
    if (!task_fsm.is_LowPwr() || val > 1) {
        goto err;
    }
    if (sys_ddm.is_canopus()) {
        uint16_t old_val = sys_msa.internal_read(0x900B);
        if (!app::msa::cb_900B(old_val & 0x0fff | val << 12, old_val)) {
            goto err;
        }
    }
    return true;
err:
    sys_msa.write_command_error(0x9462, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9462, oldVal);
    return false;
}
#endif

bool cb_9463(uint16_t val, uint16_t oldVal) {
    uint8_t src = val & 0xff;
    if (src != 0 && src != 126 && src != 127) {
        goto err;
    }
    sys_odcc.set_ber_alarm_source(src);
    return true;
err:
    sys_msa.write_command_error(0x9463, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9463, oldVal);
    return false;
}

bool cb_9464(uint16_t val, uint16_t oldVal) {
    uint8_t is_host = BITS(val, 7, 4);
    uint8_t action = BITS(val, 3, 2);
    if (is_host > 1 || action > 2) {
        goto err;
    }
    if (action == ODCC_ACTION_IDLE) {
        return true;
    }
    sys_msa.internal_write_bitx(0x9464, 1, 0, ODCC_CMD_IN_PROGRESS); 
    if (action == ODCC_ACTION_SET) {
        if (is_host) {
            sys_odcc.set_host_BER_alarm_threshold(sys_msa.internal_read(0x9465));
        } else {
            sys_odcc.set_line_BER_alarm_threshold(sys_msa.internal_read(0x9465));
        }
        dsp_canopus.SetBerThresholdToGpio(
            THRESHOLD_BASE(sys_odcc.get_line_BER_alarm_threshold()), THRESHOLD_EXP(sys_odcc.get_line_BER_alarm_threshold()),
            THRESHOLD_BASE(sys_odcc.get_host_BER_alarm_threshold()), THRESHOLD_EXP(sys_odcc.get_host_BER_alarm_threshold()),
            GPIO_ID_LINE, GPIO_ID_HOST); // SetBerThresholdToGpio(15, 3, 15, 3, 0, 1); // 15 * 10 ** -3 for host and line
    } else if (action == ODCC_ACTION_GET) {
        sys_msa.internal_write(0x9465, is_host ? sys_odcc.get_host_BER_alarm_threshold() : sys_odcc.get_line_BER_alarm_threshold());
    }
    sys_msa.internal_write_bitx(0x9464, 1, 0, ODCC_CMD_SUCCESS);
    sys_msa.internal_write_bitx(0x9464, 3, 2, 0); // clear action
    return true;
err:
    sys_msa.internal_write_bitx(0x9464, 1, 0, ODCC_CMD_FAILED); // ODCC_CMD_FAILED
    sys_msa.write_command_error(0x9464, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    sys_msa.internal_write(0x9464, oldVal);
    return false;
}


uint16_t ODCC::_host_BER_alarm_threshold __attribute__((section(".state_hitless"))) = 0x1 << 15 | 2 << 10 | 20; // default threshold is 2e-2 = 20*0.1*e-2
uint16_t ODCC::_line_BER_alarm_threshold __attribute__((section(".state_hitless"))) = 0x1 << 15 | 2 << 10 | 20;  //floatval = odcc_mantissa*0.1*e(odcc_exponent) = odcc_mantissa * e(odcc_exponent -1)

uint8_t ODCC::_ber_alarm_source __attribute__((section(".state_hitless"))) = 0;

ODCC::ODCC() {
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) {
        return;
    }
#endif
    _host_BER_alarm_threshold = 0x1 << 15 | 2 << 10 | 20; // default threshold is 2e-2 = 20*0.1*e-2
    _line_BER_alarm_threshold = 0x1 << 15 | 2 << 10 | 20;  //floatval = odcc_mantissa*0.1*e(odcc_exponent) = odcc_mantissa * e(odcc_exponent -1)
    _ber_alarm_source = 0;
}

void ODCC::getAllAlarms() {
    getOtnAlarms();
    // getOtnOhpAlarms(); // move to sys_ddm.getOtnOhpAlarms()
    // getEthernetAlarms(); //// move to sys_ddm.getEthernetAlarms()
}

void ODCC::getOtnAlarms() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if (sys_ddm.is_canopus()) {
        for (uint8_t direction = 0; direction < 2; direction++) {
            ec::dsp::canopus::IPHI_GetOtnAlarms_rsp_t _buf[5], *rsp[5];
            memset(rsp, 0, sizeof(rsp));
            for (uint8_t frame = 0; frame < 5; frame++) {
                if (0 != sys_ddm.otn_alm_frm_dir[frame][direction]) {
                    rsp[frame] = dsp_canopus.GetOtnAlarms(frame, direction + 1, &_buf[frame]);
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
            // TODO: dSF
            bool has_dlol = (rsp[0] && rsp[0]->otu_dlol) || (rsp[1] && rsp[1]->otu_dlol) || (rsp[2] && rsp[2]->otu_dlol) || (rsp[3] && rsp[3]->otu_dlol) || (rsp[4] && rsp[4]->otu_dlol);
            bool has_dlof = (rsp[0] && rsp[0]->otu_dlof) || (rsp[1] && rsp[1]->otu_dlof) || (rsp[2] && rsp[2]->otu_dlof) || (rsp[3] && rsp[3]->otu_dlof) || (rsp[4] && rsp[4]->otu_dlof);
            bool has_dlom = (rsp[0] && rsp[0]->otu_dlom) || (rsp[1] && rsp[1]->otu_dlom) || (rsp[2] && rsp[2]->otu_dlom) || (rsp[3] && rsp[3]->otu_dlom) || (rsp[4] && rsp[4]->otu_dlom);

            ec::dsp::canopus::IPHI_GetFlexOAlarms_rsp_t _buf1[5], *rsp1[5];
            memset(rsp1, 0, sizeof(rsp1));
            for (uint8_t frame = 0; frame < 5; frame++) {
                if (0 != sys_ddm.flexo_alm_frm_dir[frame][direction]) {
                    rsp1[frame] = dsp_canopus.GetFlexOAlarms(frame, &_buf1[frame]);
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }

            has_dlol = has_dlol || ((rsp1[0] && rsp1[0]->flexo_dlol) || (rsp1[1] && rsp1[1]->flexo_dlol) || (rsp1[2] && rsp1[2]->flexo_dlol) || (rsp1[3] && rsp1[3]->flexo_dlol) || (rsp1[4] && rsp1[4]->flexo_dlol));
            has_dlof = has_dlof || ((rsp1[0] && rsp1[0]->flexo_dloflom) || (rsp1[1] && rsp1[1]->flexo_dloflom) || (rsp1[2] && rsp1[2]->flexo_dloflom) || (rsp1[3] && rsp1[3]->flexo_dloflom) || (rsp1[4] && rsp1[4]->flexo_dloflom));
            has_dlom = has_dlom || ((rsp1[0] && rsp1[0]->flexo_dlom) || (rsp1[1] && rsp1[1]->flexo_dlom) || (rsp1[2] && rsp1[2]->flexo_dlom) || (rsp1[3] && rsp1[3]->flexo_dlom) || (rsp1[4] && rsp1[4]->flexo_dlom));

            sys_msa.internal_write_bit_latch(0x9467 + direction, 2, has_dlol ? 1 : 0);
            sys_msa.internal_write_bit_latch(0x9467 + direction, 1, has_dlof ? 1 : 0);
            sys_msa.internal_write_bit_latch(0x9467 + direction, 0, has_dlom ? 1 : 0);
        }

        // dPRE-FEC-HIGH
        mcu::gpio::Pin dsp_gpio0_line(mcu::gpio::ID::DSP_GPIO0);
        mcu::gpio::Pin dsp_gpio1_host(mcu::gpio::ID::DSP_GPIO1);
        sys_msa.internal_write_bit_latch(0x9467, 4, dsp_gpio0_line.state() == mcu::gpio::State::HIGH ? 1 : 0);
        sys_msa.internal_write_bit_latch(0x9468, 4, dsp_gpio1_host.state() == mcu::gpio::State::HIGH ? 1 : 0);
    }
}
#if 0
void ODCC::getOtnOhpAlarms() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetOtnOhpAlarms_rsp_t _buf, *rsp;
        uint8_t map_levels[2] = {CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_HOST, CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_LINE};
        for (uint8_t i = 0; i < 2; i++) {
            uint8_t map_level = map_levels[i];
            for (uint8_t frame = 0; frame < 5; frame++) {
                if (0 != sys_ddm.otn_ohp_alm_frm_map[frame][map_level]) {
                    rsp = dsp_canopus.GetOtnOhpAlarms(frame, map_level, &_buf);
                    if (rsp != NULL) {
                        uint16_t start_addr = 0x9469 + i * 5 * 5 + frame * 5; // 0x9469-0x9481:HOST, 0x9482-0x949A:LINE
                        sys_msa.internal_write(start_addr + 0, rsp->ddeg_bus << 8 | rsp->dtim_bus);
                        sys_msa.internal_write(start_addr + 1, rsp->diae_bus << 8 | rsp->dbiae_bus);
                        sys_msa.internal_write(start_addr + 2, rsp->dbdi_bus << 8 | rsp->dltc_bus);
                        sys_msa.internal_write(start_addr + 3, rsp->dais_bus << 8 | rsp->doci_bus);
                        sys_msa.internal_write_bitx(start_addr + 4, 15, 8, rsp->dlck_bus);
                        sys_msa.internal_write_bit(start_addr + 4, 2, rsp->dmsim ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 4, 1, rsp->dplm ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 4, 0, rsp->dcsf ? 1 : 0);
                    }
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
        }
    }
}

void ODCC::getEthernetAlarms() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetEthernetAlarms_rsp_t _buf, *rsp;
        for (uint8_t direction = 0; direction < 2; direction++) {
            for (uint8_t frame = 0; frame < 5; frame++) {
                if (0 != sys_ddm.eth_alm_frm_dir[frame][direction]) {
                    rsp = dsp_canopus.GetEthernetAlarms(frame, direction + 1, &_buf);
                    if (rsp != NULL) {
                        uint16_t start_addr = 0x949B + direction * 5 * 6 + frame * 6; // 0x949B:ingress, 0x94b9:egress
                        sys_msa.internal_write_bit(start_addr + 0, 4, rsp->pcs_align_status_n ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 0, 3, rsp->pcs_lf_detected ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 0, 2, rsp->pcs_rf_detected ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 0, 1, rsp->pcs_hi_ber ? 1 : 0);
                        sys_msa.internal_write_bit(start_addr + 0, 0, rsp->pcs_hi_ser ? 1 : 0);
                        sys_msa.internal_write(start_addr + 1, rsp->pcs257_am_lock_n);
                        sys_msa.internal_write_uint32(start_addr + 2, rsp->pcs66_block_lock_n, pdBIG_ENDIAN);
                        sys_msa.internal_write_uint32(start_addr + 4, rsp->pcs66_am_lock_n, pdBIG_ENDIAN);
                    }
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
        }
    }
}
#endif
//update time in flash
void ODCC::update_module_operation_time() {
    uint16_t operation_days;
    s25fl064.read(bd::flash::S25FL064::MODULE_STATUS_BASEADDR + bd::flash::S25FL064::MODULE_OPERATION_TIME, (uint8_t *)&operation_days, 2);
    if (operation_days == 0xffff) {
        operation_days = 0;
    }
    operation_days++;
    s25fl064.sector_flags_write(bd::flash::S25FL064::MODULE_OPERATION_TIME,
                                (uint8_t *)&operation_days,
                                2,
                                bd::flash::S25FL064::MODULE_STATUS_BASEADDR,
                                bd::flash::S25FL064::STA_BUF_NUM);
}

//refresh register by reading flash
void ODCC::refresh_module_operation_time() {
    uint16_t operation_days;
    s25fl064.read(bd::flash::S25FL064::MODULE_STATUS_BASEADDR + bd::flash::S25FL064::MODULE_OPERATION_TIME, (uint8_t *)&operation_days, 2);
    if (operation_days == 0xffff) {
        operation_days = 0;
    }
    sys_msa.internal_write(0x951D, operation_days);
}
#if 0
void ODCC::GetEthernetCounters() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetEthernetCounters_rsp_t *rsp;
        ec::dsp::canopus::IPHI_GetEthernetCounters_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){  // A B C D X00GE
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //0, ingress, tx, 1: egress rx
                if(0 != sys_ddm.eth_cnts_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetEthernetCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf);
                    if(rsp != NULL) {
                        memcpy(&EthernetCounter_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY                  
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }   
}

void ODCC::GetPcsErrorStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if (sys_ddm.is_canopus()) {
        ec::dsp::canopus::IPHI_GetPcsErrorStatistics_rsp_t *rsp;
        ec::dsp::canopus::IPHI_GetPcsErrorStatistics_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != sys_ddm.pcs_err_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetPcsErrorStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if(rsp != NULL) {
                        memcpy(&PcsErrorStatistics_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                    }                    
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    } 
}

void ODCC::GetErrorCorrectionStatistics() {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        ec::dsp::canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *rsp;
        ec::dsp::canopus::IPHI_GetErrorCorrectionStatistics_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            int direct_idx = 1; //only 1:egress, Host
            if(0 != sys_ddm.err_corr_stat_frm_dir[framer_idx][direct_idx]) {
                rsp = dsp_canopus.GetErrorCorrectionStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf); 
                if(rsp != NULL) {
                    memcpy(&HostErrorCorrection_buf[framer_idx], &buf, sizeof(buf));
                }
                utils::rtos::delay(10);  // DSP_DELAY
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}

void ODCC::GetOtnOhpPmCounters() {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        ec::dsp::canopus::IPHI_GetOtnOhpPmCounters_rsp_t *rsp;
        ec::dsp::canopus::IPHI_GetOtnOhpPmCounters_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            // for(int map_idx =0; map_idx < 4; map_idx ++) {
                uint8_t map_idx =0; //host-map
                if(0 != sys_ddm.otn_ohp_pm_cnt_frm_map[framer_idx][map_idx]) { 
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_PM, &buf); //map-level:host, lay_level:OH_PM
                    if(rsp != NULL) {
                        memcpy(&OtnOhpPmCounter_buf[framer_idx][0][0], &buf, sizeof(buf));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_SM, &buf); //map-level:host, lay_level:OH_SM
                    if(rsp != NULL) {
                        memcpy(&OtnOhpPmCounter_buf[framer_idx][0][1], &buf, sizeof(buf));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }  
                map_idx = 3; //line-map
                if(0 != sys_ddm.otn_ohp_pm_cnt_frm_map[framer_idx][map_idx]) { 
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_PM, &buf); //map-level:line, lay_level:OH_PM
                    if(rsp != NULL) {
                        memcpy(&OtnOhpPmCounter_buf[framer_idx][1][0], &buf, sizeof(buf));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_SM, &buf); //map-level:line, lay_level:OH_SM
                    if(rsp != NULL) {
                        memcpy(&OtnOhpPmCounter_buf[framer_idx][1][1], &buf, sizeof(buf));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                } 
            // }
        }

    } else /*DENEB DSP*/{ 
    }    
}
#endif
bool ODCC::ReadEthernetPacketTrapWrapper(uint8_t channel, uint8_t direction, uint8_t clean_memory, LLDP_ReadEthernetPacketTrap_rsp_t *buf_sum) {
    uint16_t buf_addr_offset = 0;
    int16_t buf_left = LLDP_DATA_LEN; //BYTES 0xAC0B~0XAFF3
    uint16_t block_size =256;   //BYTES
    ec::dsp::canopus::IPHI_ReadEthernetPacketTrap_rsp_t *rsp;
    bool size_get_flag = false;
    while(1) {
        rsp = dsp_canopus.ReadEthernetPacketTrap(channel, direction, clean_memory);
        if (rsp == NULL) {
            return false;
        }
        if(!size_get_flag) { // only once
            buf_sum->frame_size = rsp->frame_size;
            size_get_flag = true;
        }
        buf_sum->remaining_bytes = rsp->remaining_bytes;

        // memcpy(buf_sum->data + buf_addr_offset, rsp->data, block_size);
        memcpy(&sys_cdb._regs[11] + buf_addr_offset, rsp->data, block_size);
        buf_addr_offset +=block_size;
        buf_left -=block_size;
        buf_sum->data_size = buf_addr_offset;
        if(0 == rsp->remaining_bytes){ //no remaining data
            return true;
        }
        if(buf_left <=0) {  //no remaining buff
            return true;
        } else if (buf_left <= 256) {
            block_size = buf_left;
        }

        utils::rtos::delay(DSP_DELAY_MS);
    }
}
#if 0
void ODCC::ReadEthernetPacketTrap() {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        uint8_t clean_memory = 0;
        uint16_t frame_size = 0;

        for(int framer_idx =0; framer_idx < 5; framer_idx ++){  // A B C D X00GE
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //0, ingress, tx, 1: egress rx
                frame_size = ReadEthernetPacketTrapWrapper(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], clean_memory, &LLDPEthernetPacket_buf[framer_idx][direct_idx]);
                uint8_t bit_status = direct_idx==0? /*ingress*/(4 - framer_idx) + 8: /*egress*/(4 - framer_idx);
                sys_msa.internal_write_bit(0x9446, bit_status, frame_size == 0? 0:1); //data-captured flag                  
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}

void ODCC::GetPcsTestPatternCheckerStatistics() {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        //Get PCS Test Pattern BER per Channel GetPcsTestPatternCheckerStatistics
        ec::dsp::canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *rsp_pcs; 
        ec::dsp::canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t buf_pcs;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != sys_ddm.pcs_tpcheck_stat_frm_dir[framer_idx][direct_idx]) {//only one direction 
                    rsp_pcs = dsp_canopus.GetPcsTestPatternCheckerStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf_pcs);
                    if(rsp_pcs != NULL) {
                        memcpy(&PcsTestPattern_buf[framer_idx][direct_idx], &buf_pcs, sizeof(buf_pcs));
                    }
                    utils::rtos::delay(10); // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }

}

void ODCC::GetOtuTestPatternCheckerStatistics() {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        //Get OTU Test Pattern BER per Channel , GetOtuTestPatternCheckerStatistics
        ec::dsp::canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp_otu;
        ec::dsp::canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t buf_otu; 
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                //1 framer, 1 direction
                if(0 != sys_ddm.otu_server_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx] && framer_idx==4 && direct_idx==1) { //odcc: only one frame(x00GE), only one direction(egress)
                    rsp_otu = dsp_canopus.GetOtuTestPatternCheckerStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf_otu);
                    if(rsp_otu != NULL) {
                        memcpy(&OtuTestPattern_buf, &buf_otu, sizeof(buf_otu));
                    }                    
                    utils::rtos::delay(10); // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }
    
}
#endif
} // namespace odcc
} // namespace app