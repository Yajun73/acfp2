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

#include <string.h>
#include "GptLib.h"
#include "prj_common.h"
#include "app_ddm.h"
#include "app_msa.h"
#include "app_vio.h"
#include "oc_itla.h"
#include "mcu_uart.h"
#include "util_clock.h"
#include "util_apc.h"
#include "util_abc.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_log.h"
#include <debugio.h>

namespace oc {
namespace itla {
#if ITLA_MUTEX_EN
const osMutexAttr_t ITLA_MUTEX_ATTR = {
    "ITLA",                                // human readable mutex name
    osMutexRecursive | osMutexPrioInherit, // attr_bits
    NULL,                                  // memory for control block
    0U                                     // size for control block
};

ITLA::ITLA(mcu::uart::UART &uart) : _uart{uart}, mutex_{&ITLA_MUTEX_ATTR}, rst_n{app::vio::DIO::ID::ITLA_OIF_RST_N} {
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
#endif
    _baud_rate = 9600;
    fw_dld_turn_on_flag = false;
}
#else
ITLA::ITLA(mcu::uart::UART &uart) : _uart{uart} {}
#endif

#if 0
uint32_t ITLA::send_and_recv() {
    int result;
    uint32_t ret;

    _uart.write(command_, 4);
    memset(response_, 0, 4);
    result = _uart.read(response_, 4);

    uint8_t times = 0;
    bool has_error = false;
    while (result != mcu::uart::UART_RETURN_OK || !bip4(response_, false) || response_[1] != command_[1]) { // response_[1] = command_[1] =regaddr
#ifdef DEBUG
        if (result == mcu::uart::UART_RETURN_OK) {
            utils::debug::printf("bip4 err!\n");
        }
#endif
        if (times >= 5) {
            has_error = true;
            break;
        }
        times++;

        utils::rtos::delay(1);
        _uart.write(command_, 4);
        memset(response_, 0, 4);
        result = _uart.read(response_, 4);
    }
    ret = has_error ? ITLA_RETURN_ERROR : ((response_[0] << 24) | (response_[1] << 16) | (response_[2] << 8) | response_[3]);
    return ret;
}
#endif

uint32_t ITLA::send_and_recv(const uint16_t cmdDelay_ms, const uint8_t retryTimes, bool clearRX) {
    int retWr, retRd;
    uint32_t ret;
    uint8_t times = 0;
    bool has_error = false;
loop:
    if(clearRX) {
        _uart.clear_rx();
    }
    retWr= _uart.write(command_, 4);
    memset(response_, 0, 4);
    #if HAS_ITLA_DELAY
    sys_hrc.delay(cmdDelay_ms);
    #endif
    retRd = _uart.read(response_, 4);

    if (    retRd != mcu::uart::UART_RETURN_OK || retWr != mcu::uart::UART_RETURN_OK 
            || !bip4(response_, false) || response_[1] != command_[1]) { // response_[1] = command_[1] =regaddr

        if (times++ >= retryTimes) {
#ifdef DEBUG
            utils::debug::printf("itla: send_and_recv retry fail, regaddr=0x%x, retRd=%d, retWr=%d\n", command_[1], retRd, retWr);
#endif  
            has_error = true;
        } else {
            utils::rtos::delay(1);
            goto loop; 
        }      
    }
    ret = has_error ? ITLA_RETURN_ERROR : ((response_[0] << 24) | (response_[1] << 16) | (response_[2] << 8) | response_[3]);
    return ret;
}

bool ITLA::read_is_untrusted() {
    // return task_fsm.is_Ready() && (sys_msa.internal_read(0x9008) >> 3 & 0b111) != 0b111;
    #if REDEFINE_9008
    return !(task_fsm.is_txOffOrAbove() && sys_msa.flag_ItlaRdy && sys_msa.flag_AbcLock);
    #else
    return task_fsm.is_Ready() && (sys_msa.internal_read(0x9008) >> 3 & 0b11) != 0b11; // can read after itla and abc is locked
    #endif
}

uint32_t ITLA::read(uint8_t regaddr, bool clearRX) {
#if !HAS_ITLA
    return 0;
#endif
    mutex_acquire();

    int resultRd, resultWr;
    uint32_t ret;
    uint16_t retry_times =0;
loop:
    command_[0] = 0x0;
    command_[1] = regaddr;
    command_[2] = command_[3] = 0;
    bip4(command_, true);
    if(clearRX) {
        _uart.clear_rx();
    }
    resultWr = _uart.write(command_, 4);
    #if HAS_ITLA_DELAY
    sys_hrc.delay(sys_msa.itla_delay_ms);          //itla need time to prepare data
    #endif
    memset(response_, 0, 4);
    resultRd = _uart.read(response_, 4);
    if (resultRd != mcu::uart::UART_RETURN_OK || resultWr != mcu::uart::UART_RETURN_OK || !bip4(response_, false) || response_[1] != regaddr) {
        ret = ITLA_RETURN_ERROR; // can not call send_and_recv() to loop for regaddr = 0xB
#ifdef DEBUG
        utils::debug::printf("itla::read error, regaddr=0x%x,  resultRd=%d, resultWr=%d\n", regaddr, resultRd, resultWr);
        // #if HAS_LOGGER
        // logger.log_ITLA(command_, response_);
        // #endif 
#endif   
      
    } else {
        ret = (response_[0] << 24) | (response_[1] << 16) | (response_[2] << 8) | response_[3];
    }
#if defined(MCU_MAIN)
    if (ret == ITLA_RETURN_ERROR && regaddr!=CMD_RESET_ENABLE) {
        
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_UART_RETRY,1); //flag
        if(retry_times>ITLA_MAX_RETRY_TIMES){

            #if HAS_LOGGER
            logger.log_ITLA(command_, response_);
            logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_UART_ITLA);
            #endif          
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            mutex_release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
            return ret;
        }

        retry_times ++;
        if(!_ITLA_FW_START && retry_times>ITLA_RETRY_TIMES_BEFORE_RESET) {
            #ifdef DEBUG
                utils::debug::printf("itla::reset");
            #endif
            reset();
        }
        goto loop;
    }
#endif 

    mutex_release();
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_ITLA_RST,0);// clear flag
    return ret;
}

uint32_t ITLA::write(uint8_t regaddr, uint16_t regval, bool clearRX) {
#if !HAS_ITLA
    return 0;
#endif
    mutex_acquire();

    if (regaddr == CMD_CHANNEL || regaddr == CMD_FINE_TUNE_FREQUENCY) {
        #if REDEFINE_9008
        sys_msa.flag_ItlaRdy = false;
        #else
        app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ItlaRdy, 0);
        #endif
        app::msa::MSA::internal_write_bit(0x9009, 1, 0);
    }

#ifdef DEBUG
    utils::debug::printf("itla::write,regaddr=0x%x,regval=%x\n", regaddr, regval);
#endif

    uint32_t ret;
    uint16_t retry_times =0;
loop:
    command_[0] = 0x1;
    command_[1] = regaddr;
    command_[2] = regval >> 8;
    command_[3] = regval & 0xff;
    bip4(command_, true);
    // memset(response_, 0, 4);

    ret = send_and_recv(sys_msa.itla_delay_ms, 5, clearRX);

#if defined(MCU_MAIN)
    if (ret == ITLA_RETURN_ERROR && regaddr!=CMD_RESET_ENABLE) {
#ifdef DEBUG
        if (ret == ITLA_RETURN_ERROR) {
            utils::debug::printf("itla::write ERROR!,regaddr=0x%x,regval=%x\n", regaddr, regval);
        }
#endif        
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_UART_RETRY,1); //flag
        if(retry_times>ITLA_MAX_RETRY_TIMES){
            #if HAS_LOGGER
            logger.log_ITLA(command_, response_);
            logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_UART_ITLA);
            #endif 
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            mutex_release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
            return ret;
        }

        retry_times ++;

        if(!_ITLA_FW_START && retry_times>ITLA_RETRY_TIMES_BEFORE_RESET) {
            #ifdef DEBUG
                utils::debug::printf("itla::reset");
            #endif
            reset();
        }
        goto loop;
    }
#endif
    mutex_release();
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_ITLA_RST,0);// clear flag
    return ret;
}

bool ITLA::bip4(uint8_t *command, bool insert) {
    uint8_t bip_8 = (command[0] & 0x0f) ^ command[1] ^ command[2] ^ command[3];
    uint8_t bip_4 = bip_8 ^ (bip_8 << 4);
    if (insert) {
        command[0] = (command[0] & 0x0f) | (bip_4 & 0xf0);
    }
    if ((command[0] & 0xf0) == (bip_4 & 0xf0))
        return true;
    else
        return false;
}

bool ITLA::check_resp_valid(uint32_t ret) {
    if (ret == ITLA_RETURN_ERROR) {
        return false;
    }
    if (!((ret >> 24) & 0x03)) { // status filed is 0, OK
        return true;
    } else {
        return false;
    }
}

bool ITLA::wip(void) {
    auto regv = read(oc::itla::ITLA::CMD_WIP) & 0xffff;
    return 0x10 != regv && 0x00 != regv;
}

void ITLA::wait_wip(uint16_t timeout_secs) {
    uint64_t lastTime = sys_hrc.current();
    while (wip()) {
        if (llabs(sys_hrc.current() - lastTime) > (uint64_t)timeout_secs * (uint64_t)utils::clock::hrc::TICKS_PER_S) {
                app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
                task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
                return;
            }
        utils::rtos::delay(1);
    }
}
void ITLA::reset(){
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_ITLA_RST,1);//flag

    app::vio::DIO itla_oif_modsel(app::vio::DIO::ID::ITLA_OIF_MODSEL);
    itla_oif_modsel.state(app::vio::DIO::State::LOW);
    sys_hrc.wait_us(10000);
    itla_oif_modsel.state(app::vio::DIO::State::HIGH);
    sys_hrc.wait_us(10000);
    itla_oif_modsel.state(app::vio::DIO::State::LOW);
    sys_hrc.wait_us(10000);
    uart1.baud_rate(9600);
}
/*
Freq (GHz) = (Laser_Channel - 1) * Grid_Spacing_GHz + First_Channel_Frequency_GHz + Fine_Tune_GHz.
Where:
Laser_Channel = ChannelH(0x65) * 216 + Channel(0x30)
Grid_Spacing_GHz = GRID(0x34) * 10-1 + GRID2(0x66) * 10-3
First_Channel_Frequency_GHz = FCF1(0x35) * 103 + FCF2(0x36) * 10-1 + FCF3 (0x67) * 10-3
Fine_Tune_GHz = FTF (0x62) * 10-3

MSA:
Freq (GHz) == b.mdio_read(0xb450)*1e3 + b.mdio_read(0xb460)*0.05
First_Channel_Frequency_GHz == getNvrMinLaserFrequency()*1e-3
Fine_Tune_GHz == b.mdio_read(0xb430) * 1e-3
MSA_Channel = b.mdio_read(0xb400) & 0x3ff
MSA_grid_ghz = get_itla_grid()

MSA_grid_ghz=6.25:    Grid_Spacing_GHz = 0.1,           Laser_Channel = 1 + 62*(MSA_Channel - 1)
MSA_grid_ghz=other:   Grid_Spacing_GHz == MSA_grid_ghz, Laser_Channel = MSA_Channel
*/

//channel: channel num in msa_grid, grid: msa_grid(unit:MHz)
void ITLA::change_channel(int channel, int grid) {
    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC);
    rx_voa.aval(0); // turn off RXVOA
    sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

    int local_channel = 1;
    if (6250 == grid) {
        /*
            (Laser_Channel - 1 ) * Grid_Spacing_GHz = (MSA_Channel -1) * Grid_MSA_GHz
            Grid_Spacing_GHz = 0.1GHz
            Grid_MSA = 6.25GHz
            Laser_Channel = 1 + 62.5*(MSA_Channel -1)
            int: Laser_Channel = 1 + 62*(MSA_Channel - 1), so gird 6.25GHz is grid 6.2GHz in reality
        */
        local_channel = grid * (channel - 1) / 100 + 1; //local_channel(grid:0.1GHz), channel(grid:6.25GHz)
    } else {
        local_channel = channel;
    }
    write(CMD_CHANNEL, local_channel);

    // while (wip()); // wait itla ready
    rx_voa.aval(sys_ddm.rx_voa_turnon_vol); // turn on RXVOA
}

void ITLA::deInitialize() {
    // initialized = false;
}

void ITLA::Initialize() {
#if ITLA_RST_LOWPWR
    power_on();
    utils::rtos::delay(1000);
#endif 
    app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
    itla_dis.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(100);
    task_fsm.point(151);
    auto minMHz = app::msa::MSA::getNvrMinLaserFrequency();
    uint16_t minTHz = (uint16_t)(minMHz / 1000000.0f);
    uint16_t min100MHz = (uint16_t)(minMHz / 100.0f - minTHz * 10000);
    uint16_t minMHz_67 = (uint16_t)(minMHz - minTHz * 1000000 - min100MHz * 100);

    write(oc::itla::ITLA::CMD_FCF1_R, minTHz);
    write(oc::itla::ITLA::CMD_FCF2_R, min100MHz);
    write(oc::itla::ITLA::CMD_FCF3_R, minMHz_67);
    write(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY, sys_msa.theB430ValOld);
    task_fsm.point(152);
    app::msa::cb_B400_sub(sys_msa.theB400ValOld, sys_msa.theB400ValOld); // refreshRegister()
    sys_ddm.itla_default_power =  read(oc::itla::ITLA::CMD_OPSH);
    write(oc::itla::ITLA::CMD_PWR, sys_ddm.itla_default_power);
    utils::rtos::delay(100);
    task_fsm.point(153);

    itla_dis.state(app::vio::DIO::State::HIGH);
    task_fsm.point(155);
    sys_ddm.itla_thz = getTHz();
    if (sys_ddm.itla_thz < 0.001) {
        sys_ddm.itla_thz = (float)(minMHz / 1000000.0f);
    }
    task_fsm.point(156);
    uint32_t uInt32Value = read(oc::itla::ITLA::CMD_AGE);
    if (uInt32Value != ITLA_RETURN_ERROR) {
        sys_msa.internal_write(0x9200, uInt32Value & 0xFFFF);
#if HAS_ODCC
        sys_msa.internal_write(0x951C, uInt32Value & 0xFFFF);
#endif    
    }
#if HAS_ODCC
    sys_msa.internal_write(0x9520, get_release() >> 16 & 0xFFFF);
#endif
    initialized = true;    
}

uint32_t ITLA::getMHz() {
    uint16_t freq_THz = (0xFFFF & read(oc::itla::ITLA::CMD_LF1_R));
    uint16_t freq_100MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF2_R));
    uint16_t freq_MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF3_R));
    return 1000000 * freq_THz + 100 * freq_100MHz + freq_MHz;
}

uint32_t ITLA::getGHz() {
    return getMHz() / 1000;
}

float ITLA::getTHz() {
    return getMHz() / 1000000.0f;
}

void ITLA::refreshRegister() {

    uint16_t freq_THz = (0xFFFF & read(oc::itla::ITLA::CMD_LF1_R));     // Unit:THz
    uint16_t freq_100MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF2_R));   // Unit:100MHz(not 10GHz)
    uint16_t freq_MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF3_R));     // Unit:MHz
    uint16_t freq_fine_tune_MHz = read(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY) & 0xffff; // Unit:MHz

    sys_msa.internal_write(0xB430, freq_fine_tune_MHz); //tx
    sys_msa.internal_write(0xB440, freq_fine_tune_MHz); //rx
    sys_msa.theB430ValOld = freq_fine_tune_MHz;

    sys_msa.internal_write(0xB450, freq_THz);
    sys_msa.internal_write(0xB460, (uint16_t)(freq_100MHz * 2 + freq_MHz / 50)); // (freq_100MHz/10 + freq_MHz/1000) * 20, Unit: 0.05GHz

    sys_msa.internal_write(0xB470, freq_THz);
    sys_msa.internal_write(0xB480, (uint16_t)(freq_100MHz * 2 + freq_MHz / 50)); // (freq_100MHz/10 + freq_MHz/1000) * 20, Unit: 0.05GHz
}

#if 0
void PrintFloat(float value)
{
    int tmp,tmp1,tmp2,tmp3,tmp4,tmp5,tmp6;
    tmp = (int)value;
    tmp1=abs((int)((value-tmp)*10)%10);
    tmp2=abs((int)((value-tmp)*100)%10);
    tmp3=abs((int)((value-tmp)*1000)%10);
    tmp4=abs((int)((value-tmp)*10000)%10);
    tmp5=abs((int)((value-tmp)*100000)%10);
    tmp6=abs((int)((value-tmp)*1000000)%10);
    printf("f-value=%d.%d%d%d%d%d%d\r\n",tmp,tmp1,tmp2,tmp3,tmp4,tmp5,tmp6);
}
#endif
void ITLA::getCaseTemperatures() {
    if (read_is_untrusted()) {
        return;
    }

    uint8_t data_len = read(oc::itla::ITLA::CMD_Module_Temperatures_R);
    uint16_t temp_diode = read(0xB) & 0xffff; // read one data, unit: 100c
    uint32_t uInt32Value = read(0xB);
//     if (uInt32Value == ITLA_RETURN_ERROR) {
// #ifdef DEBUG
//         utils::debug::printf("CMD_Module_Temperatures_R error \n");
// #endif
//         return;
//     }
    if(!check_resp_valid(uInt32Value)) {
        return;
    }
    int16_t temp_case = (int16_t)(uInt32Value & 0xffff); // read another data, signed value
    sys_msa.internal_write(0x904A, (int16_t)(temp_case * 256.0f / 100.0f)); //ctypes.c_int8((int)(b.mdio_read(0x904a)/256)), ctypes.c_int16(b.mdio_read(0x904a)).value/256
    sys_ddm.checkLaserTemperature(temp_case / 100.0f); //signed value
    // int16_t test_val = 0xfb10;
    // uint16_t test_val2 = 0xfb10;
    // PrintFloat((float)test_val / 100.0f);
    // PrintFloat((float)test_val2 / 100.0f);
    // printf("%d %d, %d, \n", (int16_t)(test_val * 256.0f / 100.0f), (int16_t)((int16_t)(0xfb10) / 100.0f), (int16_t)((uint16_t)(0xfb10) / 100.0f));
}

#if HAS_ITLA_DOWNLOAD 

bool ITLA::download_start() {
#if ITLA_RST_LOWPWR
    fw_dld_turn_on_flag = false;
    if(!is_power_on()){
        power_on();
        fw_dld_turn_on_flag =true;
    }
#endif    
    sys_msa.DISABLE_POLLING(true); // stop poll to avoid reading itla
    sys_hrc.delay(200);

    write(CMD_DLConfig, 2); // abort current operation
    sys_hrc.delay(5);
    write(CMD_DLConfig, 0x3001); // Indicate the type of transfer coming and assert INIT_WRITE=1 and TYPE=3 (FW Version A2)
    sys_hrc.delay(1000);         // Sleep for 1 second to enable the resident MONITOR to boot
    uint8_t times = 0;
    while (is_pending()) {
        sys_hrc.delay(200);
        if (++times > 10) {
            sys_msa.DISABLE_POLLING(false);
            #if ITLA_RST_LOWPWR
            if(fw_dld_turn_on_flag){
                power_down();
                fw_dld_turn_on_flag = false;
            }
            #endif
            return false;
        }
    }
    baud_rate(115200);  //high baud-rate
    _ITLA_FW_START = true;
    return true;
}

// *str: data in little-endian , byte_len: sizeof byte
bool ITLA::download_block(uint8_t *str, int16_t byte_len) {
    if (!_ITLA_FW_START) {
        return false;
    }
    if(!is_power_on()){
        return false;
    }
    uint16_t i = 0;
    while (byte_len > 0) {
        while (is_pending()) {
            sys_hrc.delay(20);
        }
        uint16_t val = (str[i] << 8) | str[i + 1]; // val MUST be bigendian order
        write(CMD_EAR, val);
        i += 2;
        byte_len -= 2;
    }
    return true;
}

bool ITLA::download_complete() {
    uint32_t res;
    uint8_t times = 0;
    if (!_ITLA_FW_START) {
        goto err;
    }
    _ITLA_FW_START = false;
    write(CMD_DLConfig, 0x04); // Indicate to the module that the transfer is done by asserting DONE=1
    sys_hrc.delay(10);
    write(CMD_DLConfig, 0x10); // Indicate to the module to perform consistency check by asserting INIT_CHECK=1
    while (is_pending()) {
        sys_hrc.delay(200);
        if (++times > 10) {
            goto err;
        }
    }
    res = read(CMD_DLStatus);
    if (res == ITLA_RETURN_ERROR || (res & 0x01) == 0) { // check valid bit 
#ifdef DEBUG
        utils::debug::printf("download_complete,ret=%x \n", res);
#endif    
        goto err;
    }
    baud_rate(9600);

    write(CMD_DLConfig, 0x0320); // Set INIT_RUN=1 and RUNV=3 (same as TYPE in step#2), reset to 9600 

    sys_hrc.delay(500);
    // baud_rate(9600);

    write(oc::itla::ITLA::CMD_RESET_ENABLE, 8); // reset to 9600 
#if HAS_ODCC
    sys_msa.internal_write(0x9520, get_release() >> 16 & 0xFFFF);
#endif 
    sys_msa.DISABLE_POLLING(false);
#if ITLA_RST_LOWPWR
    if(fw_dld_turn_on_flag){
        power_down();
        fw_dld_turn_on_flag = false;
    }
#endif
    return true;
err:
    baud_rate(9600);
    sys_msa.DISABLE_POLLING(false);
#if ITLA_RST_LOWPWR
    if(fw_dld_turn_on_flag){
        power_down();
        fw_dld_turn_on_flag = false;
    }
#endif
    return false;    
}
#endif

uint8_t AsciiToHex(uint8_t cNum)
{
    if(cNum>='0'&&cNum<='9')
    {
         cNum -= '0';
    }
    else if(cNum>='A'&&cNum<='F')
    {
         cNum -= 'A';
         cNum += 10;
    }
    else if(cNum>='a'&&cNum<='f')
    {
         cNum -= 'a';
         cNum += 10;
    } 
    return cNum;
}

uint32_t ITLA::get_release() {
    // power_up();
    bool dis_polling_flag = false;
    if(!app::msa::MSA::DISABLE_POLLING()) {  //make sure polling is dis, but if already dis, don't turn-on/off(in upgrade.start())
        sys_msa.DISABLE_POLLING(true);
        sys_hrc.delay(100);
        dis_polling_flag = true;
    }
#if ITLA_RST_LOWPWR
    bool turn_on_flag = false;
    if(!is_power_on()){
        power_on();
        turn_on_flag =true;
    }
#endif 
    sys_hrc.delay(100);
    uint16_t byteslen = read(0x6) & 0xFFFF;
    uint8_t recv[50];
    if(byteslen > 50) {
    #if ITLA_RST_LOWPWR
        if(turn_on_flag){
            power_down();
            turn_on_flag = false;
        }
    #endif
        if(dis_polling_flag) {
            sys_msa.DISABLE_POLLING(false);
        }
        return -1;
    } 
    for(uint16_t i =0; i< byteslen;) {
        uint16_t regval = read(0xB) & 0xFFFF;
        recv[i] = (uint8_t)(regval >> 8);
        if (i+1 < byteslen) {
            recv[i + 1] = (uint8_t)(regval & 0xFF);
        }  
        i += 2;
    }
    char *p1 = strstr((const char*)recv,"FW");  //PV 2.0.0:HW 3.0.2:FW 10.03.14:AS C1:OT 1.0.0
    uint8_t fw_hex[10];
    // printf("%s\n", recv);
    // *(p1+11) = '\0';
    // printf("%s\n", p1+3);
    for(uint8_t j=0;j<10;j++){
        fw_hex[j]=AsciiToHex(*(p1+3+j)); //"FW "=3
        // printf("%x ",fw_hex[j]);
    }
    // printf("\n");
    uint32_t bcd_ret = (fw_hex[0]<<28)|(fw_hex[1]<<24)|(fw_hex[3]<<20) | (fw_hex[4] << 16)|(fw_hex[6]<<12) | (fw_hex[7] << 8);
    uint32_t hex_ret = (fw_hex[0] *10 + fw_hex[1])<<24 |(fw_hex[3] * 10 + fw_hex[4]) << 16|(fw_hex[6] *10 + fw_hex[7])<<8;

#if ITLA_RST_LOWPWR
    if(turn_on_flag){
        power_down();
        turn_on_flag = false;
    }
#endif
    if(dis_polling_flag) {
        sys_msa.DISABLE_POLLING(false);
    }
    // return bcd_ret;/*version format: 0x10031400, 10.3.14.00, Format:BCD*/
    return hex_ret;/*version format: 0x0A030E00, 10.3.14.00, Format:HEX*/
}

bool ITLA::baud_rate(uint32_t baud) {
    //check baud valid
    if(_baud_rate == baud) return true;
    uint8_t index;
    for (index =0; index<5; index ++) {
        if (BAUD_RATE_LIST[index] == baud) {
            break;
        }
    }
    if (index >= 5) return false; // 0x05 Undefined

    bool dis_polling_flag = false;
    if(!app::msa::MSA::DISABLE_POLLING()) {  //make sure polling is dis, but if already dis, don't turn-on/off(in upgrade.start())
        sys_msa.DISABLE_POLLING(true);
        sys_hrc.delay(100);
        dis_polling_flag = true;
    } 
#if ITLA_RST_LOWPWR
    bool turn_on_flag = false;
    if(!is_power_on()){
        power_on();
        turn_on_flag =true;
    }
#endif        
    uint16_t iocap_set = read(IOCap) & 0xffff;
    if((ITLA_RETURN_ERROR & 0xffff) == iocap_set) {
        goto err;
    }
    
    if((iocap_set & 0xf) < index) goto err; //max-available baud
    if (((iocap_set >>4) & 0xf) == index) goto success;  //same

    //set baud
    iocap_set &= 0xff0f; //clear current setting
    iocap_set |= (index << 4);
    write(IOCap, iocap_set);
    sys_hrc.delay(100);
    uart1.baud_rate(baud);
    sys_hrc.delay(100);
    //check
    if((read(IOCap) & 0xffff) == iocap_set){
        _baud_rate = baud;
        goto success;
    } else {
        goto err;
    }

err:
#if ITLA_RST_LOWPWR
    if(turn_on_flag){
        power_down();
        turn_on_flag = false;
    }
#endif
    if(dis_polling_flag) {
        sys_msa.DISABLE_POLLING(false);
    }
    return false;

success:
#if ITLA_RST_LOWPWR
    if(turn_on_flag){
        power_down();
        turn_on_flag = false;
    }
#endif
    if(dis_polling_flag) {
        sys_msa.DISABLE_POLLING(false);
    }
    return true;
}

uint32_t ITLA::baud_rate() {
#if ITLA_RST_LOWPWR
    bool turn_on_flag = false;
    if(!is_power_on()){
        power_on();
        turn_on_flag =true;
    }
#endif
    uint32_t iocap_set = read(IOCap);
    uint8_t idx = (iocap_set >> 4) & 0xf;
    if(idx < 5) {
        _baud_rate = BAUD_RATE_LIST[idx];
    }
#if ITLA_RST_LOWPWR
    if(turn_on_flag){
        power_down();
        turn_on_flag = false;
    }
#endif
    return _baud_rate;
}

void ITLA::power_on() {
    #if ITLA_RST_LOWPWR
    if (1 <= mcu_flash.hardware_version_id()) {
        rst_n.state(app::vio::DIO::State::HIGH);// turn-on itla
    }
    #endif
}

bool ITLA::is_power_on() {
    return app::vio::DIO::State::HIGH == rst_n.state();
}

void ITLA::power_down() {
    #if ITLA_RST_LOWPWR
    if (1 <= mcu_flash.hardware_version_id()) {
        rst_n.state(app::vio::DIO::State::LOW);// turn-off itla
        _baud_rate = 9600;
        uart1.baud_rate(9600);
    }
    #endif
}

} // namespace itla
} // namespace oc
