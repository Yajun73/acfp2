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
#include "prj_common.h"
#include <cassert>
#include <cmath>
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
#include "app_cdb.h"
#include "app_msa.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "bd_ad5592.h"
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"

using namespace ec::dsp;

namespace app {
namespace msa {
namespace cdb {

static bool global_cdb_put_flag = false;
static uint16_t global_cdb_put_val = 0;

uint16_t CDB::_regs[CDB::CDB_SIZE];

CDB::CDB()
    : utils::ActiveObject{"CDB", osPriorityRealtime, CDB_STACKSIZE} {
    initialize();
}

void CDB::initialize() {
    _regs[0] = CDB_STATUS_IDLE << 8 | CDB_IDLE_MESSAGE_READY_FOR_HOST_CMD;
}

void CDB::spin() {
    uint64_t epoch = epoch = ::sys_hrc.current();
    uint64_t span;
    uint16_t val;
    while (true) {
        if (global_cdb_put_flag) {
            val = global_cdb_put_val;
            global_cdb_put_flag = false;
            sys_cdb.cmdDecode(val);
        } else {
            utils::rtos::delay(1);
        }
    }
}

bool CDB::within(uint16_t addr) {
    return (addr >= CDB_BASEADDR) && (addr < CDB_BASEADDR + CDB_SIZE);
}

void CDB::write(uint16_t addr, uint16_t val) {
    if (CDB_BASEADDR != addr) {
        _regs[addr - CDB_BASEADDR] = val;
    } else {
        if ((val >> 8) <= 3) { // command id should not equal cdb status, CDB_CMD_CODE: 0x0exx 0x0fxx
            return;
        }
        _regs[0] = CDB_STATUS_CMD_IN_PROGRESS << 8 | CDB_CIP_MESSAGE_CMD_EXEC; //  0x0203;
        global_cdb_put_val = val;
        global_cdb_put_flag = true; 
    }
}

uint16_t CDB::read(uint16_t addr) {
    uint16_t val = _regs[addr - CDB_BASEADDR];

    if (CDB_BASEADDR == addr) {
        uint8_t cdb_status = _regs[0] >> 8;
        if (cdb_status == CDB_STATUS_CMD_COMPLETED_SUCCEED || cdb_status == CDB_STATUS_CMD_FAILED) {
            _regs[0] = CDB_STATUS_IDLE << 8 | CDB_IDLE_MESSAGE_READY_FOR_HOST_CMD; // 0x0001
            #if CDB_CRC
            crc_insert();   //_regs[0] changed, so re-generate crc 
            #endif
        }
    }

    return val;
}

void CDB::internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        CDB::write(start_addr, (data >> 0) & 0xffff);
        CDB::write(start_addr + 1, (data >> 16) & 0xffff);
        CDB::write(start_addr + 2, (data >> 32) & 0xffff);
        CDB::write(start_addr + 3, (data >> 48) & 0xffff);
    } else {
        CDB::write(start_addr, (data >> 48) & 0xffff);
        CDB::write(start_addr + 1, (data >> 32) & 0xffff);
        CDB::write(start_addr + 2, (data >> 16) & 0xffff);
        CDB::write(start_addr + 3, (data >> 0) & 0xffff);
    }
}

void CDB::swap_big_endian_to_little(uint16_t addr, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        _regs[addr + i] = ((_regs[addr + i] & 0xff) << 8) | (_regs[addr + i] >> 8);
    }
}

void CDB::crc_insert() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = _regs[1] +2;
    if(len > CDB_CRC_MAX_LEN) return;
    crc_accum = Crc32_16bit(crc_accum, &(_regs[2]), len); //calc origin little-endian crc
    _regs[len] =  crc_accum  >> 16;         //MSW big-endian
    _regs[len + 1] =  crc_accum & 0xffff;   
}

bool CDB::crc_check() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = _regs[1] +2;
    if (len > CDB_CRC_MAX_LEN) return false;
    crc_accum = Crc32_16bit(crc_accum, &(_regs[2]), len);
    if(_regs[len] == (crc_accum  >> 16) && _regs[len + 1] == (crc_accum & 0xffff) ) {
        return true;
    } else {
        return false;
    }     
}

void CDB::cmdDecode(uint16_t val) {
#if EN_CDB_CRC
    if(crc_check()) {
#endif
        int ret = 0;
        switch ((CDB_CMD_CODE)val) {
            case CDB_CMD_CODE::ETH_STAT:
                ret = eth_stat();
                break;
            case CDB_CMD_CODE::PCS_BIP:
                ret = pcs_bip();
                break;
            case CDB_CMD_CODE::HOST_FEC:
                ret = host_fec();
                break;
            case CDB_CMD_CODE::OH_CNT:
                ret = oh_cnt();
                break;
            case CDB_CMD_CODE::LLDP:
                ret = lldp();
                break;
            case CDB_CMD_CODE::PRBS:
                ret = prbs();
                break;
            default:    //CMD_CODE_ERR
                ret = -1;
                break;
        }

        if (ret > 0) { // CMD_EXEC_ERR
            _regs[0] = CDB_STATUS_CMD_FAILED << 8 | CDB_CF_MESSAGE_CMD_EXEC_ERR;
        } else if (ret < 0) {   //CMD_CODE_ERR
            _regs[0] = CDB_STATUS_CMD_FAILED << 8 | CDB_CF_MESSAGE_UNKNOWN_CMD;
        } else { // CDB_CMD_DECODE_OK
            _regs[0] = CDB_STATUS_CMD_COMPLETED_SUCCEED << 8 | CDB_CCS_MESSAGE_NO_SPECIFIC_MSG;
        }
#if EN_CDB_CRC
    crc_insert();
    }
#endif
}

int CDB::eth_stat() {
    // utils::debug::printf("eth_stat.\n");
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetEthernetCounters_rsp_t *rsp;
        canopus::IPHI_GetEthernetCounters_rsp_t buf;  
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){  // A B C D X00GE
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //0, ingress, tx, 1: egress rx
                if(0 != sys_ddm.eth_cnts_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetEthernetCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf);
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC02 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_undersize_pkts, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC06 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_64_octets, pdBIG_ENDIAN);         
                        internal_write_uint64(0xAC0A + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_65_to_127_octets, pdBIG_ENDIAN);  
                        internal_write_uint64(0xAC0E + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_128_to_255_octets, pdBIG_ENDIAN);  
                        internal_write_uint64(0xAC12 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_256_to_511_octets, pdBIG_ENDIAN);  
                        internal_write_uint64(0xAC16 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_512_to_1023_octets, pdBIG_ENDIAN); 
                        internal_write_uint64(0xAC1A + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_1024_to_1518_octets, pdBIG_ENDIAN);
                        internal_write_uint64(0xAC1E + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts_1519_to_max_octets, pdBIG_ENDIAN); 
                        internal_write_uint64(0xAC22 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_oversize_pkts, pdBIG_ENDIAN);           
                        internal_write_uint64(0xAC26 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_pkts, pdBIG_ENDIAN);                    
                        internal_write_uint64(0xAC2A + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_octets, pdBIG_ENDIAN);                 
                        internal_write_uint64(0xAC2E + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_broadcast_pkts, pdBIG_ENDIAN);         
                        internal_write_uint64(0xAC32 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_multicast_pkts, pdBIG_ENDIAN);         
                        internal_write_uint64(0xAC36 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_jabbers, pdBIG_ENDIAN);                
                        internal_write_uint64(0xAC3A + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_fragments, pdBIG_ENDIAN);             
                        internal_write_uint64(0xAC3E + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_crcalignerrors, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC42 + (1-direct_idx) * 68 * 5 + framer_idx*68, rsp->ether_stats_packet_trap, pdBIG_ENDIAN);            
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }
            }
        }
        _regs[1] = 680;
        return 0;
    } else /*DENEB DSP*/{ 
    }

    
}

int CDB::pcs_bip() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetPcsErrorStatistics_rsp_t buf;
        canopus::IPHI_GetPcsErrorStatistics_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != sys_ddm.pcs_err_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetPcsErrorStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC03 + direct_idx*9*5 + framer_idx*9, rsp->accum_bip8_error_count, pdBIG_ENDIAN); 
                        internal_write_uint64(0xAC07 + direct_idx*9*5 + framer_idx*9, rsp->accum_bip8_count, pdBIG_ENDIAN); 
                        //TODO: BER
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }
}

int CDB::host_fec() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetErrorCorrectionStatistics_rsp_t buf;
        canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            // for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //0:ingress, Line; 1:egress, Host
            int direct_idx = 1; //1:egress, Host
                if(0 != sys_ddm.err_corr_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetErrorCorrectionStatistics(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if(rsp->accum_bit_count > 0) { // valid rsp
                    // if (rsp != NULL) {
                        //Post FEC
                        //BER
                        sys_msa.write_exponent_odcc(0xAC02 + framer_idx*9, (float)(rsp->accum_uncorrected_codeword_count/rsp->accum_codeword_count));
                        internal_write_uint64(0xAC03 + framer_idx*9, rsp->accum_uncorrected_codeword_count, pdBIG_ENDIAN);                    
                        internal_write_uint64(0xAC07 + framer_idx*9, rsp->accum_codeword_count, pdBIG_ENDIAN); 
                        //Pre FEC
                        //BER
                        sys_msa.write_exponent_odcc(0xAC2F + framer_idx*9, (float)(rsp->accum_corrected_error_count/rsp->accum_bit_count));
                        internal_write_uint64(0xAC30 + framer_idx*9, rsp->accum_corrected_error_count, pdBIG_ENDIAN);                   
                        internal_write_uint64(0xAC34 + framer_idx*9, rsp->accum_bit_count, pdBIG_ENDIAN);        
                        
                        
                    }

                    utils::rtos::delay(10);  // DSP_DELAY
                }
            // }
        }
    } else /*DENEB DSP*/{ 
    }
}

int CDB::oh_cnt() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnOhpPmCounters_rsp_t *rsp;
        canopus::IPHI_GetOtnOhpPmCounters_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            // for(int map_idx =0; map_idx < 4; map_idx ++) {
                uint8_t map_idx =0; //host-map
                if(0 != sys_ddm.otn_ohp_pm_cnt_frm_map[framer_idx][map_idx]) { 
                    //lay_level:OH_PM
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_PM, &buf); //lay_level:OH_PM
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC02 + framer_idx*9, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC06 + framer_idx*9, rsp->far_ebc_count, pdBIG_ENDIAN);         
                        write(0xAC0A + framer_idx*9, (rsp->near_ds ? 1 : 0)>>8 | (rsp->far_ds ? 1 : 0));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                    //lay_level:OH_SM
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_SM, &buf); //lay_level:OH_SM
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC2F + framer_idx*9, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        internal_write_uint64(0xACD3 + framer_idx*9, rsp->far_ebc_count, pdBIG_ENDIAN);         
                        write(0xACD4 + framer_idx*9, (rsp->near_ds ? 1 : 0)>>8 | (rsp->far_ds ? 1 : 0));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }  
                map_idx = 3; //line-map
                if(0 != sys_ddm.otn_ohp_pm_cnt_frm_map[framer_idx][map_idx]) { 
                    //lay_level:OH_PM
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_PM, &buf); //lay_level:OH_PM
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC5C + framer_idx*9, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC60 + framer_idx*9, rsp->far_ebc_count, pdBIG_ENDIAN);         
                        write(0xAC64 + framer_idx*9, (rsp->near_ds ? 1 : 0)>>8 | (rsp->far_ds ? 1 : 0));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                    //lay_level:OH_SM
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_SM, &buf); //lay_level:OH_SM
                    if (rsp != NULL) {
                        internal_write_uint64(0xAC89 + framer_idx*9, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC8D + framer_idx*9, rsp->far_ebc_count, pdBIG_ENDIAN);         
                        write(0xAC91 + framer_idx*9, (rsp->near_ds ? 1 : 0)>>8 | (rsp->far_ds ? 1 : 0));
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                } 
            // }
        }
    } else /*DENEB DSP*/{ 
    }
}

int CDB::lldp() {
    return -1;
}

int CDB::prbs() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
    } else /*DENEB DSP*/{ 
    }
}


} // namespace cdb
} // namespace msa
} // namespace app
