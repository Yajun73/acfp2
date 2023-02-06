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

#include "app_odcc.h"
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
    : utils::ActiveObject{"CDB", osPriorityHigh, CDB_STACKSIZE} {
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
        _breath_ticks ++;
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
void CDB::internal_write(uint16_t addr, uint16_t val) {
    if(within(addr) && CDB_BASEADDR != addr) {
        _regs[addr - CDB_BASEADDR] = val;
    }
}
void CDB::internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        internal_write(start_addr, (data >> 0) & 0xffff);
        internal_write(start_addr + 1, (data >> 16) & 0xffff);
        internal_write(start_addr + 2, (data >> 32) & 0xffff);
        internal_write(start_addr + 3, (data >> 48) & 0xffff);
    } else {
        internal_write(start_addr, (data >> 48) & 0xffff);
        internal_write(start_addr + 1, (data >> 32) & 0xffff);
        internal_write(start_addr + 2, (data >> 16) & 0xffff);
        internal_write(start_addr + 3, (data >> 0) & 0xffff);
    }
}

void CDB::internal_write_uint48(uint16_t start_addr, uint64_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        internal_write(start_addr, (data >> 0) & 0xffff);
        internal_write(start_addr + 1, (data >> 16) & 0xffff);
        internal_write(start_addr + 2, (data >> 32) & 0xffff);
    } else {
        internal_write(start_addr, (data >> 32) & 0xffff);
        internal_write(start_addr + 1, (data >> 16) & 0xffff);
        internal_write(start_addr + 2, (data >> 0) & 0xffff);
    }
}

void CDB::write_exponent_odcc(uint16_t addr, float val) {
    uint16_t reg_val = app::odcc::reg_val_from_exponent_odcc(val);
    internal_write(addr, reg_val);
}

uint16_t CDB::internal_read(uint16_t addr) {
    if(within(addr) && CDB_BASEADDR != addr) {
        return _regs[addr - CDB_BASEADDR];
    } 
    return 0xffff;
}

uint32_t CDB::internal_read_uint32(uint16_t start_addr, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {
        return (internal_read(start_addr + 1) << 16) | internal_read(start_addr);        
    } else {
        return (internal_read(start_addr) << 16) | internal_read(start_addr + 1);   
    }
}

uint64_t CDB::internal_read_uint48(uint16_t start_addr, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {
        return ((uint64_t)internal_read(start_addr + 2) << 32) | ((uint64_t)internal_read(start_addr + 1) << 16) | (uint64_t)internal_read(start_addr);
    } else {
        return ((uint64_t)internal_read(start_addr) << 32) | ((uint64_t)internal_read(start_addr + 1) << 16) | (uint64_t)internal_read(start_addr + 2);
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
            case CDB_CMD_CODE::LOG:
                ret = log();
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
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetEthernetCounters_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){  // A B C D X00GE
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //0, ingress, tx, 1: egress rx
                if(0 != sys_ddm.eth_cnts_frm_dir[framer_idx][direct_idx]) {
                    rsp = &sys_odcc.EthernetCounter_buf[framer_idx][direct_idx];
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
    return -1;
    
}

int CDB::pcs_bip() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetPcsErrorStatistics_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != sys_ddm.pcs_err_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = &sys_odcc.PcsErrorStatistics_buf[framer_idx][direct_idx];
                    if (rsp->accum_bip8_count > 0) {
                        write_exponent_odcc(0xAC02 + direct_idx*9*5 + framer_idx*9, (float)rsp->accum_bip8_error_count/(float)rsp->accum_bip8_count);
                        internal_write_uint64(0xAC03 + direct_idx*9*5 + framer_idx*9, rsp->accum_bip8_error_count, pdBIG_ENDIAN); 
                        internal_write_uint64(0xAC07 + direct_idx*9*5 + framer_idx*9, rsp->accum_bip8_count, pdBIG_ENDIAN); 
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }
        _regs[1] = 90;
        return 0;
    } else /*DENEB DSP*/{ 
    }
    return -1;
}

int CDB::host_fec() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            int direct_idx = 1; //1:egress, Host
            if(0 != sys_ddm.err_corr_stat_frm_dir[framer_idx][direct_idx]) {
                rsp = &sys_odcc.HostErrorCorrection_buf[framer_idx];
                if(rsp->accum_bit_count > 0) { // valid rsp
                    //Post FEC                       
                    write_exponent_odcc(0xAC02 + framer_idx*9, (float)rsp->accum_uncorrected_codeword_count/(float)rsp->accum_codeword_count);//BER
                    internal_write_uint64(0xAC03 + framer_idx*9, rsp->accum_uncorrected_codeword_count, pdBIG_ENDIAN);                    
                    internal_write_uint64(0xAC07 + framer_idx*9, rsp->accum_codeword_count, pdBIG_ENDIAN); 
                    //Pre FEC
                    write_exponent_odcc(0xAC2F + framer_idx*9, (float)rsp->accum_corrected_error_count/(float)rsp->accum_bit_count);//BER
                    internal_write_uint64(0xAC30 + framer_idx*9, rsp->accum_corrected_error_count, pdBIG_ENDIAN);                   
                    internal_write_uint64(0xAC34 + framer_idx*9, rsp->accum_bit_count, pdBIG_ENDIAN);                
                }

                utils::rtos::delay(10);  // DSP_DELAY
            }
        }
        _regs[1] = 90;
        return 0;
    } else /*DENEB DSP*/{ 
    }
    return -1;
}

int CDB::oh_cnt() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnOhpPmCounters_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){ //A/B/C/D/X00GE
            for(int map_idx =0; map_idx < 2; map_idx ++) {      //0:host-map(0)  1:line-map(3)
                for(int layer_idx =0; layer_idx < 2; layer_idx ++) {  //0:PM, 1:SM
                    uint8_t map_idx_ddm = map_idx ==0? 0: 3;    //0:host-map(0)  1:line-map(3)
                    if(0 != sys_ddm.otn_ohp_pm_cnt_frm_map[framer_idx][map_idx_ddm]) { 
                        rsp = &sys_odcc.OtnOhpPmCounter_buf[framer_idx][map_idx][layer_idx]; //map-level:host, lay_level:OH_PM
                        internal_write_uint64(0xAC02 + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        internal_write_uint64(0xAC06 + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2, rsp->far_ebc_count, pdBIG_ENDIAN);         
                        internal_write(0xAC0A + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2, (rsp->near_ds ? 1 : 0) << 8 | (rsp->far_ds ? 1 : 0));
                    }
                }
            }
        }
        _regs[1] = 180;
        return 0;
    } else /*DENEB DSP*/{ 
    }
    return -1;
}

int CDB::lldp() {
    if(1 != _regs[1] || _regs[2] > 9) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        uint8_t framer_idx = _regs[2]/2;
        uint8_t direct_idx = _regs[2]%2;
        ec::dsp::canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *rsp1,buff1;
        rsp1 = dsp_canopus.GetEthernetPacketTrapConfig(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], &buff1);
        if (rsp1 != NULL) {
            sys_cdb.internal_write_uint48(0xAC04, rsp1->mac_source_address, pdBIG_ENDIAN);
            sys_cdb.internal_write_uint48(0xAC07, rsp1->mac_destination_address, pdBIG_ENDIAN);
            sys_cdb.internal_write(0xAC0A, rsp1->mac_ethertype & 0xffff);
            sys_msa.internal_write_uint48(0x90D4,rsp1->mac_source_address_mask,pdBIG_ENDIAN); //LLDP_mac_source_address_mask
            sys_msa.internal_write_uint48(0x90D7,rsp1->mac_destination_address_mask,pdBIG_ENDIAN); //LLDP_mac_destination_address_mask
            sys_msa.internal_write(0x90DA,rsp1->mac_ethertype_mask);  //LLDP_mac_ethertype_mask
        }

        // app::odcc::LLDP_ReadEthernetPacketTrap_rsp_t *rsp, _buf;
        // uint8_t clean_memory = 0;
        // uint16_t frame_size = sys_odcc.ReadEthernetPacketTrapWrapper(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], clean_memory, &_buf);
        // rsp = &_buf;
        // sys_cdb.internal_write(0xAC02, rsp->frame_size);
        // sys_cdb.internal_write(0xAC03, rsp->remaining_bytes);
        // memcpy(&sys_cdb._regs[11], rsp->data, sizeof(rsp->data));  //little-endian, ADDR: 0XAC0B ~ 0XAFFD
        // uint8_t bit_status = direct_idx==0? /*ingress*/(4 - framer_idx) + 8: /*egress*/(4 - framer_idx);
        // sys_msa.internal_write_bit(0x9446, bit_status, frame_size == 0? 0:1); //data-captured flag  
        // _regs[1] = rsp->data_size + 9;

        app::odcc::LLDP_ReadEthernetPacketTrap_rsp_t *rsp, _buf;
        memset(&_buf, 0, sizeof(_buf));
        uint8_t clean_memory = 0;
        if(sys_odcc.ReadEthernetPacketTrapWrapper(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Dir[direct_idx], clean_memory, &_buf)) {
            rsp = &_buf;
            // sys_cdb.internal_write(0xAC01, rsp->data_size/2 + 9);
            // sys_cdb.internal_write(0xAC02, rsp->frame_size);
            // sys_cdb.internal_write(0xAC03, rsp->remaining_bytes);
            _regs[1] = (uint16_t)(rsp->data_size/2) + 9;
            _regs[2] = rsp->frame_size;
            _regs[3] = rsp->remaining_bytes;
            uint8_t status_bit = direct_idx==0? /*ingress*/(4 - framer_idx) + 8: /*egress*/(4 - framer_idx);
            // sys_msa.internal_write_bit(0x9446, status_bit, rsp->frame_size == 0? 0:1); //data-captured flag
            sys_msa.internal_write(0x9446, (rsp->frame_size == 0? 0:1)<< status_bit); 
            // if(rsp->frame_size !=0) {
            //     sys_msa.internal_write_bitx(0x9445, 3, 0, 3);   //Captured Packed is available and the first block has been placed in 0xAC00 address locations
            //     sys_msa.internal_write_bitx(0x9445, 7, 4, 0);   // clear action
            //     // return true;
            // } 

        }
        return 0;
    } else /*DENEB DSP*/{ 
    }
    return -1;
}

int CDB::prbs() {
    if(0 != _regs[1]) {
        return -1;
    }
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        return -1;
    }
    //clear data buff
    uint8_t buff_start_offset = 2;
    memset(&_regs[buff_start_offset], 0, 2*(CDB_SIZE - buff_start_offset));
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        //Get PCS Test Pattern BER per Channel GetPcsTestPatternCheckerStatistics
        canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *rsp_pcs; 
        //Get OTU Test Pattern BER per Channel , GetOtuTestPatternCheckerStatistics
        canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp_otu; 
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != sys_ddm.pcs_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {//only one direction 
                    rsp_pcs = &sys_odcc.PcsTestPattern_buf[framer_idx][direct_idx];
                    if (rsp_pcs->accum_bit_count != 0 && rsp_pcs->max_bit_count !=0 && rsp_pcs->min_bit_count != 0) {
                        write_exponent_odcc(0xAC02 + framer_idx*27, (float)rsp_pcs->accum_error_count/(float)rsp_pcs->accum_bit_count);
                        internal_write_uint64(0xAC03 + framer_idx*27, rsp_pcs->accum_error_count, pdBIG_ENDIAN);   
                        internal_write_uint64(0xAC07 + framer_idx*27, rsp_pcs->accum_bit_count, pdBIG_ENDIAN); 
                        write_exponent_odcc(0xAC0B + framer_idx*27, (float)rsp_pcs->max_error_count/(float)rsp_pcs->max_bit_count);
                        internal_write_uint64(0xAC0C + framer_idx*27, rsp_pcs->max_error_count, pdBIG_ENDIAN);   
                        internal_write_uint64(0xAC10 + framer_idx*27, rsp_pcs->max_bit_count, pdBIG_ENDIAN); 
                        write_exponent_odcc(0xAC14 + framer_idx*27, (float)rsp_pcs->min_error_count/(float)rsp_pcs->min_bit_count);
                        internal_write_uint64(0xAC15 + framer_idx*27, rsp_pcs->min_error_count, pdBIG_ENDIAN);   
                        internal_write_uint64(0xAC19 + framer_idx*27, rsp_pcs->min_bit_count, pdBIG_ENDIAN);
                    }
                    utils::rtos::delay(10); // DSP_DELAY
                }

                //1 framer, 1 direction
                if(0 != sys_ddm.otu_server_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) { //odcc: only one frame(x00GE), only one direction(egress)
                    rsp_otu = &sys_odcc.OtuTestPattern_buf;
                    if (rsp_otu->accum_prbs_bit_count != 0 && rsp_otu->max_prbs_bit_count !=0 && rsp_otu->min_prbs_bit_count != 0 && rsp_otu->instant_prbs_bit_count) {
                        write_exponent_odcc(0xAC89, (float)rsp_otu->accum_prbs_error_count/(float)rsp_otu->accum_prbs_bit_count);
                        internal_write_uint64(0xAC8A, rsp_otu->accum_prbs_error_count, pdBIG_ENDIAN);     
                        internal_write_uint64(0xAC8E, rsp_otu->accum_prbs_bit_count, pdBIG_ENDIAN); 
                        write_exponent_odcc(0xAC92, (float)rsp_otu->max_prbs_error_count/(float)rsp_otu->max_prbs_bit_count);
                        internal_write_uint64(0xAC93, rsp_otu->max_prbs_error_count, pdBIG_ENDIAN);     
                        internal_write_uint64(0xAC97, rsp_otu->max_prbs_bit_count, pdBIG_ENDIAN); 
                        write_exponent_odcc(0xAC9B, (float)rsp_otu->min_prbs_error_count/(float)rsp_otu->min_prbs_bit_count);
                        internal_write_uint64(0xAC9C, rsp_otu->min_prbs_error_count, pdBIG_ENDIAN);     
                        internal_write_uint64(0xACA0, rsp_otu->min_prbs_bit_count, pdBIG_ENDIAN);
                        write_exponent_odcc(0xACA4, (float)rsp_otu->instant_prbs_error_count/(float)rsp_otu->instant_prbs_bit_count);
                        internal_write_uint64(0xACA5, rsp_otu->instant_prbs_error_count, pdBIG_ENDIAN);     
                        internal_write_uint64(0xACA9, rsp_otu->instant_prbs_bit_count, pdBIG_ENDIAN);    
                    }
                    utils::rtos::delay(10); // DSP_DELAY
                }
            }
        }
        _regs[1] = 135+36;  //315 = 135+180
        return 0;
    } else /*DENEB DSP*/{ 
    }
    return -1;
}
int CDB::log() {
    // utils::debug::printf("flash.\n");
    switch (_regs[2]) {
    case 0x01 /* read Event Log */: {
        if(3==_regs[1]) {
            uint16_t index_offset = _regs[3];
            uint16_t log_count = _regs[4];
            uint16_t remain_count = 0;
            uint16_t count = logger.export_log(  (uint8_t *)(&_regs[3]), 2*(CDB_SIZE-3), index_offset, log_count, &remain_count);
            _regs[2] = remain_count;
            _regs[1] = count *10 + 1;
        }        
    } break;
    default:
        break;
    }
    return 0;
}

} // namespace cdb
} // namespace msa
} // namespace app
