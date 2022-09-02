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

#include <cstring>

#include "prj_common.h"


#include <cassert>
#include <cmath>
#include <math.h>
#include <cstring>
#include <debugio.h>
#include "ADuCM410.h"
#include "FreeRTOS.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "IntLib.h"
#include "task.h"
#include "GptLib.h"

#include "app_vio.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "mcu_spi.h"
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"

#include "app_ddm.h"
#include "app_debug.h"
#include "app_msa.h"
#include "app_odcc.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"

#include "ec_dsp_canopus.h"

#include "oc_cdm.h"
#include "oc_itla.h"
#include "bd_ad5592.h"
#include "bd_ad5668.h"
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"


namespace ec {
namespace dsp {

Canopus_DSP::Canopus_DSP()
    : DSP{spim0, a_cfp2::main_spi0_mutex, mcu::gpio::ID::DSP_CS} {
}

/*
uint16_t Canopus_DSP::API_w(int len, uint8_t *tx) {
    auto rsize = api(len, tx);
    return rsize;
}

uint16_t Canopus_DSP::api(int len, uint8_t *tx) {
    return api_sub(len, tx, (uint8_t *)(&rsp_));
}

uint16_t Canopus_DSP::api1(int len, uint8_t *tx, uint8_t *rx) {
    return api_sub(len, tx, rx);
}

uint16_t Canopus_DSP::api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr) {
    memset(trxbuf_, 0, sizeof(trxbuf_));
    memcpy(trxbuf_, tx, len);
    uint16_t tsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_LENGTH + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_LENGTH]);
    uint16_t rsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_MAXRESP + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_MAXRESP]);
    highlevel_request_response(tsize, rsize);
    memcpy(rsp_ptr, trxbuf_, rsize);
    canopus::RspHeader *rspHeader = (canopus::RspHeader *)rsp_ptr;
    canopus::ArgHeader *argHeader = (canopus::ArgHeader *)tx;

#ifdef DEBUG
    // if (argHeader->Command == 0x141 || argHeader->Command == 0x20A)
    if (0) {
        utils::debug::printf("tx:");
        for (int i = 0; i < len; i++) {
            utils::debug::printf("%02x ", tx[i]);
        }
        utils::debug::printf("\n");

        uint8_t *rx_str = (uint8_t *)rspHeader;
        utils::debug::printf("rx:");
        for (int i = 0; i < rspHeader->Length; i++) {
            utils::debug::printf("%02x ", rx_str[i]);
        }
        utils::debug::printf("\n");
    }
#endif

    // if (rspHeader->Length != rsize || rspHeader->Status != 0) {
    if (rspHeader->Length > rsize || rspHeader->Status != 0) { // real length should <= max response        
#ifdef DEBUG
        utils::debug::printf("dsp, req[len]=0x%x, req[cmd]=0x%x, rsp[len]=0x%x, rsp[status]=0x%x, rsp[info]=0x%x \n",
                             argHeader->Length,
                             argHeader->Command,
                             rspHeader->Length,
                             rspHeader->Status,
                             rspHeader->Info);
#endif
#if HAS_LOGGER
        // logger.log_Canopus_DSP(argHeader, rspHeader);
#endif

        if (rspHeader->Status != 3) {
            utils::debug::write_log("dsp tx:");
            for (int i = 0; i < len; i++) {
                utils::debug::write_log("%02x ", tx[i]);
            }

            uint8_t *rx = (uint8_t *)rspHeader;
            utils::debug::write_log("rx:");
            uint16_t rx_len = rspHeader->Length > 0x30 ? 0x30 : rspHeader->Length;
            for (int i = 0; i < rx_len; i++) {
                utils::debug::write_log("%02x ", rx[i]);
            }
            logStop = true;
            // task_fsm.goto_fault();
        }
    }
    // return rsize;
    return rspHeader->Length;
}
*/

uint16_t Canopus_DSP::API_w(int len, uint8_t *tx) {
    uint16_t real_len;
    uint8_t status;
    real_len = api_sub(len, tx, (uint8_t *)(&rsp_), &status);
    return real_len;
}

uint8_t Canopus_DSP::api(int len, uint8_t *tx) {
    uint16_t real_len;
    uint8_t status;
    real_len = api_sub(len, tx, (uint8_t *)(&rsp_), &status);
    return status;
}

uint8_t Canopus_DSP::api1(int len, uint8_t *tx, uint8_t *rx) {
    uint16_t real_len;
    uint8_t status;
    real_len = api_sub(len, tx, rx, &status);
    return status;
}

uint16_t Canopus_DSP::api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr, uint8_t *status) {
    memset(trxbuf_, 0, sizeof(trxbuf_));
    memcpy(trxbuf_, tx, len);
    uint16_t tsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_LENGTH + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_LENGTH]);
    uint16_t rsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_MAXRESP + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_MAXRESP]); // max_response_len
    highlevel_request_response(tsize, rsize);
    memcpy(rsp_ptr, trxbuf_, rsize);
    canopus::RspHeader *rspHeader = (canopus::RspHeader *)rsp_ptr;
    canopus::ArgHeader *argHeader = (canopus::ArgHeader *)tx;

#ifdef DEBUG
    // if (argHeader->Command == 0x141 || argHeader->Command == 0x20A)
    if (0) {
        utils::debug::printf("tx:");
        for (int i = 0; i < len; i++) {
            utils::debug::printf("%02x ", tx[i]);
        }
        utils::debug::printf("\n");

        uint8_t *rx_str = (uint8_t *)rspHeader;
        utils::debug::printf("rx:");
        for (int i = 0; i < rspHeader->Length; i++) {
            utils::debug::printf("%02x ", rx_str[i]);
        }
        utils::debug::printf("\n");
    }
#endif

    if (rspHeader->Length > rsize || rspHeader->Status != DSP_API_COMMAND_SUCCESS) { // rspHeader->Length is real length, rsize is the max limit
#ifdef DEBUG
        // utils::debug::printf("dsp, req[len]=0x%x, req[cmd]=0x%x, rsp[len]=0x%x, rsp[status]=0x%x, rsp[info]=0x%x \n",
        //                      argHeader->Length,
        //                      argHeader->Command,
        //                      rspHeader->Length,
        //                      rspHeader->Status,
        //                      rspHeader->Info);
#endif
        // if (rsize == 4) { // if response len = 4, it must be a Set Function
        //     logger.log_DSP(argHeader, rspHeader);
        // }
        #if 0
        if (rspHeader->Status != 3) {
            utils::debug::write_log("dsp tx:");
            for (int i = 0; i < len; i++) {
                utils::debug::write_log("%02x ", tx[i]);
            }

            uint8_t *rx = (uint8_t *)rspHeader;
            utils::debug::write_log("rx:");
            uint16_t rx_len = rspHeader->Length > 0x30 ? 0x30 : rspHeader->Length;
            for (int i = 0; i < rx_len; i++) {
                utils::debug::write_log("%02x ", rx[i]);
            }
            logStop = true; 
        }
        #endif
        if (rsize > 4) {
            memset(rsp_ptr + 4, 0, rsize - 4); // clear trash data
        }
    }
    *status = rspHeader->Status;
    return rspHeader->Length;
}


bool Canopus_DSP::is_highlevel(void) {
#if !HAS_DSP
    return true;
#endif
    uint8_t value = 0;
    uint8_t buf[2] = {0};
    value = (DSP_READ << 7) | (opcode::POLLING << 4);
    _cs.state(mcu::gpio::State::LOW);
    tx(&value, 1);
    rx(buf, 2);
    _cs.state(mcu::gpio::State::HIGH);
    if (buf[1] & 0x10 /* BIT 4 */) {
        return true;
    }
    return false;
}

bool Canopus_DSP::wait_highlevel_forever() {
    do {
        if (is_highlevel()) {
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,0);//flag
            return true;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,1);//flag
        // sys_hrc.wait_us(100 * 1000);
        utils::rtos::delay(1);  
    } while (1);
    return false;
}

#if 1
bool Canopus_DSP::wait_highlevel() {
    do {
        if (is_highlevel()) {
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,0);//flag
            return true;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,1);//flag
        // sys_hrc.wait_us(50 * 1000);
        utils::rtos::delay(1);  
    } while (1);
    return false;
}
#else
bool Canopus_DSP::wait_highlevel() {
    uint64_t startTime = sys_hrc.current();
    do {
        if (is_highlevel()) {
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,0);//flag
            return true;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_DSP_WHLIP,1);//flag
        if(sys_hrc.gettime_diff(startTime) > HIGHLEVEL_WAIT_IN_SEC*sys_hrc.SEC_TICKS) {
            return false;
        }
        utils::rtos::delay(1);  
    } while (1);
    return false;
}
#endif

void Canopus_DSP::highlevel_request(size_t tSize) {
    uint16_t temp = 0;
    uint8_t buf[2] = {0};
    uint8_t tempBuf[4] = {0};
    uint16_t ii;
    uint16_t size;

    size = tSize / 4; // means how many words (32 bits)

    if (size > (MAX_BUFSIZ / 4)) {
        size = MAX_BUFSIZ / 4; // 128
    }

    temp = (DSP_WRITE << 15) | (opcode::HL_REQUEST << 12) | ((size - 1) << 5);

    buf[0] = temp >> 8;
    buf[1] = temp;

    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&trxbuf_, 4 * size);

    wait_highlevel_forever();

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    tx(trxbuf_, tSize);
    _cs.state(mcu::gpio::State::HIGH);
}

void Canopus_DSP::highlevel_response(size_t rSize) {
    uint16_t temp = 0;
    uint8_t buf[2] = {0};

    uint16_t ii;
    uint16_t size;

    size = rSize / 4; // means how many 32bits
    if (size > (MAX_BUFSIZ / 4)) {
        size = MAX_BUFSIZ / 4; // 128
    }
    temp = (DSP_READ << 15) | (opcode::HL_RESPONSE << 12) | ((size - 1) << 5); // rSize/4 means how many 32bits

    buf[0] = temp >> 8;
    buf[1] = temp;

    memset(trxbuf_, 0, MAX_BUFSIZ);

    if (SetTransceiverMode_flag) {
        wait_highlevel_forever();
        SetTransceiverMode_flag = false;

    } else {
        wait_highlevel();
    }

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    rx(trxbuf_, rSize);
    _cs.state(mcu::gpio::State::HIGH);

    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&trxbuf_, 4 * size);
}

bool Canopus_DSP::echo_test() {
#if !HAS_DSP
    return true;
#endif
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_Echo_arg_t *arg = (canopus::IPHI_Echo_arg_t *)&arg_;
    arg->header.Length = 0x200;
    arg->header.Command = 0x1;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x1FC;
    arg->header.Reserved = 0;
    for (int i = 0; i < 504; i++) {
        arg->data[i] = i / 2;
    }
    api(arg->header.Length, (uint8_t *)arg);
    res_release();

    canopus::IPHI_Echo_rsp_t *rsp = (canopus::IPHI_Echo_rsp_t *)&rsp_;
    if (0 != rsp->header.Status) {
        return false;
    }
    for (int i = 0; i < 504; i++) {
        if (rsp->data[i] != i / 2) {
            return false;
        }
    }
    return true;
}

bool Canopus_DSP::fw_hitless_upgrade(uint16_t image_id) {

    // if(0xffffffff == s25fl064.get_dsp_fw_image_ver(image_id)) {
    //     return false;
    // }
    uint16_t image_id_old = bd::flash::S25FL064::DSP_IMAGE_ID_A == image_id? bd::flash::S25FL064::DSP_IMAGE_ID_B: bd::flash::S25FL064::DSP_IMAGE_ID_A;
    bool degrade_dsp_fw = s25fl064.get_dsp_fw_image_ver(image_id) < s25fl064.get_dsp_fw_image_ver(image_id_old);

    if(!s25fl064.dsp_fw_is_valid(image_id) 
        || s25fl064.dsp_AB_encrypt_type_is_diff()   //unsupport hitless upgrade between encrypt and unencrypt fw
        || (degrade_dsp_fw && !sys_msa.ENABLE_DSP_HITLESS_DOWNGRADE())) { //if disable DSP_HITLESS_DOWNGRADE

        return false;
    }

    uint32_t dspBaseAddr;
    if (bd::flash::S25FL064::DSP_IMAGE_ID_A ==image_id) { //image A
        dspBaseAddr = bd::flash::S25FL064::DSP_FW_START_ADDR + bd::flash::S25FL064::DSP_HEADER_LEN;
    } else { //image B
        dspBaseAddr = bd::flash::S25FL064::DSP_FW_START_ADDR_2ND + bd::flash::S25FL064::DSP_HEADER_LEN;
    }
    // int32_t dsp_ver_a = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A);
    // int32_t dsp_ver_b = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B);
    int32_t dsp_ver_new = s25fl064.get_dsp_fw_image_ver(image_id);
    // uint16_t image_id_old = bd::flash::S25FL064::DSP_IMAGE_ID_A == image_id? bd::flash::S25FL064::DSP_IMAGE_ID_B: bd::flash::S25FL064::DSP_IMAGE_ID_A;
    int32_t dsp_ver_old = s25fl064.get_dsp_fw_image_ver(image_id_old);
    if(dsp_ver_new == dsp_ver_old) {
        return true;
    }
    //only >=1.18.0 need the following procedure
    if(dsp_ver_old >= 0x1120000) {
        //From FW V1.18.1,this step is not neccessary
        //Reset DU_A to default values
        WriteRegister(0x95000404, 0x00011025);
        WriteRegister(0x95000408, 0x0);
        WriteRegister(0x9500040c, 0x00000010);
        WriteRegister(0x95000410, 0xFFFF1B);
        WriteRegister(0x95000414, 0x0);
    }
    //only >=1.14.0 need the following procedure
    if(dsp_ver_old >= 0x10e0000 ) {
        //From FW V1.15.3,this step is not neccessary
        // Set registers to 1 
        const uint32_t dsp_register[2] = {0x800000b4, 0x800000e4};
        uint32_t reg_val[2] = {0};
        reg_val[0] = read_register(dsp_register[0]);
        WriteRegister(dsp_register[0], reg_val[0] | (1<<14));
        reg_val[1] = read_register(dsp_register[1]);
        WriteRegister(dsp_register[1], reg_val[1] | (1<<17));
        
        //Release DU API call
        ReleaseDiagnosticUnit();
        
        //From FW V1.15.3,this step is not neccessary
        // Set registers to 0
        reg_val[0] = read_register(dsp_register[0]);
        WriteRegister(dsp_register[0], reg_val[0] & ~(1<<14));
        reg_val[1] = read_register(dsp_register[1]);
        WriteRegister(dsp_register[1], reg_val[1] & ~(1<<17));
    }

    const uint32_t section[2] = {0x0002c800, 0x0013f000};
    const uint32_t memory[2] = {0x10129800, 0x1023c000};
    const uint32_t size[2] = {858, 272};

    static uint8_t buf[512] = {0};
    
    res_acquire(WAIT);
    // Stop Task
    dsp_canopus.Hlupgrade(CANOPUS_HLU_PREPARE);

    // Download firmware
    for (int z = 0; z < 2; z++) {
        int y = 0;
        while (y < size[z] * 1024) {
            s25fl064.hsread(dspBaseAddr + section[z] + y, buf, 512);
            dsp_canopus.registerlevel_BurstWrite(memory[z] + y, 512, buf);
            y += 512;
        }
    }
    // Wake Tasks 
    dsp_canopus.Hlupgrade(CANOPUS_HLU_START);
    res_release();

    app::msa::init_900C_900D();
    sys_msa.internal_write(0x902b, image_id);
    return true;    
}

bool Canopus_DSP::load_oha_fw() {
    uint16_t oha_img_id = 0;
    uint32_t dspOhaAddr = s25fl064.get_oha_fw_start_address(&oha_img_id);    
    if(0xffffffff == dspOhaAddr) {
        return false;
    }
    //Start routine
    if(!SetOhaFw(CANOPUS_IPHI_SET_OHA_FW_ACTION_SET_OHA_FW_ACTION_START)) {
        return false;
    }
    //load OHA firmware from image
    res_acquire(WAIT);
    uint16_t data[176] = {0};
    uint16_t block_size = 176 *2;
    uint32_t oha_bin_length = s25fl064.get_dsp_fw_image_length(oha_img_id) - bd::flash::S25FL064::DSP_OHA_OFFSET;
    for (uint32_t offset = 0; offset < oha_bin_length;) {
        s25fl064.hsread(dspOhaAddr + offset, (uint8_t *)data, block_size);
        // utils::rtos::delay(DSP_DELAY_MS);
        if(!LoadOhaFw(data)) {
            return false;
        } 
        if((oha_bin_length - offset) < 352) {
            block_size = oha_bin_length - offset;
        }
        offset += block_size;
        utils::rtos::delay(DSP_DELAY_MS);
    }
    res_release();
    //End routine
    if(!SetOhaFw(CANOPUS_IPHI_SET_OHA_FW_ACTION_SET_OHA_FW_ACTION_END)) {
        return false;
    }
    // check firmware ready
    canopus::IPHI_GetOhaFw_rsp_t *rsp_get,rsp_buff;
    rsp_get =  GetOhaFw(&rsp_buff);
    if (rsp_get == NULL) {
        return false;
    }
    utils::rtos::delay(50);
    if(rsp_get->srm_fw_ready != 1) {
        return false;
    }
    return true;

}

//state 0 -> 9
void Canopus_DSP::dsp_bring_up() {
#if !HAS_DSP
    return;
#endif
    state(0);
    dsp_power_up();
    task_fsm.point(186);
    if (!step_start_dsp()) {
        return;
    }
    task_fsm.point(187);
    step_config_dsp();
    task_fsm.point(188);
    // ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, sys_ddm.dsp_vdd);
    // avs_query_finished = true;
    avs_init();

    app::msa::init_900C_900D();
    app::msa::init_9017_901A_via_dsp();


    ControlTask(26, 1);
    ControlTask(27, 1);
    ControlTask(28, 1);
    ControlTask(31, 1);
    // SetOpticalMonitorTriggerSource(0, 0);
    SetOpticalMonitorTriggerSource(CANOPUS_IPHI_OPTICAL_TRIGGER_SOURCE_OPTICAL_TRIGGER_SOURCE__MANUAL_TRIGGER, 0);
    SetPerformanceMonitorTriggerSource(CANOPUS_IPHI_PM_TRIGGER_SOURCE_PM_TRIGGER_SOURCE__MANUAL_TRIGGER);


#ifdef HAS_DSP_DELAY      
    TriggerMonitors(); // to reset OCM and Error counters 
    utils::rtos::delay(600); // DSP_DELAY
#endif

#if HAS_QUICK_LOF
    if (!sys_ddm.is_ZR_Mode()) {
        // clear all maps first
        for (int channel = 0; channel < 4; channel++) {
            for (int map_level = 0; map_level < 4; map_level++) {
                SetOtnOhpHardwareAlarmsInterfacesConfig(channel, map_level, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            }
            SetOtnGmpHardwareAlarmsInterfacesConfig(channel, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0);
            SetFlexOHardwareAlarmsInterfacesConfig(channel, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0, 0);
            for(uint8_t direction = 0; direction <2; direction ++) {
                SetEthernetHardwareAlarmsInterfacesConfig(channel,app::ddm::C_Idx2Dir[direction],CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0, 0, 0, 0);
                utils::rtos::delay(DSP_DELAY_MS);
                SetFlexEHardwareAlarmsInterfacesConfig(channel,app::ddm::C_Idx2Dir[direction],CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0);
                utils::rtos::delay(DSP_DELAY_MS);
            }
        }
        // set map begin
        SetOtnHardwareAlarmsInterfacesConfig(0, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer A, 1:ingress, otu_dlof, SSF0
        SetOtnHardwareAlarmsInterfacesConfig(1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer B, 1:ingress, otu_dlof, SSF1
        SetOtnHardwareAlarmsInterfacesConfig(2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer C, 1:ingress, otu_dlof, SSF2
        SetOtnHardwareAlarmsInterfacesConfig(3, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer D, 1:ingress, otu_dlof, SSF3

        // SetGpio(0, IPHI_GPIO_DIRECTION_OUTPUT, IPHI_GPIO_STATUS_LOW); // GPIO0 -> p1.3 
        // SetGpio(1, IPHI_GPIO_DIRECTION_OUTPUT, IPHI_GPIO_STATUS_LOW); // GPIO1 -> p3.3 
        // SetGpioMap(0x12345678, 0, 0, IPHI_GPIO_DIRECTION_OUTPUT);
        // SetGpioMap(0x12345678, 1, 1, IPHI_GPIO_DIRECTION_OUTPUT);
    #if HAS_PLA0_INT
        NVIC_EnableIRQ(PLA0_IRQn);      //DISable in debug
    #else
        NVIC_DisableIRQ(PLA0_IRQn);         //DISable in debug
    #endif
        // DISABLE IRQ when leaving READY
    }

#endif //end of QUICK-LOF

#if HAS_ODCC
    SetGpio(GPIO_ID_LINE, CANOPUS_IPHI_GPIO_DIRECTION_OUTPUT, CANOPUS_IPHI_GPIO_STATUS_LOW);  
    SetGpio(GPIO_ID_HOST, CANOPUS_IPHI_GPIO_DIRECTION_OUTPUT, CANOPUS_IPHI_GPIO_STATUS_LOW);  
    // SetGpioMap(0x12345678, 0, 0, CANOPUS_IPHI_GPIO_DIRECTION_OUTPUT); // map reg:bit0 to gpio0
    // SetGpioMap(0x12345678, 1, 0, CANOPUS_IPHI_GPIO_DIRECTION_OUTPUT); // map reg:bit0 to gpio1    
    SetBerThresholdToGpio(
        THRESHOLD_BASE(sys_odcc.get_line_BER_alarm_threshold()), THRESHOLD_EXP(sys_odcc.get_line_BER_alarm_threshold()),
        THRESHOLD_BASE(sys_odcc.get_host_BER_alarm_threshold()), THRESHOLD_EXP(sys_odcc.get_host_BER_alarm_threshold()), 
        GPIO_ID_LINE, GPIO_ID_HOST); // line -> dsp_gpio0, host -> dsp_gpio1
#endif

    state(9);
    #if REDEFINE_9008 
    sys_msa.flag_DspBringUp = true;
    #else
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_DspBringUp, 1);
    #endif
}
  
// just for 200G-16QAM-PS
void Canopus_DSP::protection_switch_over_timeout_issue() {
    register_bit_write(0x898000ec,19, 0, 8);
    register_bit_write(0x898000f0,19, 0,31);
    register_bit_write(0x898000e0,19, 0,31);
    register_bit_write(0x898000e4,19, 0,31);
    register_bit_write(0x89800130,24,21, 8);
    register_bit_write(0x89800130,28,25, 8);
    register_bit_write(0x89800134, 3, 0, 8);
}

//state 2-> 6 
bool Canopus_DSP::step_start_dsp() {
#if !HAS_DSP
    return 0;
#endif
    uint16_t temp;
    app::vio::DIO dsp_reset_n(app::vio::DIO::DSP_RST_N);
    dsp_reset_n.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(100);  

    dsp_reset_n.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    // Bring up Host SPI Communication
    bringup_registerlevel_write(0x00800C1C, 0xFFFFFFFF);
    bringup_registerlevel_write(0x00800C20, 0x0003FFFF);
    bringup_registerlevel_write(0x00800004, 0x00000000);
    bringup_registerlevel_write(0x00800004, 0x30000000);
    utils::rtos::delay(50);  
    // from now on, register-level function is ready

    if(!fw_download_via_hostspi()) {
        return false;
    }

    // API Echo
    if (true == echo_test()) {
        state(5);
    } else {
        state(6);
#ifdef DEBUG
        utils::debug::write_log("echo failed");
#endif
        while (1) {
            utils::rtos::delay(100);
        }
        
    }
    #if REDEFINE_9008
    sys_msa.flag_DspFwLoad = true; 
    #else
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_DspFwLoad, 1);
    #endif
    return true;
}

//state 6 -> 8
uint8_t Canopus_DSP::step_config_dsp() {
    utils::rtos::delay(1);  

    uint16_t regv;

    uint8_t line_fec = sys_ddm.ddm_other_inram.line_fec;
    uint8_t pilot_symbol_separation = sys_ddm.ddm_other_inram.pilot_symbol_separation;
    uint8_t line_shaping = sys_ddm.ddm_other_inram.line_shaping;
    uint32_t bcd_mode = sys_ddm.ddm_other_inram.bcd_mode;
    // uint32_t bcd_mode = sys_ddm.get_bcd_mode_max();
    uint8_t line_modulation = sys_ddm.ddm_other_inram.line_modulation;


    uint8_t ltx_osr = sys_ddm.ddm_other_inram.ltx_osr; 
    uint8_t lrx_osr = sys_ddm.ddm_other_inram.lrx_osr; 

    uint8_t host_modulation = sys_ddm.ddm_other_inram.host_modulation; 
    uint8_t signal_type[4];
    uint8_t line_mapping[4];
    uint8_t hrx_mapping[4];
    uint8_t htx_mapping[4];
    for (int dual = 0; dual < 4; dual++) {
        signal_type[dual] = U16ToU8(sys_ddm.ddm_other_inram.signal_type[dual]);
        line_mapping[dual] = U16ToU8(sys_ddm.ddm_other_inram.line_mapping[dual]);
        htx_mapping[dual] = U16ToU8(sys_ddm.ddm_other_inram.htx_mapping[dual]);
        hrx_mapping[dual] = U16ToU8(sys_ddm.ddm_other_inram.hrx_mapping[dual]);
    }
    
    SetHostBallMap(hrx_mapping, htx_mapping);

    // SetOverrideDefaultConfig(12, 0); // for ZTE, no used while using new PwrSupply(LDO) for crystal
    
    SetTransceiverMode(0, line_fec, pilot_symbol_separation, line_shaping,
                       line_modulation, bcd_mode, ltx_osr, lrx_osr, 0,
                       signal_type, line_mapping, host_modulation);

#if (HAS_OTUC1 && 0)
    regv = sys_msa.internal_read(0x9013);  //app::msa::MSA::internal_write(0x9013, (uint16_t)sys_ddm.vga);
    if (regv >> 2 & 1) {
        SetFlexoGroupConfigWrapper(regv);
    }
#endif
    if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS) {
        protection_switch_over_timeout_issue(); // just for 200G-16QAM-PS
    }

    if(1 == sys_ddm.ddm_other_inram.ltx_osr) /*HighSr*/{
        for (uint8_t lane = 0; lane < 4; lane++) {
            SetLineEgressHighSrPulseShaping(lane, sys_ddm.ddm_other_inram.roll_off_factor, sys_ddm.ddm_other_inram.pulse_shaping_filter);

            SetLineEgressHighSrLaneAmplitude(lane, sys_ddm.ddm_other_inram.lane_amp_atte);

            SetLineEgressHighSrLaneSkew(lane, sys_ddm.ddm_other_inram.lane_skew[lane]);

            SetLineEgressHighSrPreEmphasis(lane,
                                            1,
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[0],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[1],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[2],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[3],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[4],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[5],
                                        sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[6]);
        }
    } else /*LowSr*/{
        int16_t coefs[7];
        for (int i = 0; i<7; i++) {
            coefs[i] = sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] & 0x1ff;
        } 
        for (uint8_t lane = 0; lane < 4; lane++) {
            SetLineEgressLowSrLaneSkew(lane, sys_ddm.ddm_other_inram.lane_skew[lane]);
            SetLineEgressLowSrFilterCoefficients(lane, coefs);
            SetLineEgressLowSrLaneAttenuation(lane, sys_ddm.ddm_other_inram.lane_amp_atte);
        }
    }

    SetLineIngressSkew(0, sys_ddm.ddm_other_inram.polarization_h_skew);
    SetLineIngressSkew(1, sys_ddm.ddm_other_inram.polarization_v_skew);

    SetHostIngressLanePolarity(sys_ddm.ddm_other_inram.host_ingress_lane_polarity);
    SetHostEgressLanePolarity(sys_ddm.ddm_other_inram.host_engress_lane_polarity);

    // CDRANGE
    SetLineIngressFleCdRange(sys_ddm.min_cd, sys_ddm.max_cd);

    for (uint8_t lane = 0; lane < 8; lane++) {
        SetHostIngressFilterCoefficients(lane, sys_ddm.host_ingress_filter_coefficients[lane], sys_ddm.low_eye, sys_ddm.high_eye);
    }

    SetLineIngressAgcConfigWrapper();

    SetLineEgressLanePolarity(0,1);
    SetLineEgressLanePolarity(2,1);

    ArmAvsBoost(sys_ddm.avs_boost_pesis_time, 1);
    // API available flag
    sys_ddm.set_host_lane_use_flag();
    sys_ddm.get_PM_Framer_flag(); 

    // app::msa::cb_B011_func(sys_msa.internal_read(0xB011), sys_msa.theB011ValOld);
    // app::msa::cb_B012_func(sys_msa.internal_read(0xB012), sys_msa.theB012ValOld);
    // app::msa::cb_B014_func(sys_msa.internal_read(0xB014), sys_msa.theB014ValOld);
    app::msa::cb_9013_func(sys_msa.the9013ValOld, sys_msa.the9013ValOld);   //SetFlexoGroupConfig
    // app::msa::cb_9014_func(sys_msa.the9014ValOld, sys_msa.the9014ValOld);   //MaintenanceSignalConfig
    app::msa::cb_9015_func(sys_msa.the9015ValOld, sys_msa.the9015ValOld);   //SetPcsMode
    app::msa::cb_9016_func(sys_msa.the9016ValOld, sys_msa.the9016ValOld);   //SetPcsMlgAlignmentMarkers

    app::msa::init_9015_via_dsp();
    state(8);
    return 0;
}


bool Canopus_DSP::avs_query_finished = true;

void Canopus_DSP::avs_init() {
    avs_query_finished = true;
}

void Canopus_DSP::avs() {
#if !HAS_DSP
    return;
#endif
    if (!ec::dsp::dsp_is_ready() || app::msa::MSA::DISABLE_AVS())
        return;
    canopus::IPHI_ControlAvs_rsp_t _poll_slow_buf;
    canopus::IPHI_ControlAvs_rsp_t *rsp; // = (IPHI_ControlAvs_rsp_t*)&_rsp;
    uint16_t avs_step_dac = ltc3884.get_dac_by_mv(sys_ddm.avs_step);
    uint16_t current_vddc_mv = (uint16_t)ltc3884.get_mv_by_dac(ltc3884.vout_val);
    
    if (avs_query_finished) {
        rsp = dsp_canopus.ControlAvs(1, sys_ddm.avs_step, current_vddc_mv, 0, 2 * sys_ddm.ddm_other_inram.avs_ratio / 10, 0, (canopus::IPHI_ControlAvs_rsp_t*)&_poll_slow_buf); // start avs
        avs_query_finished = false;
    } else {
        rsp = dsp_canopus.ControlAvs(0, sys_ddm.avs_step, current_vddc_mv, 0, 2 * sys_ddm.ddm_other_inram.avs_ratio / 10, 0, (canopus::IPHI_ControlAvs_rsp_t*)&_poll_slow_buf); // query avs
        if (rsp->AVSStatus != CANOPUS_IPHI_CONTROL_AVS_STATUS_AVS_FINISHED) {
            return;
        }
        avs_query_finished = true;
        switch (rsp->Flag) {
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_GOOD:
#ifdef DEBUG
            utils::debug::printf("good \n");
#endif
            // sys_msa.internal_write_bit(0x901E, 1, 1); //TODO: NEW-REG, NEW -CYCLE
            // avs_cycle = 2.0f;
            break;
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_LOW:
#ifdef DEBUG
            utils::debug::printf("decrease,vout=%d,step_dac=%d,avs_ratio=%d\n", ltc3884.vout_val, avs_step_dac, sys_ddm.ddm_other_inram.avs_ratio);
#endif
            if (ltc3884.vout_val - avs_step_dac >= ltc3884.get_dac_by_mv(0.540f * 1000)) { // 540, 0.54v minimum
                ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, ltc3884.vout_val - avs_step_dac);
            }
            break;
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_HIGH:
#ifdef DEBUG
            utils::debug::printf("increase,vout=%d,step_dac=%d,avs_ratio=%d\n", ltc3884.vout_val, avs_step_dac, sys_ddm.ddm_other_inram.avs_ratio);
#endif
            if (ltc3884.vout_val + avs_step_dac <=
                ltc3884.get_dac_by_mv(0.7f * 1.05 * 1000)) { //maximum 0.648v->0.7v
                ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, ltc3884.vout_val + avs_step_dac);
            }
            break;
        }
    }
}

////**************** Canopus offical APIs ***************////
// 2.0 Host Egress Interface
bool Canopus_DSP::SetHostEgressLanePolarity(uint8_t polarity) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostEgressLanePolarity_arg_t *arg = (canopus::IPHI_SetHostEgressLanePolarity_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x10C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarity = polarity;

    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetHostEgressLaneStatus_rsp_t *Canopus_DSP::GetHostEgressLaneStatus(uint8_t lane, canopus::IPHI_GetHostEgressLaneStatus_rsp_t* data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostEgressLaneStatus_arg_t *arg = (canopus::IPHI_GetHostEgressLaneStatus_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0xf7;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetHostPulseResponse_rsp_t *Canopus_DSP::GetHostPulseResponse(uint8_t lane, canopus::IPHI_GetHostPulseResponse_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostPulseResponse_arg_t *arg = (canopus::IPHI_GetHostPulseResponse_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x230;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 80;
    arg->header.Reserved = 0;
    arg->lane = lane;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (IPHI_GetHostPulseResponse_rsp_t *)&rsp_;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
canopus::IPHI_GetHostRxStatus_rsp_t *Canopus_DSP::GetHostRxStatus(uint8_t lane, canopus::IPHI_GetHostRxStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostRxStatus_arg_t *arg = (canopus::IPHI_GetHostRxStatus_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x222;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 68;
    arg->header.Reserved = 0;
    arg->lane = lane;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (IPHI_GetHostRxStatus_rsp_t *)&rsp_;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

// 3.0 Host Ingress Interface
bool Canopus_DSP::SetHostIngressLanePolarity(uint8_t polarity) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostIngressLanePolarity_arg_t *arg = (canopus::IPHI_SetHostIngressLanePolarity_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x110;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarity = polarity;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::SetHostIngressLaneMute(uint8_t dual, uint8_t mute) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostIngressLaneMute_arg_t *arg = (canopus::IPHI_SetHostIngressLaneMute_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x114;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->mute = mute;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetHostIngressLaneMute_rsp_t *Canopus_DSP::GetHostIngressLaneMute(uint8_t dual, canopus::IPHI_GetHostIngressLaneMute_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostIngressLaneMute_arg_t *arg = (canopus::IPHI_GetHostIngressLaneMute_arg_t *)&arg_;
    canopus::IPHI_GetHostIngressLaneMute(arg);
    arg->dual = dual;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;    
}

bool Canopus_DSP::SetHostIngressFilterCoefficients(
    uint8_t lane, int16_t *coefficients, uint16_t low_eye, uint16_t high_eye) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostIngressFilterCoefficients_arg_t *arg = (canopus::IPHI_SetHostIngressFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 0x14;
    arg->header.Command = 0x112;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->coefficients[0] = coefficients[0];
    arg->coefficients[1] = coefficients[1];
    arg->coefficients[2] = coefficients[2];
    arg->low_eye = low_eye;
    arg->high_eye = high_eye;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *Canopus_DSP::GetHostIngressFilterCoefficients(uint8_t lane, canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostIngressFilterCoefficients_arg_t *arg = (canopus::IPHI_GetHostIngressFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x113;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 16;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}



    // 4.0 Line Egress Interface

bool Canopus_DSP::SetLineEgressLowSrLaneAttenuation(uint8_t lane, uint16_t attenuation) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *arg = (canopus::IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x128;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->attenuation = attenuation;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
bool Canopus_DSP::SetLineEgressLowSrFilterCoefficients(uint8_t lane, int16_t *coefficients) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *arg = (canopus::IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 0x18;
    arg->header.Command = 0x11c;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->coefficients[0] = coefficients[0];
    arg->coefficients[1] = coefficients[1];
    arg->coefficients[2] = coefficients[2];
    arg->coefficients[3] = coefficients[3];
    arg->coefficients[4] = coefficients[4];
    arg->coefficients[5] = coefficients[5];
    arg->coefficients[6] = coefficients[6];
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *Canopus_DSP::GetLineEgressLowSrFilterCoefficients(uint8_t lane, canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineEgressLowSrFilterCoefficients_arg_t *arg = (canopus::IPHI_GetLineEgressLowSrFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x11D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetLineEgressLowSrLaneSkew(uint8_t lane, int16_t skew) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressLowSrLaneSkew_arg_t *arg = (canopus::IPHI_SetLineEgressLowSrLaneSkew_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x120;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->skew = skew;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
 
bool Canopus_DSP::SetLineEgressHighSrLaneSkew(uint8_t lane, int16_t skew) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressHighSrLaneSkew_arg_t *arg = (canopus::IPHI_SetLineEgressHighSrLaneSkew_arg_t *)&arg_;
    canopus::IPHI_SetLineEgressHighSrLaneSkew(arg);
    arg->lane = lane;
    arg->skew = skew;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::SetLineEgressHighSrPulseShaping(uint8_t lane, uint8_t roll_off_factor, uint8_t pulse_shaping_filter) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressHighSrPulseShaping_arg_t *arg = (canopus::IPHI_SetLineEgressHighSrPulseShaping_arg_t *)&arg_;
    canopus::IPHI_SetLineEgressHighSrPulseShaping(arg);
    arg->lane = lane;
    arg->roll_off_factor = roll_off_factor;
    arg->pulse_shaping_filter = pulse_shaping_filter;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}    

canopus::IPHI_GetLineEgressHighSrPulseShaping_rsp_t *Canopus_DSP::GetLineEgressHighSrPulseShaping(uint8_t lane, canopus::IPHI_GetLineEgressHighSrPulseShaping_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineEgressHighSrPulseShaping_arg_t *arg = (canopus::IPHI_GetLineEgressHighSrPulseShaping_arg_t *)&arg_;
    canopus::IPHI_GetLineEgressHighSrPulseShaping(arg);
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}    

bool Canopus_DSP::SetLineEgressHighSrPreEmphasis(uint8_t lane,
                                            uint8_t enable,
                                            int8_t coefficients_26,
                                            int8_t coefficients_27,
                                            int8_t coefficients_28,
                                            int8_t coefficients_29,
                                            int8_t coefficients_30,
                                            int8_t coefficients_31,
                                            int8_t coefficients_32) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressHighSrPreEmphasis_arg_t *arg = (canopus::IPHI_SetLineEgressHighSrPreEmphasis_arg_t *)&arg_;
    canopus::IPHI_SetLineEgressHighSrPreEmphasis(arg);
    arg->lane = lane;
    memset(arg->coefficients, 0, 60);
    arg->coefficients[26] = coefficients_26;
    arg->coefficients[27] = coefficients_27;
    arg->coefficients[28] = coefficients_28;
    arg->coefficients[29] = coefficients_29;
    arg->coefficients[30] = coefficients_30;
    arg->coefficients[31] = coefficients_31;
    arg->coefficients[32] = coefficients_32;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *Canopus_DSP::GetLineEgressHighSrPreEmphasis(uint8_t lane, canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineEgressHighSrPreEmphasis_arg_t *arg = (canopus::IPHI_GetLineEgressHighSrPreEmphasis_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x125;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetLineEgressHighSrLaneAmplitude(uint8_t lane, uint16_t amplitude) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *slehsla_arg = (canopus::IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *)&arg_;
    slehsla_arg->header.Length = 12;
    slehsla_arg->header.Command = 0x126;
    slehsla_arg->header.Tag = 0;
    slehsla_arg->header.MaxResponse = 4;
    slehsla_arg->header.Reserved = 0;
    slehsla_arg->lane = lane;
    slehsla_arg->amplitude = amplitude;
    uint8_t status = api(slehsla_arg->header.Length, (uint8_t *)slehsla_arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::SetLineEgressLaneMute(uint8_t lane, uint8_t mute) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressLaneMute_arg_t *arg = (canopus::IPHI_SetLineEgressLaneMute_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x12C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->mute = mute;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::SetLineEgressLanePolarity(uint8_t lane, uint8_t polarity) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineEgressLanePolarity_arg_t *arg = (canopus::IPHI_SetLineEgressLanePolarity_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x116;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->polarity = polarity;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

    // 5.0 Line Ingress Interface
bool Canopus_DSP::SetLineIngressSkew(uint8_t polarization, int16_t skew_phase_i) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineIngressSkew_arg_t *arg = (canopus::IPHI_SetLineIngressSkew_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x12E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarization = polarization;
    arg->skew_phase_i = skew_phase_i;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
bool Canopus_DSP::SetLineIngressFleCdRange(int32_t min_cd, int32_t max_cd) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineIngressFleCdRange_arg_t *arg = (canopus::IPHI_SetLineIngressFleCdRange_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x138;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->min_cd = min_cd;
    arg->max_cd = max_cd;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
#if 0
void Canopus_DSP::SetLineIngressFleCdRangeWrapper() { // on-demand
    int32_t min_cd = (sys_msa.internal_read(0x9017) << 16) | sys_msa.internal_read(0x9018);
    int32_t max_cd = (sys_msa.internal_read(0x9019) << 16) | sys_msa.internal_read(0x901A);
    if (min_cd != 0 && max_cd != 0) {
        dsp_canopus.SetLineIngressFleCdRange(min_cd, max_cd);
    } else if (min_cd != 0) {
        canopus::IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(min_cd, rsp->max_cd);
    } else if (max_cd != 0) {
        canopus::IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(rsp->min_cd, max_cd);
    }
}
#endif 
canopus::IPHI_GetLineIngressFleCdRange_rsp_t *Canopus_DSP::GetLineIngressFleCdRange(canopus::IPHI_GetLineIngressFleCdRange_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineIngressFleCdRange_arg_t *arg = (canopus::IPHI_GetLineIngressFleCdRange_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x139;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xc;
    arg->header.Reserved = 0;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (canopus::IPHI_GetLineIngressFleCdRange_rsp_t *)&rsp_;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetLineIngressBps(uint8_t window_h, uint8_t window_v, uint8_t bypass) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineIngressBps_arg_t *arg = (canopus::IPHI_SetLineIngressBps_arg_t *)&arg_;
    canopus::IPHI_SetLineIngressBps(arg);
    arg->window_h = window_h;
    arg->window_v = window_v;
    arg->bypass = bypass;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetLineIngressBps_rsp_t* Canopus_DSP::GetLineIngressBps(canopus::IPHI_GetLineIngressBps_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineIngressBps_arg_t *arg = (canopus::IPHI_GetLineIngressBps_arg_t *)&arg_;
    canopus::IPHI_GetLineIngressBps(arg);
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetLineIngressAgcConfig(uint8_t lane, uint8_t signal_ref, uint16_t signal_gain, uint16_t signal_max, uint16_t signal_min, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineIngressAgcConfig_arg_t *arg = (canopus::IPHI_SetLineIngressAgcConfig_arg_t *)&arg_;
    arg->header.Length = 0x14;
    arg->header.Command = 0x13c;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->signal_reference = signal_ref;
    arg->signal_gain = signal_gain;
    arg->signal_max = signal_max;
    arg->signal_min = signal_min;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
bool Canopus_DSP::SetLineIngressLosConfig(uint8_t lane, uint8_t signal_dn, uint8_t signal_up, uint8_t signal_high, uint8_t mode, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLineIngressLosConfig_arg_t *arg = (canopus::IPHI_SetLineIngressLosConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x13a;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->signal_detect_dn = signal_dn;
    arg->signal_detect_up = signal_up;
    arg->signal_detect_high = signal_high;
    arg->mode = mode;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

void Canopus_DSP::SetLineIngressAgcConfigWrapper() {
    for (int lane = 0; lane < 4; lane++) {
        SetLineIngressAgcConfig(lane, sys_ddm.ddm_other_inram.signal_reference, 256, 511, 0, 1);
        SetLineIngressLosConfig(lane, sys_ddm.los_thres, sys_ddm.los_thres + 2, 66, 1, 1);
    }
}

canopus::IPHI_GetLineIngressDspStatus_rsp_t *Canopus_DSP::GetLineIngressDspStatus(canopus::IPHI_GetLineIngressDspStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineIngressDspStatus_arg_t *arg = (canopus::IPHI_GetLineIngressDspStatus_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x13F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x1C;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetLineIngressAgcStatus_rsp_t *Canopus_DSP::GetLineIngressAgcStatus(canopus::IPHI_GetLineIngressAgcStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineIngressAgcStatus_arg_t *arg = (canopus::IPHI_GetLineIngressAgcStatus_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x13E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::ReStartLineIngressDsp(uint8_t action) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ReStartLineIngressDsp_arg_t *arg = (canopus::IPHI_ReStartLineIngressDsp_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1f5;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->action = action;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

    // 6.1 Framer - Configuration 
bool Canopus_DSP::SetOtnOhpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t map_level, uint8_t hardware_pin_select,
                                           uint8_t ddeg_bus, uint8_t dtim_bus, uint8_t diae_bus, uint8_t dbiae_bus, 
                                           uint8_t dbdi_bus, uint8_t dltc_bus, uint8_t dais_bus, uint8_t doci_bus, 
                                           uint8_t dlck_bus, uint8_t dmsim, uint8_t dplm, uint8_t dcsf) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x18;
    arg->header.Command = 0x149;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->hardware_pin_select = hardware_pin_select;
    arg->ddeg_bus = ddeg_bus;
    arg->dtim_bus = dtim_bus;
    arg->diae_bus = diae_bus;
    arg->dbiae_bus = dbiae_bus;
    arg->dbdi_bus = dbdi_bus;
    arg->dltc_bus = dltc_bus;
    arg->dais_bus = dais_bus;
    arg->doci_bus = doci_bus;
    arg->dlck_bus = dlck_bus;
    arg->dmsim = dmsim;
    arg->dplm = dplm;
    arg->dcsf = dcsf;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}
#if HAS_QUICK_LOF
bool Canopus_DSP::SetOtnHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t otu_dloflane,
                                           uint8_t otu_dlol, uint8_t otu_dlof, uint8_t otu_dlom) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x145;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->hardware_pin_select = hardware_pin_select;
    arg->otu_dloflane = otu_dloflane;
    arg->otu_dlol = otu_dlol;
    arg->otu_dlof = otu_dlof;
    arg->otu_dlom = otu_dlom;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}
#endif

bool Canopus_DSP::SetOtnGmpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, 
            uint8_t odu_map1_dloflom, uint8_t odu_map2_dloflom, uint8_t gmp_host_dloomfi, 
            uint8_t gmp_map1_dloomfi, uint8_t gmp_map2_dloomfi) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x147;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->hardware_pin_select = hardware_pin_select;
    arg->odu_map1_dloflom = odu_map1_dloflom;
    arg->odu_map2_dloflom = odu_map2_dloflom;
    arg->gmp_host_dloomfi = gmp_host_dloomfi;
    arg->gmp_map1_dloomfi = gmp_map1_dloomfi;
    arg->gmp_map2_dloomfi = gmp_map2_dloomfi;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}

bool Canopus_DSP::SetEthernetHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t pcs_align_status_n, 
                                                uint8_t pcs_lf_detected, uint8_t pcs_rf_detected, uint8_t pcs_hi_ber, uint8_t pcs_hi_ser,
                                                uint8_t pcs257_am_lock_n, uint8_t pcs66_block_lock_n, uint8_t pcs66_am_lock_n) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x14;
    arg->header.Command = 0x14B;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->hardware_pin_select = hardware_pin_select;
    arg->pcs_align_status_n = pcs_align_status_n;
    arg->pcs_lf_detected = pcs_lf_detected;
    arg->pcs_rf_detected = pcs_rf_detected;
    arg->pcs_hi_ber = pcs_hi_ber;
    arg->pcs_hi_ser = pcs_hi_ser;
    arg->pcs257_am_lock_n = pcs257_am_lock_n;
    arg->pcs66_block_lock_n = pcs66_block_lock_n;
    arg->pcs66_am_lock_n = pcs66_am_lock_n;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}

bool Canopus_DSP::SetFlexOHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, 
            uint8_t flexo_dlol, uint8_t flexo_dlom, uint8_t flexo_dloflom, uint8_t flexo_drdi, uint8_t flexo_dgidm, uint8_t flexo_dpmm) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x14D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->hardware_pin_select = hardware_pin_select;
    arg->flexo_dlol = flexo_dlol;
    arg->flexo_dlom = flexo_dlom;
    arg->flexo_dloflom = flexo_dloflom;
    arg->flexo_drdi = flexo_drdi;
    arg->flexo_dgidm = flexo_dgidm;
    arg->flexo_dpmm = flexo_dpmm;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}

bool Canopus_DSP::SetFlexEHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t flexe_drdi, 
                                            uint8_t flexe_dgidm, uint8_t flexe_dpmm, uint8_t flexe_dlof, uint8_t flexe_dlom) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t *arg = (canopus::IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x14F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->hardware_pin_select = hardware_pin_select;
    arg->flexe_drdi = flexe_drdi;
    arg->flexe_dgidm = flexe_dgidm;
    arg->flexe_dpmm = flexe_dpmm;
    arg->flexe_dlof = flexe_dlof;
    arg->flexe_dlom = flexe_dlom;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;                                                                                                                       
}

bool Canopus_DSP::SetEnableConsequentActions(uint8_t channel, uint8_t direction, uint8_t ca_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEnableConsequentActions_arg_t *arg = (canopus::IPHI_SetEnableConsequentActions_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x15B;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->ca_enable = ca_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;    
}

bool Canopus_DSP::SetEthernetMaintenanceSignalConfig(uint8_t channel, uint8_t egress_maintenance_signal, uint8_t ingress_maintenance_signal) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_SetEthernetMaintenanceSignalConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x15D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->egress_maintenance_signal = egress_maintenance_signal;
    arg->ingress_maintenance_signal = ingress_maintenance_signal;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetEthernetMaintenanceSignalConfig_rsp_t *Canopus_DSP::GetEthernetMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetEthernetMaintenanceSignalConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_GetEthernetMaintenanceSignalConfig_arg_t *)&arg_;
    canopus::IPHI_GetEthernetMaintenanceSignalConfig(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetPcsMode(uint8_t channel, uint8_t mode) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPcsMode_arg_t *arg = (canopus::IPHI_SetPcsMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x107;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->mode = mode;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetPcsMode_rsp_t* Canopus_DSP::GetPcsMode(uint8_t channel, canopus::IPHI_GetPcsMode_rsp_t* data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsMode_arg_t *arg = (canopus::IPHI_GetPcsMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x108;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL; 
}


bool Canopus_DSP::SetFlexoGroupConfig(uint8_t *channel_sync) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexoGroupConfig_arg_t *arg =
        (canopus::IPHI_SetFlexoGroupConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x151;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel_sync[0] = channel_sync[0];
    arg->channel_sync[1] = channel_sync[1];
    arg->channel_sync[2] = channel_sync[2];
    arg->channel_sync[3] = channel_sync[3];    
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

void Canopus_DSP::SetFlexoGroupConfigWrapper(uint16_t regv) {
    uint8_t channel_sync[4];
    channel_sync[0] =  regv >> 3 & 1; // frame D
    channel_sync[1] =  regv >> 4 & 1; 
    channel_sync[2] =  regv >> 5 & 1;
    channel_sync[3] =  regv >> 6 & 1; // frame A
    SetFlexoGroupConfig(channel_sync);
}


bool Canopus_DSP::SetOtnMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_SetOtnMaintenanceSignalConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x236;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->maintenance_signal = maintenance_signal;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetOtnMaintenanceSignalConfig_rsp_t *Canopus_DSP::GetOtnMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetOtnMaintenanceSignalConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_GetOtnMaintenanceSignalConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtnMaintenanceSignalConfig(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL; 
}

bool Canopus_DSP::SetFlexOMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexOMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_SetFlexOMaintenanceSignalConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x239;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->maintenance_signal = maintenance_signal;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetFlexOMaintenanceSignalConfig_rsp_t *Canopus_DSP::GetFlexOMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetFlexOMaintenanceSignalConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexOMaintenanceSignalConfig_arg_t *arg = (canopus::IPHI_GetFlexOMaintenanceSignalConfig_arg_t *)&arg_;
    canopus::IPHI_GetFlexOMaintenanceSignalConfig(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}


    // 6.2 Framer - Overhead Processor
bool Canopus_DSP::SetOtnOhpSinkDdegThreshold(uint8_t channel, uint8_t map_level, uint8_t layer_level, uint32_t degraded_threshold, uint8_t accum_good_seconds, uint8_t accum_bad_seconds) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpSinkDdegThreshold_arg_t *arg = (canopus::IPHI_SetOtnOhpSinkDdegThreshold_arg_t *)&arg_;
    canopus::IPHI_SetOtnOhpSinkDdegThreshold(arg); 
    arg -> channel = channel;
    arg -> map_level = map_level;
    arg -> layer_level = layer_level;
    arg -> degraded_threshold = degraded_threshold;
    arg->accum_good_seconds = accum_good_seconds;
    arg->accum_bad_seconds = accum_bad_seconds;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtnOhpSinkDdegThreshold_rsp_t *Canopus_DSP::GetOtnOhpSinkDdegThreshold(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpSinkDdegThreshold_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSinkDdegThreshold_arg_t *arg = (canopus::IPHI_GetOtnOhpSinkDdegThreshold_arg_t *)&arg_;
    canopus::IPHI_GetOtnOhpSinkDdegThreshold(arg);
    arg -> channel = channel;
    arg -> map_level = map_level;
    arg -> layer_level = layer_level;    
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOtnOhpDmMode_rsp_t *Canopus_DSP::GetOtnOhpDmMode(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, canopus::IPHI_GetOtnOhpDmMode_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpDmMode_arg_t *arg = (canopus::IPHI_GetOtnOhpDmMode_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1bc;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->dm_subfield = dm_subfield;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtnOhpDmMode(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, uint8_t dm_mode) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpDmMode_arg_t *arg = (canopus::IPHI_SetOtnOhpDmMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1bb;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->dm_subfield = dm_subfield;
    arg->dm_mode = dm_mode;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_RunOtnOhpDm_rsp_t *Canopus_DSP::RunOtnOhpDm(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, uint8_t dm_action, canopus::IPHI_RunOtnOhpDm_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_RunOtnOhpDm_arg_t *arg = (canopus::IPHI_RunOtnOhpDm_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1bd;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0xC;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->dm_subfield = dm_subfield;
    arg->dm_action = dm_action;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetFlexOOhpSourceMode(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid, uint8_t avail) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexOOhpSourceMode_arg_t *arg = (canopus::IPHI_SetFlexOOhpSourceMode_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x1be;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    for (int i = 0; i < 8; i++)
        arg->phy_map_value[i] = phy_map[i];
    arg->gid_value = gid;
    arg->pid_value = pid;
    arg->avail_value = avail;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
canopus::IPHI_GetFlexOOhpSourceMode_rsp_t *Canopus_DSP::GetFlexOOhpSourceMode(uint8_t channel, canopus::IPHI_GetFlexOOhpSourceMode_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexOOhpSourceMode_arg_t *arg = (canopus::IPHI_GetFlexOOhpSourceMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1bf;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x2c;
    arg->header.Reserved = 0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}


canopus::IPHI_GetOtnOhpSourceTti_rsp_t *Canopus_DSP::GetOtnOhpSourceTti(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSourceTti_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSourceTti_arg_t *arg = (canopus::IPHI_GetOtnOhpSourceTti_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1A2;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x48;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->field_level = field_level;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtnOhpSourceTti(uint8_t channel, uint8_t field_level, uint8_t map_level, uint8_t *tti_sapi, uint8_t *tti_dapi, uint8_t *tti_os, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpSourceTti_arg_t *arg = (canopus::IPHI_SetOtnOhpSourceTti_arg_t *)&arg_;
    arg->header.Length = 0x4c;
    arg->header.Command = 0x1A1;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->field_level = field_level;
    arg->map_level = map_level;
    memcpy(arg->tti_sapi, tti_sapi, 16);
    memcpy(arg->tti_dapi, tti_dapi, 16);
    if (tti_os == NULL) {
        memset(arg->tti_os, 0, 32);
    } else {
        memcpy(arg->tti_os, tti_os, 32);
    }
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

bool Canopus_DSP::SetOtnOhpSourceCsf(uint8_t channel, uint8_t map_level, uint8_t csf_mode, uint8_t csf_override_value, uint8_t csf_override_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpSourceCsf_arg_t *arg = (canopus::IPHI_SetOtnOhpSourceCsf_arg_t *)&arg_;
    canopus::IPHI_SetOtnOhpSourceCsf(arg);

    arg->channel = channel;
    arg->map_level = map_level;
    arg->csf_mode = csf_mode;
    arg->csf_override_value = csf_override_value;
    arg->csf_override_enable = csf_override_enable;

    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtnOhpSourceCsf_rsp_t *Canopus_DSP::GetOtnOhpSourceCsf(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhpSourceCsf_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSourceCsf_arg_t *arg = (canopus::IPHI_GetOtnOhpSourceCsf_arg_t *)&arg_;
    canopus::IPHI_GetOtnOhpSourceCsf(arg);
    arg->channel = channel;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOtnOhpSinkTtiExpected_rsp_t *Canopus_DSP::GetOtnOhpSinkTtiExpected(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSinkTtiExpected_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSinkTtiExpected_arg_t *arg = (canopus::IPHI_GetOtnOhpSinkTtiExpected_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1B0;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4C;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->field_level = field_level;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtnOhpSinkTtiExpected(uint8_t channel, uint8_t field_level, uint8_t map_level, uint8_t *tti_sapi_expected, uint8_t *tti_dapi_expected, uint8_t *tti_os_expected, 
    uint16_t tti_sapi_expected_mask, uint16_t tti_dapi_expected_mask, uint32_t tti_os_expected_mask) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpSinkTtiExpected_arg_t *arg = (canopus::IPHI_SetOtnOhpSinkTtiExpected_arg_t *)&arg_;
    arg->header.Length = 0x54;
    arg->header.Command = 0x1AF;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->field_level = field_level;
    arg->map_level = map_level;
    memcpy(arg->tti_sapi_expected, tti_sapi_expected, 16);
    memcpy(arg->tti_dapi_expected, tti_dapi_expected, 16);
    if (tti_os_expected == NULL) {
        memset(arg->tti_os_expected, 0, 32);
    } else {
        memcpy(arg->tti_os_expected, tti_os_expected, 32);
    }
    arg->tti_sapi_expected_mask = tti_sapi_expected_mask;
    arg->tti_dapi_expected_mask = tti_dapi_expected_mask;
    arg->tti_os_expected_mask = tti_os_expected_mask;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtnOhpSinkTtiAccepted_rsp_t *Canopus_DSP::GetOtnOhpSinkTtiAccepted(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSinkTtiAccepted_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSinkTtiAccepted_arg_t *arg = (canopus::IPHI_GetOtnOhpSinkTtiAccepted_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1FD;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->field_level = field_level;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}


bool Canopus_DSP::SetFlexOOhpSinkFieldsExpected(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *arg = (canopus::IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x1c0;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    for (int i = 0; i < 8; i++)
        arg->phy_map_expected[i] = phy_map[i];
    arg->gid_expected = gid;
    arg->pid_expected = pid;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
canopus::IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t *Canopus_DSP::GetFlexOOhpSinkFieldsExpected(uint8_t channel, canopus::IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexOOhpSinkFieldsExpected_arg_t *arg = (canopus::IPHI_GetFlexOOhpSinkFieldsExpected_arg_t *)&arg_;
    canopus::IPHI_GetFlexOOhpSinkFieldsExpected(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *Canopus_DSP::GetFlexOOhpSinkFieldsAccepted(uint8_t channel, canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *arg = (canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x213;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x2c;
    arg->header.Reserved = 0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtnOhpSourceBdi(uint8_t channel, uint8_t map_level, uint8_t layer_level, uint8_t mode, uint8_t override_enable, uint8_t override_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhpSourceBdi_arg_t *arg = (canopus::IPHI_SetOtnOhpSourceBdi_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x227;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->layer_level = layer_level;
    arg->mode = mode;
    arg->override_enable = override_enable;
    arg->override_value = override_value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetOtnOhpSourceBdi_rsp_t *Canopus_DSP::GetOtnOhpSourceBdi(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpSourceBdi_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpSourceBdi_arg_t *arg = (canopus::IPHI_GetOtnOhpSourceBdi_arg_t *)&arg_;
    canopus::IPHI_GetOtnOhpSourceBdi(arg);
    arg->channel = channel;
    arg->map_level = map_level;
    arg->layer_level = layer_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetPcsMlgAlignmentMarkers(uint8_t channel, uint8_t lane_marker) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPcsMlgAlignmentMarkers_arg_t *arg = (canopus::IPHI_SetPcsMlgAlignmentMarkers_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x225;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->lane_marker = lane_marker;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
    // 6.3 Framer - Ethernet
#if HAS_ETHERNET

canopus::IPHI_ReadEthernetPacketTrap_rsp_t *Canopus_DSP::ReadEthernetPacketTrap(uint8_t channel, uint8_t direction, uint8_t clean_memory) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ReadEthernetPacketTrap_arg_t *arg = (canopus::IPHI_ReadEthernetPacketTrap_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x19A;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x108;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->clean_memory = clean_memory;

    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100])); //0x108 bytes data buff needed 
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? (canopus::IPHI_ReadEthernetPacketTrap_rsp_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]): NULL;

}        

bool Canopus_DSP::SetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, uint64_t mac_source_address, uint64_t mac_source_address_mask, 
                                          uint64_t mac_destination_address, uint64_t mac_destination_address_mask, uint16_t mac_ethertype,
                                          uint16_t mac_ethertype_mask) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetPacketTrapConfig_arg_t *arg =
        (canopus::IPHI_SetEthernetPacketTrapConfig_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x198;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->mac_source_address = mac_source_address;
    arg->mac_source_address_mask = mac_source_address_mask;
    arg->mac_destination_address = mac_destination_address;
    arg->mac_destination_address_mask = mac_destination_address_mask;
    arg->mac_ethertype = mac_ethertype;
    arg->mac_ethertype_mask = mac_ethertype_mask;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *Canopus_DSP::GetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetPacketTrapConfig_arg_t *arg = (canopus::IPHI_GetEthernetPacketTrapConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x199;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x28;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetEthernetFec(uint8_t channel, uint8_t bypass_correction_enable, uint8_t bypass_indication_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetFec_arg_t *arg = (canopus::IPHI_SetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x196;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->bypass_correction_enable = bypass_correction_enable ? 1 : 0;
    arg->bypass_indication_enable = bypass_indication_enable ? 1 : 0;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}    

canopus::IPHI_GetEthernetFec_rsp_t *Canopus_DSP::GetEthernetFec(uint8_t channel, canopus::IPHI_GetEthernetFec_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetFec_arg_t *arg = (canopus::IPHI_GetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x197;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *Canopus_DSP::GetEthernetIdleTrafficTimer(uint8_t channel, canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetIdleTrafficTimer_arg_t *arg = (canopus::IPHI_GetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x22F;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t timer_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetIdleTrafficTimer_arg_t *arg = (canopus::IPHI_SetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x22E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->timer_value = timer_value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}


#if 0
bool Canopus_DSP::SetEthernetFec(uint8_t channel, uint8_t bypass_correction_enable, uint8_t bypass_indication_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetFec_arg_t *arg =
        (canopus::IPHI_SetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x196;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->bypass_correction_enable = bypass_correction_enable;
    arg->bypass_indication_enable = bypass_indication_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}    
canopus::IPHI_GetEthernetFec_rsp_t *Canopus_DSP::GetEthernetFec(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetFec_arg_t *arg = (canopus::IPHI_GetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x197;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (canopus::IPHI_GetEthernetFec_rsp_t *)&rsp_;
}
 
bool Canopus_DSP::SetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, uint16_t max_packet_length,
                                        uint16_t max_broad_multi_length, uint16_t max_jabber_length) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetMaxFrameLength_arg_t *arg =
        (canopus::IPHI_SetEthernetMaxFrameLength_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x19B;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->max_packet_length = max_packet_length;
    arg->max_broad_multi_length = max_broad_multi_length;
    arg->max_jabber_length = max_jabber_length;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}


canopus::IPHI_GetEthernetMaxFrameLength_rsp_t *Canopus_DSP::GetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetMaxFrameLength_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetMaxFrameLength_arg_t *arg = (canopus::IPHI_GetEthernetMaxFrameLength_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x19C;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0xC;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t timer_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetIdleTrafficTimer_arg_t *arg =
        (canopus::IPHI_SetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x22E;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->timer_value = timer_value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *Canopus_DSP::GetEthernetIdleTrafficTimer(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetIdleTrafficTimer_arg_t *arg = (canopus::IPHI_GetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x22F;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *)&rsp_;
}
bool Canopus_DSP::SetPcsFramePauseConfig(uint64_t frame_pause_source_address, uint64_t frame_pause_destination_address, uint8_t	frame_pause_enable,
	                                 uint8_t frame_pause_time_override_enable, uint16_t	frame_pause_time_override_value, uint8_t frame_pause_gap_override_enable,
	                                 uint8_t frame_pause_gap_override_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPcsFramePauseConfig_arg_t *arg =
        (canopus::IPHI_SetPcsFramePauseConfig_arg_t *)&arg_;
    arg->header.Length = 0x20;
    arg->header.Command = 0x215;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->frame_pause_source_address = frame_pause_source_address;
    arg->frame_pause_destination_address = frame_pause_destination_address;
    arg->frame_pause_enable = frame_pause_enable;
    arg->frame_pause_time_override_enable = frame_pause_time_override_enable;
    arg->frame_pause_time_override_value = frame_pause_time_override_value;
    arg->frame_pause_gap_override_enable = frame_pause_gap_override_enable;
    arg->frame_pause_gap_override_value = frame_pause_gap_override_value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
 
canopus::IPHI_GetPcsFramePauseConfig_rsp_t *Canopus_DSP::GetPcsFramePauseConfig(canopus::IPHI_GetPcsFramePauseConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsFramePauseConfig_arg_t *arg = (canopus::IPHI_GetPcsFramePauseConfig_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x216;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x1C;
    arg->header.Reserved = 0x0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetEthernetBjAmConfig(uint8_t	channel, uint8_t four_lane_pmd) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEthernetBjAmConfig_arg_t *arg =
        (canopus::IPHI_SetEthernetBjAmConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x23D;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->four_lane_pmd = four_lane_pmd;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetEthernetBjAmConfig_rsp_t *Canopus_DSP::GetEthernetBjAmConfig(uint8_t channel, canopus::IPHI_GetEthernetBjAmConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetBjAmConfig_arg_t *arg = (canopus::IPHI_GetEthernetBjAmConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x23E;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
#endif  // 0

#endif  //HAS_ETHERNET
    // 6.4 Framer - Overhead Access
#if HAS_OHA

bool Canopus_DSP::SetOhaGlobalConfig(uint8_t sgmii_channel, uint8_t sgmii_rate, uint8_t lpbk_mode, uint8_t rx_discard_on_address_mismatch,
                            uint64_t tx_mac_src_address, uint64_t tx_mac_dst_address){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOhaGlobalConfig_arg_t *arg = (canopus::IPHI_SetOhaGlobalConfig_arg_t *)&arg_;
    canopus::IPHI_SetOhaGlobalConfig(arg);
    // arg->header.Length = 0x1C;
    // arg->header.Command = 0x1C4;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x4;
    // arg->header.Reserved = 0x0;
    arg->sgmii_channel = sgmii_channel;
    arg->sgmii_rate = sgmii_rate;
    arg->lpbk_mode = lpbk_mode;
    arg->rx_discard_on_address_mismatch = rx_discard_on_address_mismatch;
    arg->tx_mac_src_address = tx_mac_src_address;
    arg->tx_mac_dst_address = tx_mac_dst_address;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOhaGlobalConfig_rsp_t *Canopus_DSP::GetOhaGlobalConfig(uint8_t sgmii_channel, canopus::IPHI_GetOhaGlobalConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOhaGlobalConfig_arg_t *arg = (canopus::IPHI_GetOhaGlobalConfig_arg_t *)&arg_;
    canopus::IPHI_GetOhaGlobalConfig(arg);
    // arg->header.Length = 0xC;
    // arg->header.Command = 0x1C5;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x18;
    // arg->header.Reserved = 0x0;
    arg->sgmii_channel = sgmii_channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOhaGlobalStatus_rsp_t *Canopus_DSP::GetOhaGlobalStatus(uint8_t sgmii_channel, canopus::IPHI_GetOhaGlobalStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOhaGlobalStatus_arg_t *arg = (canopus::IPHI_GetOhaGlobalStatus_arg_t *)&arg_;
    canopus::IPHI_GetOhaGlobalStatus(arg);
    // arg->header.Length = 0xC;
    // arg->header.Command = 0x1C6;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x14;
    // arg->header.Reserved = 0x0;
    arg->sgmii_channel = sgmii_channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtnOhaConfig(uint8_t channel, uint8_t map_level, uint8_t sgmii_channel,
                              uint8_t *add_byte_select, uint8_t *add_byte_mask,
                              uint8_t add_mfas_align, uint8_t *drop_byte_select,
                              uint8_t drop_ohbu_length, uint8_t port_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtnOhaConfig_arg_t *arg = (canopus::IPHI_SetOtnOhaConfig_arg_t *)&arg_;
    canopus::IPHI_SetOtnOhaConfig(arg);
    // arg->header.Length = 0xD0;
    // arg->header.Command = 0x1C8;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x4;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->sgmii_channel = sgmii_channel;
    for (int i = 0; i < 64; i++) {
        arg->add_byte_select[i] = add_byte_select[i];
        arg->add_byte_mask[i] = add_byte_mask[i];
        arg->drop_byte_select[i] = drop_byte_select[i];
    }
    arg->add_mfas_align = add_mfas_align;
    arg->drop_ohbu_length = drop_ohbu_length;
    arg->port_enable = port_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtnOhaConfig_rsp_t *Canopus_DSP::GetOtnOhaConfig(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhaConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhaConfig_arg_t *arg = (canopus::IPHI_GetOtnOhaConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtnOhaConfig(arg);
    // arg->header.Length = 0xC;
    // arg->header.Command = 0x1C7;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0xC8;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetFlexeOhaConfig(uint8_t channel, uint8_t sgmii_channel, uint8_t drop_ohbu_length,
                                uint8_t add_pcs_mask, uint8_t port_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexeOhaConfig_arg_t *arg = (canopus::IPHI_SetFlexeOhaConfig_arg_t *)&arg_;
    canopus::IPHI_SetFlexeOhaConfig(arg);
    // arg->header.Length = 0x10;
    // arg->header.Command = 0x1D4;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x4;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->sgmii_channel = sgmii_channel;
    arg->add_pcs_mask = add_pcs_mask;
    arg->drop_ohbu_length = drop_ohbu_length;
    arg->port_enable = port_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetFlexeOhaConfig_rsp_t *Canopus_DSP::GetFlexeOhaConfig(uint8_t channel, canopus::IPHI_GetFlexeOhaConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexeOhaConfig_arg_t *arg = (canopus::IPHI_GetFlexeOhaConfig_arg_t *)&arg_;
    canopus::IPHI_GetFlexeOhaConfig(arg);
    // arg->header.Length = 0xC;
    // arg->header.Command = 0x1D3;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x8;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetFlexoOhaConfig(uint8_t channel, uint8_t sgmii_channel, uint8_t *add_byte_select,
                                uint8_t *add_byte_mask, uint8_t *drop_byte_select, uint8_t drop_ohbu_length,
                                uint8_t mfas_insertion_enable, uint8_t port_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetFlexoOhaConfig_arg_t *arg = (canopus::IPHI_SetFlexoOhaConfig_arg_t *)&arg_;
    canopus::IPHI_SetFlexoOhaConfig(arg);
    // arg->header.Length = 0x88;
    // arg->header.Command = 0x1CE;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x4;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->sgmii_channel = sgmii_channel;
    for (int i = 0; i < 40; i++) {
        arg->add_byte_select[i] = add_byte_select[i];
        arg->add_byte_mask[i] = add_byte_mask[i];
        arg->drop_byte_select[i] = drop_byte_select[i];
    }
    arg->drop_ohbu_length = drop_ohbu_length;
    arg->mfas_insertion_enable = mfas_insertion_enable;
    arg->port_enable = port_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetFlexoOhaConfig_rsp_t *Canopus_DSP::GetFlexoOhaConfig(uint8_t channel, canopus::IPHI_GetFlexoOhaConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexoOhaConfig_arg_t *arg = (canopus::IPHI_GetFlexoOhaConfig_arg_t *)&arg_;
    canopus::IPHI_GetFlexoOhaConfig(arg);
    // arg->header.Length = 0xC;
    // arg->header.Command = 0x1CD;
    // arg->header.Tag = 0x0;
    // arg->header.MaxResponse = 0x80;
    // arg->header.Reserved = 0x0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
#endif //End of HAS_OHA

    // 7.1 Operation - Configuration
bool Canopus_DSP::SetHostBallMap(uint8_t *hrx_mapping, uint8_t *htx_mapping) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostBallMap_arg_t *arg = (canopus::IPHI_SetHostBallMap_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x103;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->hrx_mapping[0] = hrx_mapping[0];
    arg->hrx_mapping[1] = hrx_mapping[1];
    arg->hrx_mapping[2] = hrx_mapping[2];
    arg->hrx_mapping[3] = hrx_mapping[3];
    arg->htx_mapping[0] = htx_mapping[0];
    arg->htx_mapping[1] = htx_mapping[1];
    arg->htx_mapping[2] = htx_mapping[2];
    arg->htx_mapping[3] = htx_mapping[3];
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetHostBallMap_rsp_t *Canopus_DSP::GetHostBallMap(canopus::IPHI_GetHostBallMap_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostBallMap_arg_t *arg = (canopus::IPHI_GetHostBallMap_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x104;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetTransceiverMode(uint8_t path, uint8_t line_fec, uint8_t pilot_symbol_separation, uint8_t line_shaping,
                                 uint8_t line_modulation, uint32_t bcd_mode, uint8_t ltx_osr, uint8_t lrx_osr, uint32_t reference_clock,
                                 uint8_t *signal_type, uint8_t *line_mapping, uint8_t host_modulation) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetTransceiverMode_arg_t *arg = (canopus::IPHI_SetTransceiverMode_arg_t *)&arg_;
    arg->header.Length = 0x20;
    arg->header.Command = 0x100;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    //  arg->path = path;
    arg->line_fec = line_fec;
    arg->pilot_symbol_separation = pilot_symbol_separation;
    arg->line_shaping = line_shaping;
    arg->line_modulation = line_modulation;
    arg->bcd_mode = bcd_mode;
    arg->ltx_osr = ltx_osr;
    arg->lrx_osr = lrx_osr;
    //  arg->reference_clock = reference_clock;
    arg->signal_type[0] = signal_type[0];
    arg->signal_type[1] = signal_type[1];
    arg->signal_type[2] = signal_type[2];
    arg->signal_type[3] = signal_type[3];
    arg->line_mapping[0] = line_mapping[0];
    arg->line_mapping[1] = line_mapping[1];
    arg->line_mapping[2] = line_mapping[2];
    arg->line_mapping[3] = line_mapping[3];
    arg->host_modulation = host_modulation;
    SetTransceiverMode_flag = true;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetTransceiverMode_rsp_t *Canopus_DSP::GetTransceiverMode(canopus::IPHI_GetTransceiverMode_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetTransceiverMode_arg_t *arg = (canopus::IPHI_GetTransceiverMode_arg_t *)&arg_;
    canopus::IPHI_GetTransceiverMode(arg);
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetHostDynamicReprovisioning(uint8_t channel, uint8_t signal_type) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostDynamicReprovisioning_arg_t *arg = (canopus::IPHI_SetHostDynamicReprovisioning_arg_t *)&arg_;
    canopus::IPHI_SetHostDynamicReprovisioning(arg);
    arg->channel = channel;
    arg->signal_type = signal_type;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::ControlTask(uint8_t bRoutineSelect, uint8_t bAction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ControlTask_arg_t *arg = (canopus::IPHI_ControlTask_arg_t *)&arg_;
    arg->header.Length = 16;
    arg->header.Command = 0x2;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->bRoutineSelect = bRoutineSelect;
    arg->bAction = bAction;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
#ifdef HAS_DSP_DELAY      
    utils::rtos::delay(500); // DSP_DELAY
#endif    
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_ControlAvs_rsp_t *Canopus_DSP::ControlAvs(
    uint8_t Ctrl, uint8_t Vstep, uint16_t CurrentV, uint8_t AVSAnalysisMode, uint8_t AVSRate, uint8_t Prv, canopus::IPHI_ControlAvs_rsp_t *data) {
    res_acquire(WAIT);
#ifdef DEBUG
    // utils::debug::printf("real AVSRate=%d \n", AVSRate);
#endif
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ControlAvs_arg_t *arg = (canopus::IPHI_ControlAvs_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x211;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x18;
    arg->header.Reserved = 0;
    arg->Ctrl = Ctrl;
    arg->Vstep = Vstep;
    arg->CurrentV = CurrentV;
    arg->AVSAnalysisMode = AVSAnalysisMode;
    arg->AVSRate = AVSRate;
    arg->Prv = Prv;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::ArmAvsBoost(uint32_t persistence_time, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ArmAvsBoost_arg_t *arg = (canopus::IPHI_ArmAvsBoost_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x2c4;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->persistence_time = persistence_time;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
    // 7.2 Operation-Alarm
canopus::IPHI_GetOtnOhpAlarms_rsp_t *Canopus_DSP::GetOtnOhpAlarms(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhpAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpAlarms_arg_t *arg = (canopus::IPHI_GetOtnOhpAlarms_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x161;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x10;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOtnAlarms_rsp_t *Canopus_DSP::GetOtnAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetOtnAlarms_rsp_t *data) {
    // if (!res_acquire(NOWAIT))
    //     return NULL;
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnAlarms_arg_t *arg = (canopus::IPHI_GetOtnAlarms_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x15F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOtnGmpAlarms_rsp_t *Canopus_DSP::GetOtnGmpAlarms(uint8_t channel, canopus::IPHI_GetOtnGmpAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnGmpAlarms_arg_t *arg = (canopus::IPHI_GetOtnGmpAlarms_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x160;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xc;
    arg->header.Reserved = 0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

#if HAS_ETHERNET    
canopus::IPHI_GetEthernetAlarms_rsp_t *Canopus_DSP::GetEthernetAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetAlarms_arg_t *arg = (canopus::IPHI_GetEthernetAlarms_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x162;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
#endif

canopus::IPHI_GetFlexOAlarms_rsp_t *Canopus_DSP::GetFlexOAlarms(uint8_t channel, canopus::IPHI_GetFlexOAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexOAlarms_arg_t *arg = (canopus::IPHI_GetFlexOAlarms_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x163;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetFlexEAlarms_rsp_t *Canopus_DSP::GetFlexEAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetFlexEAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFlexEAlarms_arg_t *arg = (canopus::IPHI_GetFlexEAlarms_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x164;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xC;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

    // 7.3 Operation-Performance Monitors
bool Canopus_DSP::SetPerformanceMonitorTriggerSource(uint8_t trigger_source) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPerformanceMonitorTriggerSource_arg_t *arg = (canopus::IPHI_SetPerformanceMonitorTriggerSource_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x16A;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->trigger_source = trigger_source;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtnOhpPmCounters_rsp_t *Canopus_DSP::GetOtnOhpPmCounters(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpPmCounters_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtnOhpPmCounters_arg_t *arg = (canopus::IPHI_GetOtnOhpPmCounters_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x168;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x18;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->layer_level = layer_level;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetFawErrorStatistics_rsp_t *Canopus_DSP::GetFawErrorStatistics(canopus::IPHI_GetFawErrorStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetFawErrorStatistics_arg_t *arg = (canopus::IPHI_GetFawErrorStatistics_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x165;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *Canopus_DSP::GetErrorCorrectionStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetErrorCorrectionStatistics_arg_t *arg = (canopus::IPHI_GetErrorCorrectionStatistics_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x167;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 132;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetPcsErrorStatistics_rsp_t *Canopus_DSP::GetPcsErrorStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetPcsErrorStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsErrorStatistics_arg_t *arg = (canopus::IPHI_GetPcsErrorStatistics_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x166;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x84;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

#if HAS_ETHERNET
canopus::IPHI_GetEthernetCounters_rsp_t *Canopus_DSP::GetEthernetCounters(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetCounters_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEthernetCounters_arg_t *arg = (canopus::IPHI_GetEthernetCounters_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x169;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8C;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
#endif

    // 7.4 Operation-Optical Monitors
bool Canopus_DSP::SetOpticalMonitorTriggerSource(uint8_t trigger_source, uint8_t interval) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOpticalMonitorTriggerSource_arg_t *arg = (canopus::IPHI_SetOpticalMonitorTriggerSource_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x20A;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->trigger_source = trigger_source;
    arg->interval = interval;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    #ifdef HAS_DSP_DELAY      
    utils::rtos::delay(500); // DSP_DELAY
    #endif  
    return status == DSP_API_COMMAND_SUCCESS ? true : false;

}

canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *Canopus_DSP::GetLineOpticalChannelMonitorsAll(canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLineOpticalChannelMonitorsAll_arg_t *arg = (canopus::IPHI_GetLineOpticalChannelMonitorsAll_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x141;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xA8;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOpticalMonitorsConfig(uint8_t action, uint8_t lut, uint16_t *vectors) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOpticalMonitorsConfig_arg_t *arg = (canopus::IPHI_SetOpticalMonitorsConfig_arg_t *)&arg_;
    arg->header.Length = 0x4C;
    arg->header.Command = 0x219;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->action = action;
    arg->lut = lut;
    for (int i = 0; i < 32; i++)
        arg->arg_array[i] = vectors[i];
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

    // 7.5 Operation - Firmware
canopus::IPHI_ReadFirmwareInformation_rsp_t *Canopus_DSP::ReadFirmwareInformation(canopus::IPHI_ReadFirmwareInformation_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ReadFirmwareInformation_arg_t *arg = (canopus::IPHI_ReadFirmwareInformation_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x1e1;
    arg->header.Tag = 0;
    // arg->header.MaxResponse = 0x50;
    arg->header.MaxResponse = 0x5c;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::TriggerMonitors(void) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_TriggerMonitors_arg_t *arg = (canopus::IPHI_TriggerMonitors_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x16C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::Hlupgrade(uint8_t action) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_Hlupgrade_arg_t *arg = (canopus::IPHI_Hlupgrade_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x8;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0;
    arg->action = action;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
#if HAS_OHA
bool Canopus_DSP::SetOhaFw(uint8_t action) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOhaFw_arg_t *arg = (canopus::IPHI_SetOhaFw_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x256;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->action = action;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOhaFw_rsp_t *Canopus_DSP::GetOhaFw(canopus::IPHI_GetOhaFw_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOhaFw_arg_t *arg = (canopus::IPHI_GetOhaFw_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x257;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::LoadOhaFw(uint16_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_LoadOhaFw_arg_t *arg = (canopus::IPHI_LoadOhaFw_arg_t *)&arg_;
    arg->header.Length = 0x168;
    arg->header.Command = 0x259;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    for (int i = 0; i < 176; i++) {
        arg->data[i] = data[i]; //litttle endian
    }
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOhaFwVersion_rsp_t *Canopus_DSP::GetOhaFwVersion(canopus::IPHI_GetOhaFwVersion_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOhaFwVersion_arg_t *arg = (canopus::IPHI_GetOhaFwVersion_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x262;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;   
}
#endif

    // 7.6 Operation - Reset
bool Canopus_DSP::ResetTransceiver(uint8_t path) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ResetTransceiver_arg_t *arg = (canopus::IPHI_ResetTransceiver_arg_t *)&arg_;
    canopus::IPHI_ResetTransceiver(arg);
    arg->path = path;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

bool Canopus_DSP::RelinkHostEgress(uint8_t lane) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_RelinkHostEgress_arg_t *arg = (canopus::IPHI_RelinkHostEgress_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0xF6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

    // 7.7 Operation - Temperature
canopus::IPHI_GetTemperature_rsp_t *Canopus_DSP::GetTemperature(
    uint8_t sensor_id_0, uint8_t sensor_id_1, uint8_t sensor_id_2, uint8_t sensor_id_3, canopus::IPHI_GetTemperature_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetTemperature_arg_t *arg = (canopus::IPHI_GetTemperature_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1e6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    arg->sensor_id_0 = sensor_id_0;
    arg->sensor_id_1 = sensor_id_1;
    arg->sensor_id_2 = sensor_id_2;
    arg->sensor_id_3 = sensor_id_3;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

    // 8.1 Test Features - Test Patterns
bool Canopus_DSP::SetPcsTestPatternGeneratorConfig(
    uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPcsTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_SetPcsTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x17f;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->pcs_signal_type = pcs_signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}
canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t *Canopus_DSP::GetPcsTestPatternGeneratorConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_GetPcsTestPatternGeneratorConfig_arg_t *)&arg_;
    canopus::IPHI_GetPcsTestPatternGeneratorConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetPcsTestPatternCheckerConfig(
    uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetPcsTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_SetPcsTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x181;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->pcs_signal_type = pcs_signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t *Canopus_DSP::GetPcsTestPatternCheckerConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_GetPcsTestPatternCheckerConfig_arg_t *)&arg_;
    canopus::IPHI_GetPcsTestPatternCheckerConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
bool Canopus_DSP::SetOtuServerTestPatternGeneratorConfig(uint8_t channel, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17A;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->signal_type = signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t *Canopus_DSP::GetOtuServerTestPatternGeneratorConfig(uint8_t channel, canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtuServerTestPatternGeneratorConfig(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtuServerTestPatternCheckerConfig(uint8_t channel, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->signal_type = signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t *Canopus_DSP::GetOtuServerTestPatternCheckerConfig(uint8_t channel, canopus::IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtuServerTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_GetOtuServerTestPatternCheckerConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtuServerTestPatternCheckerConfig(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetCoreCfecTestPatternCheckerConfig(uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x18b;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_type = signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

bool Canopus_DSP::SetCoreCfecTestPatternGeneratorConfig(uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x189;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_type = signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t *Canopus_DSP::GetCoreCfecTestPatternCheckerStatistics(canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t *data) { 
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t *arg = (canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x212;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtuClientTestPatternGeneratorConfig(
    uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t keep_incoming_fs, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x176;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->signal_type = signal_type;
    arg->keep_incoming_fs = keep_incoming_fs;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t *Canopus_DSP::GetOtuClientTestPatternGeneratorConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t *data) { 
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtuClientTestPatternGeneratorConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOtuClientTestPatternCheckerConfig(
    uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x178;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->signal_type = signal_type;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t *Canopus_DSP::GetOtuClientTestPatternCheckerConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_GetOtuClientTestPatternCheckerConfig_arg_t *)&arg_;
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetHostUnframedTestPatternGeneratorConfig(
    uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *arg =
        (canopus::IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x16D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->prbs_type_1 = prbs_type_1;
    arg->prbs_type_2 = prbs_type_2;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t *Canopus_DSP::GetHostUnframedTestPatternGeneratorConfig(uint8_t dual, canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t *arg = (canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t *)&arg_;
    canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig(arg);
    arg->dual = dual;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetHostUnframedTestPatternCheckerConfig(
    uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x16F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->prbs_type_1 = prbs_type_1;
    arg->prbs_type_2 = prbs_type_2;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t *Canopus_DSP::GetHostUnframedTestPatternCheckerConfig(uint8_t dual, canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t *arg = (canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t *)&arg_;
    canopus::IPHI_GetHostUnframedTestPatternCheckerConfig(arg);
    arg->dual = dual;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;    
}

canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *Canopus_DSP::GetHostUnframedTestPatternCheckerStatistics(
    uint8_t lane, canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *arg =
        (canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x175;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    arg->lane = lane;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *Canopus_DSP::GetPcsTestPatternCheckerStatistics(
    uint8_t channel, uint8_t direction, canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetPcsTestPatternCheckerStatistics_arg_t *arg = (canopus::IPHI_GetPcsTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x183;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *Canopus_DSP::GetOtuTestPatternCheckerStatistics(
    uint8_t channel, uint8_t direction, canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetOtuTestPatternCheckerStatistics_arg_t *arg = (canopus::IPHI_GetOtuTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 68;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
    // 8.2 Test Features - Internal Loopbacks
bool Canopus_DSP::SetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetLoopbackMode_arg_t *arg = (canopus::IPHI_SetLoopbackMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x105;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lpbk_mode = lpbk_mode;
    arg->channel = channel;
    arg->enable = enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetLoopbackMode_rsp_t* Canopus_DSP::GetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, canopus::IPHI_GetLoopbackMode_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetLoopbackMode_arg_t *arg = (canopus::IPHI_GetLoopbackMode_arg_t *)&arg_;
    canopus::IPHI_GetLoopbackMode(arg);
    arg->lpbk_mode = lpbk_mode;
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}
    // 8.3 Test Features - Internal Data Capture

bool Canopus_DSP::RunDiagnosticUnitCapture(uint8_t signal_source) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_RunDiagnosticUnitCapture_arg_t *arg = (canopus::IPHI_RunDiagnosticUnitCapture_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1d9;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_source = signal_source;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetDiagnosticUnitCaptureData_rsp_t *Canopus_DSP::GetDiagnosticUnitCaptureData() {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetDiagnosticUnitCaptureData_arg_t *arg = (canopus::IPHI_GetDiagnosticUnitCaptureData_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x1DA;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x188;
    arg->header.Reserved = 0;
    // api_sub(arg->header.Length, (uint8_t *)arg, (uint8_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]));
    uint8_t status;
    api_sub(arg->header.Length, (uint8_t *)arg, (uint8_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]), &status);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? (canopus::IPHI_GetDiagnosticUnitCaptureData_rsp_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]): NULL;
}

bool Canopus_DSP::ReleaseDiagnosticUnit(void) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ReleaseDiagnosticUnit_arg_t *arg = (canopus::IPHI_ReleaseDiagnosticUnit_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x238;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

    // 8.4 Test Features - GPIO
bool Canopus_DSP::SetGpio(uint8_t gpio_id, uint8_t gpio_direction, uint8_t gpio_status) { 
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetGpio_arg_t *arg = (canopus::IPHI_SetGpio_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1DB;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->gpio_id = gpio_id;
    arg->gpio_direction = gpio_direction;
    arg->gpio_status = gpio_status;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

bool Canopus_DSP::SetGpioMap(uint32_t register_addr, uint8_t gpio_id, uint8_t bit_number, uint8_t gpio_direction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetGpioMap_arg_t *arg = (canopus::IPHI_SetGpioMap_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1DD;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->register_addr = register_addr;
    arg->gpio_id = gpio_id;
    arg->bit_number = bit_number;
    arg->gpio_direction = gpio_direction;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}
    // 8.5 Test Features - Register R/W
canopus::IPHI_ReadRegister_rsp_t *Canopus_DSP::ReadRegister(uint32_t address, canopus::IPHI_ReadRegister_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ReadRegister_arg_t *arg = (canopus::IPHI_ReadRegister_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1e4;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->address = address;

    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::WriteRegister(uint32_t address, uint32_t value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_WriteRegister_arg_t *arg = (canopus::IPHI_WriteRegister_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1e3;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->address = address;
    arg->value = value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

uint32_t Canopus_DSP::read_register(uint32_t address) {
    canopus::IPHI_ReadRegister_rsp_t _tmp;    
    canopus::IPHI_ReadRegister_rsp_t *rsp = ReadRegister(address, &_tmp);
    return rsp->value;
}

void Canopus_DSP::write_bit_field(uint32_t address, uint32_t mask, uint32_t value) {
    uint32_t read = read_register(address);
    read &= ~mask;
    read |= (value & mask);
    WriteRegister(address, value);
}

void Canopus_DSP::register_bit_write(uint32_t addrs, uint8_t bit_end, uint8_t bit_init, uint32_t data) {
    uint32_t read = read_register(addrs);
    uint32_t mask = app::msa::get_mask(bit_end, bit_init);
    read &= ~mask;
    read |= (data << bit_init) & mask;
    WriteRegister(addrs, read);
}
    // 8.6 Test Features - Miscelaneous
canopus::IPHI_ExceptionBacktrace_rsp_t *Canopus_DSP::ExceptionBacktrace(uint8_t processorId, canopus::IPHI_ExceptionBacktrace_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ExceptionBacktrace_arg_t *arg = (canopus::IPHI_ExceptionBacktrace_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x88;
    arg->header.Reserved = 0;
    arg->processorId = processorId;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetOverrideDefaultConfig(uint8_t param_index, uint32_t value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetOverrideDefaultConfig_arg_t *arg =
        (canopus::IPHI_SetOverrideDefaultConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1EE;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->param_index = param_index;
    arg->value = value;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

canopus::IPHI_GetDisruptionTime_rsp_t *Canopus_DSP::GetDisruptionTime(canopus::IPHI_GetDisruptionTime_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetDisruptionTime_arg_t *arg = (canopus::IPHI_GetDisruptionTime_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x23F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetBerThresholdToGpio(uint8_t ber_threshold_base, uint8_t ber_threshold_exp, uint8_t host_ber_threshold_base,	uint8_t	host_ber_threshold_exp, uint8_t	line_gpio_id, uint8_t host_gpio_id) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetBerThresholdToGpio_arg_t *arg = (canopus::IPHI_SetBerThresholdToGpio_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x29C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->ber_threshold_base = ber_threshold_base;
    arg->ber_threshold_exp = ber_threshold_exp;
    arg->host_ber_threshold_base = host_ber_threshold_base;
    arg->host_ber_threshold_exp = host_ber_threshold_exp;
    arg->line_gpio_id = line_gpio_id;
    arg->host_gpio_id = host_gpio_id;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;
}

// Encryption
bool Canopus_DSP::SetEncryptionConfig(uint8_t channel, uint8_t direction, uint8_t mode, uint8_t switch_mode, uint64_t key_lifetime, uint8_t consequent_actions_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEncryptionConfig_arg_t *arg = (canopus::IPHI_SetEncryptionConfig_arg_t *)&arg_;
    canopus::IPHI_SetEncryptionConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    arg->mode = mode;
    arg->switch_mode = switch_mode;
    arg->key_lifetime = key_lifetime;
    arg->consequent_actions_enable = consequent_actions_enable;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

canopus::IPHI_GetEncryptionConfig_rsp_t *Canopus_DSP::GetEncryptionConfig(uint8_t channel, uint8_t direction, canopus::IPHI_GetEncryptionConfig_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEncryptionConfig_arg_t *arg = (canopus::IPHI_GetEncryptionConfig_arg_t *)&arg_;
    canopus::IPHI_GetEncryptionConfig(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

bool Canopus_DSP::SetEncryptionKeySwitch(uint8_t channel, uint8_t direction, uint8_t *key, uint32_t iv_nonce, uint64_t iv_to_switch){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_SetEncryptionKeySwitch_arg_t *arg = (canopus::IPHI_SetEncryptionKeySwitch_arg_t *)&arg_;
    canopus::IPHI_SetEncryptionKeySwitch(arg);
    arg->channel = channel;
    arg->direction = direction;
    // memset(arg->key, 0, sizeof(arg->key));
    memcpy(arg->key, key, sizeof(arg->key));
    arg->iv_nonce = iv_nonce;
    arg->iv_to_switch = iv_to_switch;

    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false;     

}

canopus::IPHI_GetEncryptionKeySwitch_rsp_t *Canopus_DSP::GetEncryptionKeySwitch(uint8_t	channel, uint8_t direction, canopus::IPHI_GetEncryptionKeySwitch_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEncryptionKeySwitch_arg_t *arg = (canopus::IPHI_GetEncryptionKeySwitch_arg_t *)&arg_;
    canopus::IPHI_GetEncryptionKeySwitch(arg);
    arg->channel = channel;
    arg->direction = direction;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetEncryptorStatus_rsp_t *Canopus_DSP::GetEncryptorStatus(uint8_t	channel, canopus::IPHI_GetEncryptorStatus_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetEncryptorStatus_arg_t *arg = (canopus::IPHI_GetEncryptorStatus_arg_t *)&arg_;
    canopus::IPHI_GetEncryptorStatus(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;
}

canopus::IPHI_GetDecryptorStatus_rsp_t *Canopus_DSP::GetDecryptorStatus(uint8_t	channel, canopus::IPHI_GetDecryptorStatus_rsp_t *data){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_GetDecryptorStatus_arg_t *arg = (canopus::IPHI_GetDecryptorStatus_arg_t *)&arg_;
    canopus::IPHI_GetDecryptorStatus(arg);
    arg->channel = channel;
    uint8_t status = api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? data : NULL;    
}

bool Canopus_DSP::RunEncryptionSingleEntry(uint8_t channel, uint8_t direction, uint8_t *key, uint8_t *aditional_authentication_data, uint8_t *initialization_vector, uint8_t *plaintext_data, uint8_t data_lenght) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_RunEncryptionSingleEntry_arg_t *arg = (canopus::IPHI_RunEncryptionSingleEntry_arg_t *)&arg_;
    canopus::IPHI_RunEncryptionSingleEntry(arg);
    arg->channel = channel;
    arg->direction = direction;
    memcpy(arg->key, key, sizeof(arg->key));
    memcpy(arg->aditional_authentication_data, aditional_authentication_data, sizeof(arg->aditional_authentication_data));
    memcpy(arg->initialization_vector, initialization_vector, sizeof(arg->initialization_vector));
    memcpy(arg->plaintext_data, plaintext_data, sizeof(arg->plaintext_data));
    arg->data_lenght = data_lenght;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}

bool Canopus_DSP::ClearEncryptionReplayAttackAlarm(uint8_t channel){
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(canopus::CanopusApi_arg_t));
    canopus::IPHI_ClearEncryptionReplayAttackAlarm_arg_t *arg = (canopus::IPHI_ClearEncryptionReplayAttackAlarm_arg_t *)&arg_;
    canopus::IPHI_ClearEncryptionReplayAttackAlarm(arg);
    arg->channel = channel;
    uint8_t status = api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return status == DSP_API_COMMAND_SUCCESS ? true : false; 
}
////**************** Canopus offical APIs ***************////


} // namespace dsp
} // namespace ec