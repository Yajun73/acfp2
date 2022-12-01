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
#include <cmath>
#include "prj_common.h"
#include "app_ddm.h"
#include "app_msa.h"
#include "app_pm.h"
#include "app_dip.h"
#include "app_polling.h"
#include "app_vio.h"

#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"

#include "mcu_gpio.h"

#include "util_clock.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#include "util_abc.h"
#include "util_log.h"

#include "FreeRTOS.h"
#include "stdlib.h"
#include "task.h"

namespace utils {
namespace cfpmsa {
namespace fsm {

void State_Fault::enter(void) {
    sys_msa.DISABLE_POLLING(true);
    sys_msa.DISABLE_PM(true);
    utils::rtos::delay(1000);

    sys_msa.msm_cur_state = ms_Fault;
    sys_msa.internal_write(0xB016, 1 << 6); // b016, set fault state
    sys_msa.internal_write_bit(0xb022, 6, 1);
    sys_msa.internal_write_bit(0xb01d, 1, 0); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 0;
    app::msa::glb_alrm_summary();
    sys_msa.prgAlrm_process();

#if !DEBUG_FAULT_HOLDON_POWER
    // app::vio::DIO itla_dis_n(app::vio::DIO::ID::ITLA_DIS);
    // itla_dis_n.state(app::vio::DIO::State::LOW);// shutdown itla


    app::vio::DIO psen(app::vio::DIO::ID::EN_PS);
    psen.state(app::vio::DIO::State::LOW); // shutdown EN_PS

    app::vio::DIO en_icr_n(app::vio::DIO::ID::EN_3V3_ICR);
    en_icr_n.state(app::vio::DIO::State::LOW);// Poweroff ICR

    app::vio::DIO en_drv_n(app::vio::DIO::ID::EN_3V3_DRV);
    en_drv_n.state(app::vio::DIO::State::LOW);// Poweroff CDM_DRV

    app::vio::DIO en_tec_n(app::vio::DIO::ID::EN_3V3_TEC);
    en_tec_n.state(app::vio::DIO::State::LOW);// Poweroff CDM_TEC

    app::vio::AOUT soa_dac(app::vio::AOUT::ID::SOA_DAC);
    soa_dac.aval(0);
    #if ITLA_RST_LOWPWR
    itla.power_down();
    #endif
    imc_abc_mcu.ABC_Process_Lowpwr();   //shutdown 2nd switch in slave-mcu
    // #if HAS_LOGGER
    // logger.log_FSM(utils::log::FSM_ID::state_Fault, utils::log::FSM_INFO::ENTER);
    // logger.enable(false);
    // sys_msa.internal_write(0xd816,((!logger.enable()) << 8) | logger.level());
    // #endif  
    imc_abc.service(0);
    apc.active(false);
    soa_dac.aval(0);
    dsp_canopus.reset_state();
    dsp_canopus.dsp_power_down();
    oc_cdm.power(false);
    oc_cdm.tec.active(false);
#endif
    sys_msa.DISABLE_POLLING(false);
    sys_msa.DISABLE_PM(false);
    // while(1) { 
    //     utils::rtos::delay(10);        
    // }
}

void State_Fault::exit(void) {
}

void State_Fault::process_events(uint32_t events) {
}

void State_Reset::enter(void) {
    _enter_time = sys_hrc.current();
#if MSM_VALID
    sys_msa.msm_cur_state = ms_Reset;
#endif
    sys_msa.INIT_DONE = false;
    
    task_fsm.post_event(utils::cfpmsa::fsm::FSM::MOD_RSTs_Deasserted);
}

void State_Reset::exit(void) {
}

void State_Reset::process_events(uint32_t events) {
    if (FSM::MOD_RSTs_Deasserted & events) {
        fsmp_->to_state(&state_Initialize);
    }
}

void State_Initialize::enter(void) {
    _enter_time = sys_hrc.current();
    sys_msa.msm_cur_state = ms_Initialize;
    sys_msa.INIT_DONE = false;
    //sys_hrc.wait_us(50 * 1000); // wait ABC i2c ready
    sys_hrc.wait_us(50*1000); // wait ABC i2c ready
#if 0 //0:remove imc in lowpwr
    app::vio::DIO dsp_rst_n(app::vio::DIO::ID::DSP_RST_N);  //IMC
    dsp_rst_n.state(app::vio::DIO::State::LOW);
#endif
    
    app::vio::AOUT tx_voa(app::vio::AOUT::ID::TX_VOA_DAC);
    // tx_voa.aval(app::ddm::DDM::TX_VOA_SHUTDOWN);
    tx_voa.aval(sys_ddm.tx_voa_shutdown);

    sys_ddm.init_hardware_version_id();
    // sys_msa.internal_write(0xb4a0, -4000);
    for (int i = 0; i < 8; i++) {
        sys_msa.internal_write(0xb4a0 + i * 0x10, -4000);
    }
    sys_msa.internal_write(0xb330, -4000);

    sys_msa.internal_write(0xb016, 1 << 0); // B016, Initialize state
    sys_msa.internal_write(0xb022, 1 << 0); // B016, Initialize state LATCH
    app::msa::glb_alrm_summary();

    // scan HW_IL_MSB(PRG_CNTL3) and HW_IL_LSB(PRG_CNTL2), Host cooling capability compose of these pins value,
    // goto hipwron state only if Host cooling capability > module power
    app::vio::DIO prg_cntl2(app::vio::DIO::ID::PRG_CNTL2);
    app::vio::DIO prg_cntl3(app::vio::DIO::ID::PRG_CNTL3);
    uint8_t hostCoolingCapability = (prg_cntl3.state() << 1) | prg_cntl2.state();
    uint8_t powerClass = (sys_msa.internal_read(0x8001) >> 6) & 0x3;
    sys_msa.HW_interlock = hostCoolingCapability < powerClass;
    // sys_msa.HW_interlock = hostCoolingCapability < ((sys_msa.internal_read(0x8001) >> 6) & 0x3) ? 1 : 0;
    // sys_msa.HW_interlock = false;//  for debug
    // utils::debug::printf("hostCoolingCapability=%d, powerClass=%d\n", hostCoolingCapability, r807e.bit.extendedPowerClass);
    app::msa::MSA::set_status_latch_bit(0xB01D, 13, 0xB023, 13, sys_msa.HW_interlock ? 1 : 0, false);
    if(sys_msa.val_b01d.bit.hwInterlock_RO ==0 && sys_msa.HW_interlock) { // 0 -> 1
        sys_msa.val_b023.bit.hwInterlockLatch_RO = 1;
    }
    sys_msa.val_b01d.bit.hwInterlock_RO = sys_msa.HW_interlock ? 1 : 0;

    sys_msa.internal_write_bit(0xb01d, 1, 0); // not HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 0;
    fsmp_->to_state(&state_LowPower);
}

void State_Initialize::exit(void) {
    sys_msa.INIT_DONE = true;
#ifdef DEBUG
    utils::debug::printf("Initialize timing, %10.5f s \n", (sys_hrc.current() - _enter_time) / (float)(utils::clock::hrc::TICKS_PER_S));
#endif
}

void State_Initialize::process_events(uint32_t events) {
}

void State_LowPower::enter(void) {
    _enter_time = sys_hrc.current();
#ifdef DEBUG
    utils::debug::printf("State_LowPower Enter\n");
#endif

    sys_msa.msm_cur_state = ms_LowPower;
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_LowPower, utils::log::FSM_INFO::ENTER);
    #endif
    utils::rtos::delay(10);    
    task_fsm.fast_lowpwr_flag = false;
    sys_msa.internal_write(0xb016, 1 << 1);
    sys_msa.internal_write_bit(0xb022, 1, 1);
    sys_msa.internal_write_bit(0xb01d, 1, 0); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 0;
    sys_msa.internal_write(app::msa::COM_FLAG_ADDR, 0);        //clear COM_FLAG_ADDR flag
    task_fsm.point(90);
    sys_ddm.clear_all_pm_regs();
    app::msa::reinit_all_dspAPI_regs();
    app::msa::glb_alrm_summary();  
    task_fsm.point(91);  
    sys_msa.prgAlrm_process();
    task_fsm.point(92);
    // keep MCU1_SPI1_CS, CLK_SEC low state to satisfy DSP needs (input pin must be unchangeable)
    app::vio::DIO dsp_cs(app::vio::DIO::ID::DSP_CS);
    dsp_cs.state(app::vio::DIO::State::LOW);
    app::vio::DIO clk_sec(app::vio::DIO::ID::CLK_SEC);
    clk_sec.state(app::vio::DIO::State::LOW);

    // set safe dac
    app::vio::AOUT drb(app::vio::AOUT::DRV_4V_DAC);
    drb.aval(4.2f);
    task_fsm.point(95);

    // clear bit1-5, the success flag of DSP_FW, DSP_BringUP, ITLA, ABC, APC
    #if REDEFINE_9008
    sys_msa.flag_DspBringUp = false;
    sys_msa.flag_DspFwLoad = false;
    sys_msa.flag_ItlaRdy = false;
    sys_msa.flag_AbcLock = false;
    sys_msa.flag_ApcLock = false;
    #else  
    sys_msa.internal_bits_write(0x9008, 0b11111 << 1, 0);
    #endif 
    app::msa::MSA::internal_write_bit(0x9009, 1, 0);
    task_fsm.point(97);

#if 0
    if (!sys_msa.check_nvrs_checksum()) {
        sys_msa.internal_bits_write(0xB01E, 1 << 1, 1 << 1); // CFP checksum fault
        sys_msa.internal_bits_write(0xB024, 1 << 1, 1 << 1); // latch
        utils::debug::write_log("nvr cksum");
        task_fsm.goto_fault();    
    }
#endif
    // sys_ddm.DDMCaseTemperatureIsAdjusted = false;

    if (sys_msa.is_MOD_LOPWRs()) {
        // utils::debug::printf("do not move, for lowpr pin = 1 or HW_interlock = 1 or softLpwr = 1 \n");
        return;
    }

    task_fsm.post_event(utils::cfpmsa::fsm::FSM::MOD_LOPWRs_Deasserted);
}

void State_LowPower::exit(void) {
}

void State_LowPower::process_events(uint32_t events) {
    if (FSM::MOD_RSTs_Asserted & events) {
        fsmp_->to_state(&state_Reset);
        return;
    }

    if ((FSM::MOD_LOPWRs_Deasserted | FSM::Soft_MOD_LOPWRs_Deasserted) & events) {
        if (sys_msa.is_MOD_LOPWRs()) {
            // utils::debug::printf("do not move, for lowpr pin = 1 or HW_interlock = 1 or softLpwr = 1 \n");
            return;
        }
        fsmp_->to_state(&state_HighPowerUp);
    }
}

void State_HighPowerUp::enter(void) {

   _enter_time = sys_hrc.current();
    sys_msa.msm_cur_state = ms_HighPowerUp;

    sys_msa.internal_write(0xb016, 1 << 2); // B016, module state, high power up state
    sys_msa.internal_write_bit(0xb022, 2, 1);
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_HighPowerUp, utils::log::FSM_INFO::ENTER);
    #endif
    task_fsm.point(100);
#if 0 // 1:move imc-version from State_LowPower to State_HighPowerUp, 0:disable now
    auto ver = imc_upgrade.version();   
    // app::msa::MSA::internal_write_uint64(0x9001, ver, pdLITTLE_ENDIAN); // 0x9001, 0x9002, 0x9003, 0x9004
    // app::msa::MSA::internal_write_uint64(0x9001, ~ver, pdLITTLE_ENDIAN); // refresh abc main mcu image AB version, 0x9001/0x9002(A), 0x9003/0x9004(B)
    // app::msa::MSA::internal_write_uint64(0x90FC, ~ver, pdBIG_ENDIAN); // slave mcu FW version 0x90FC/0x90FD(A), 0x90FE/0x90FF(B), since V020d35  
#endif
    // imc_abc.ServoMethod(sys_msa.DISABLE_ABC_DMA_MODE()? 1: 0); // False(0): Method_DMA  True(1): Method_GPT
    sys_msa.dis_abc_polling = true;
    imc_abc_mcu.dis_polling(sys_msa.dis_abc_polling);
    imc_abc_mcu.ENABLE_ABC_POLLING(false);
    imc_abc_mcu.ENABLE_CDM_GAIN_ADJ(false);
    // task_fsm.point(101);
    // sys_ddm.itla_thz = itla.getTHz();
    utils::rtos::delay(10);
    task_fsm.point(105);
    app::msa::glb_alrm_summary();
#if 0
    if (!sys_ddm.nvrDownloaded || !s25fl064.check_nvr_crc()) {
        app::msa::MSA::set_status_latch_bit(0xB01E, 1, 0xB024, 1, 1, false); // CFP Checksum Fault
        utils::debug::write_log("nvr crc err or absent");
        // logStop = true;
        // fsmp_->to_state(&state_Fault);
        task_fsm.goto_fault();
        return;
    }
#endif
    app::vio::DIO en_dsp_vdda12(app::vio::DIO::ID::EN_DSP_VDDA12); // add, EN_DSP_VDDA12 init high to avoid main-mcu self-reset while wrong download, so set low here
    en_dsp_vdda12.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(10);

    app::vio::DIO en_ps(app::vio::DIO::ID::EN_PS);
    app::vio::DIO en_5v_tx(app::vio::DIO::ID::EN_5V_TX);
    app::vio::DIO en_soa_pw(app::vio::DIO::ID::EN_SOA_PW);
    sys_msa.dis_vcc_detect = true;
    utils::rtos::delay(100);
    if(1 <= mcu_flash.hardware_version_id()) {  //beta 001 + beta 002
        if(1 < mcu_flash.hardware_version_id()) { //beta 002
            en_ps.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100); 
            en_soa_pw.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100);  
            en_5v_tx.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100);         
        } else {                                //beta 001
            en_5v_tx.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100);
            en_soa_pw.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100);
            en_ps.state(app::vio::DIO::State::HIGH);
            utils::rtos::delay(100);
        }

    } else { //alpha
        en_ps.state(app::vio::DIO::State::HIGH);
        utils::rtos::delay(100);        
        // en_soa_pw.state(app::vio::DIO::State::HIGH);
        // utils::rtos::delay(100);
        en_5v_tx.state(app::vio::DIO::State::HIGH);
        utils::rtos::delay(100);
    }
    task_fsm.point(110);
    sys_msa.dis_vcc_detect = false;

    app::vio::DIO n5v2_en(app::vio::DIO::ID::EN_N4V);
    n5v2_en.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(2);
    task_fsm.point(115);

    // enable cdm tec
    oc_cdm.tec.target(sys_ddm.ddm_other_inram.tecTargetTemp);
    // oc_cdm.tec.gain(0.11, 0.01, 0.0);//use default value
    oc_cdm.tec.active(true);
    task_fsm.point(120);

    // uint16_t vga_dset = (uint16_t)((sys_ddm.ddm_other_inram.vga / 100000.0f) * (float)0xff);
    // imc_abc.vga_base(vga_dset);   
    uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
    uint16_t vga_gain_base = (uint16_t)(vga_debug_gain * sys_ddm.ddm_other_inram.vga * 0xff / 100000.0f); //notice precision loss compensation of float
    if(0xff <= vga_gain_base) {
        vga_gain_base = 0xff;
    }
    imc_abc.vga_gain_base(vga_gain_base);   
    
    uint16_t vga_gain_base_parent;
    if(0xffff == sys_ddm.ddm_other_inram.vga_parent) {
        vga_gain_base_parent = vga_gain_base * VGA_RATIO;

    } else {
        vga_gain_base_parent = (uint16_t)(vga_debug_gain * VGA_RATIO * sys_ddm.ddm_other_inram.vga_parent * 0xff / 100000.0f); //notice precision loss compensation of float
    }
    if(0xff <= vga_gain_base_parent) {
        vga_gain_base_parent = 0xff;
    }
    imc_abc.vga_gain_base_parent(vga_gain_base_parent); 
    // utils::rtos::delay(50);
    // itla.write(oc::itla::ITLA::CMD_RESET_ENABLE, 0x00);

    app::vio::DIO en_5v_rx(app::vio::DIO::ID::EN_5V_RX);
    en_5v_rx.state(app::vio::DIO::State::HIGH); // must enable en_5v_tx first
    utils::rtos::delay(2);

    app::vio::DIO en_3v3_icr(app::vio::DIO::ID::EN_3V3_ICR);
    en_3v3_icr.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(5);

    app::vio::DIO icr_sd_n(app::vio::DIO::ID::ICR_SD_N);
    icr_sd_n.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(2);

    app::vio::DIO mgc_agc_sel(app::vio::DIO::ID::MC_AGC_SEL);
    mgc_agc_sel.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(20);
    task_fsm.point(130);
    
    app::vio::AOUT oa_xi(app::vio::AOUT::ID::OA_XI);
    app::vio::AOUT oa_xq(app::vio::AOUT::ID::OA_XQ);
    app::vio::AOUT oa_yi(app::vio::AOUT::ID::OA_YI);
    app::vio::AOUT oa_yq(app::vio::AOUT::ID::OA_YQ);
    oa_xi.aval(sys_ddm.ddm_other_inram.tia_oa_xi);
    utils::rtos::delay(10);
    oa_xq.aval(sys_ddm.ddm_other_inram.tia_oa_xq);
    utils::rtos::delay(10);
    oa_yi.aval(sys_ddm.ddm_other_inram.tia_oa_yi);
    utils::rtos::delay(10);
    oa_yq.aval(sys_ddm.ddm_other_inram.tia_oa_yq);
    utils::rtos::delay(10);
    sys_msa.internal_write(0x92BA, (uint16_t)(oa_xi.aval() * 1000));
    sys_msa.internal_write(0x92BB, (uint16_t)(oa_xq.aval() * 1000));
    sys_msa.internal_write(0x92BC, (uint16_t)(oa_yi.aval() * 1000));
    sys_msa.internal_write(0x92BD, (uint16_t)(oa_yq.aval() * 1000));
    task_fsm.point(140);

    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC);
    rx_voa.aval(sys_ddm.rx_voa_turnon_vol); // 0xccc to 4v
    task_fsm.point(141);
    oc_cdm.tec.wait_tec_reach_target(10000, false); // check cdm tec first time and does not enter fault this time
    task_fsm.point(142);
    oc_cdm.power(true);
    task_fsm.point(150);

    itla.Initialize();
    task_fsm.point(160);

    utils::rtos::delay(1000); 
    itla.write(oc::itla::ITLA::CMD_RESET_ENABLE, 0x08); // set itla en register after dis pin pull high several seconds, then itla output open
    task_fsm.point(161);
    #if REDEFINE_9008
    sys_msa.wait_itla_is_ready(30);
    #else
    itla.wait_wip(30);   
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ItlaRdy, 1);
    #endif
    task_fsm.point(170);
    app::msa::MSA::internal_write_bit(0x9009, 1, 1);

    utils::imc::IMC_CDM_DRV imc_cdm_drv;
    imc_cdm_drv.initialize_cfg();
    imc_cdm_drv.drv_type(); //recognize driver type
    sys_msa.internal_write(0x927E, oc_cdm.drvType);
    task_fsm.point(175);
    int idx;
    for (idx = 0; idx < 4; idx++) {
        imc_cdm_drv.gain(idx, sys_ddm.ddm_other_inram.Gain[idx]);
        utils::rtos::delay(50);
    }
    task_fsm.point(176);
    for (idx = 0; idx < 4; idx++) {
        imc_cdm_drv.peakctl(idx, sys_ddm.ddm_other_inram.PeakControl);
        utils::rtos::delay(50);
    }
    task_fsm.point(177);
    // imc_cdm_drv.squelch_all(true);
    app::vio::AOUT soa_dac(app::vio::AOUT::ID::SOA_DAC);
    // soa_dac.aval((float)sys_ddm.ddm_other_inram.soa_default_current/1000.0f);
    soa_dac.aval(sys_ddm.get_soa_by_frequency(sys_ddm.itla_thz));

    // imc_abc.pid_initialize();
    utils::rtos::delay(1);
    imc_abc.service(0x3f);
    task_fsm.point(180);
    //tia shutdown
    icr_sd_n.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(2);
    dsp_canopus.dsp_bring_up();
    task_fsm.point(200);
    //tia 
    icr_sd_n.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(2);
    oc_cdm.tec.wait_tec_reach_target(30000, true); 
    task_fsm.point(210);

    
    task_fsm.point(220);    
    // imc_cdm_drv.squelch_all(true);

    if (sys_msa.is_MOD_LOPWRs()) {
        fsmp_->to_state(&state_HighPowerDown);
        return;
    }

    uint64_t lastTime = sys_hrc.current();
    app::msa::MSA::wait_abc_is_ready(60);
    task_fsm.point(230);

    sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2
    task_fsm.point(250);

    fsmp_->to_state(&state_TxOff);

}

void State_HighPowerUp::exit(void) {
#ifdef DEBUG
    utils::debug::printf("HighPowerUp timing, %10.5f s \n", (sys_hrc.current() - _enter_time) / (float)(utils::clock::hrc::TICKS_PER_S));
#endif
    sys_msa.dis_abc_polling = false;
    imc_abc_mcu.dis_polling(sys_msa.dis_abc_polling);
    imc_abc_mcu.ENABLE_ABC_POLLING(true);
    imc_abc_mcu.ENABLE_CDM_GAIN_ADJ(true);
}

void State_HighPowerUp::process_events(uint32_t events) {
}

void State_TxOff::enter(void) {
    _enter_time = sys_hrc.current();
    sys_msa.msm_cur_state = ms_TxOff;
    utils::rtos::delay(5); //Fast Turn-off, prev is 10ms

    sys_msa.internal_write(0xb016, 1 << 3); // B016, module state, txoff state
    sys_msa.internal_write_bit(0xb022, 3, 1);
    sys_msa.internal_write_bit(0xb01d, 1, 1); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 1;
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_TxOff, utils::log::FSM_INFO::ENTER);
    #endif
    app::msa::glb_alrm_summary();
    sys_msa.prgAlrm_process();

    //sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

    if (sys_msa.is_MOD_LOPWRs()) {
        fsmp_->to_state(&state_HighPowerDown);
        return;
    }

    if (sys_msa.is_TX_DISs()) {
        return;
    }
    task_fsm.post_event(utils::cfpmsa::fsm::FSM::TX_DISs_Deasserted);
}

void State_TxOff::exit(void) { 
}

void State_TxOff::process_events(uint32_t events) {
    if ((FSM::MOD_RSTs_Asserted | FSM::MOD_LOPWRs_Asserted | FSM::Soft_MOD_LOPWRs_Asserted) & events) {
        fsmp_->to_state(&state_HighPowerDown);
        return;
    }

    if (FSM::TX_DISs_Deasserted & events || FSM::Soft_TX_DISs_Deasserted & events) {
        if (sys_msa.is_TX_DISs()) {
            return;
        }
        fsmp_->to_state(&state_TxTurnOn);
        return;
    }
}

void State_TxTurnOn::enter(void) {
    _enter_time = sys_hrc.current();
#ifdef DEBUG
    utils::debug::printf("State_TxTurnOn Enter\n");
#endif
    sys_msa.msm_cur_state = ms_TxTurnOn;
    utils::rtos::delay(10); 

    sys_msa.internal_write(0xb016, 1 << 4); // B016, module state, turn on
    sys_msa.internal_write_bit(0xb022, 4, 1);
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_TxTurnOn, utils::log::FSM_INFO::ENTER);
    #endif
    app::msa::glb_alrm_summary();

    apc.target(sys_ddm.txPowerTarget);
    // utils::rtos::delay(50);
    utils::rtos::delay(10); // leave txvoa some time to shutdown for avoid overshooting
    apc.active(true); // start apc
    
    sys_msa.internal_write_bit(0xb01d, 1, 1); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 1;

    if (sys_msa.is_TX_DISs()) {
        fsmp_->to_state(&state_TxTurnOff);
        return;
    }

    // if MOD_LOPWRs, goto state_TxTurnOff first, then state_HighPowerDown
    if (sys_msa.is_MOD_LOPWRs()) {
        fsmp_->to_state(&state_TxTurnOff);
        return;
    }

    uint64_t lastTime = sys_hrc.current();
    while (!apc.isSteady()) {
        utils::rtos::delay(10);
        if (sys_hrc.current() - lastTime > 2 * utils::clock::hrc::TICKS_PER_S) {
#ifdef DEBUG
            utils::debug::printf("wait apc timeout! \n");   
#endif
            break;
        }
    }

    fsmp_->to_state(&state_Ready);
}

void State_TxTurnOn::exit(void) {
    #ifdef DEBUG
    utils::debug::printf("TxTurnOn timing, %10.5f s \n", (sys_hrc.current() - _enter_time) / (float)(utils::clock::hrc::TICKS_PER_S));
    #endif
}

void State_TxTurnOn::process_events(uint32_t events) {
}

void State_Ready::enter(void) {
    _enter_time = sys_hrc.current();
    #ifdef DEBUG
    utils::debug::printf("State_Ready Enter\n");
    #endif

    sys_msa.msm_cur_state = ms_Ready;
    utils::rtos::delay(10); 

    sys_msa.internal_write_bit(0xb01d, 1, 1); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 1;
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_Ready, utils::log::FSM_INFO::ENTER);
    #endif
    sys_msa.prgAlrm_process();

    pm_timer.enable();

#if TRACE_TONE_EN
    uint16_t regv = sys_msa.internal_read(0x9072);    
    if (sys_ddm.ddm_other_inram.trace_tone_enable) {
        if (sys_ddm.ddm_other_inram.mi_mode_sel) {
            trace_tone.target(sys_ddm.ddm_other_inram.mi_target);
            trace_tone.active(true);
        }
        else {
            trace_tone.active(false);
            app::vio::AOUT trace_r(app::vio::AOUT::ID::TRACE_R);
            trace_r.dval(regv & 0x3ff);
        }
    } else {
        // Set trace_r = 0 to avoid getting big noise on CDM Pilot pin when trace_trone is disabled
        trace_tone.active(false);
        app::vio::AOUT trace_r(app::vio::AOUT::ID::TRACE_R);
        trace_r.aval(0);
    }
#else    
    // Set trace_r = 0 to avoid getting big noise on CDM Pilot pin when trace_trone is disabled
    app::vio::AOUT trace_r(app::vio::AOUT::ID::TRACE_R);
    trace_r.aval(0);
#endif
    #if REDEFINE_9008
    uint64_t lastTime = sys_hrc.current();
    while (!sys_msa.flag_ApcLock) {
        utils::rtos::delay(1);
        if (sys_hrc.current() - lastTime > 3 * utils::clock::hrc::TICKS_PER_S) {
            break;
        }
    }
    #else
    uint64_t lastTime = sys_hrc.current();
    while ((sys_msa.internal_read(0x9008) >> 5 & 1) == 0) {
        utils::rtos::delay(1);
        if (sys_hrc.current() - lastTime > 3 * utils::clock::hrc::TICKS_PER_S) {
            break;
        }
    }
    #endif
    sys_msa.internal_write(0xb016, 1 << 5); // B016, module state, ready state
    sys_msa.internal_write_bit(0xb022, 5, 1); // B016, module state, ready state
    itla.refreshRegister();  // refresh 0xB450~0xB480
    app::msa::glb_alrm_summary();    
}

void State_Ready::exit(void) {
    pm_timer.disable();
#if TRACE_TONE_EN    
    trace_tone.active(false); 
#endif    
}

void State_Ready::process_events(uint32_t events) {
    if ((FSM::MOD_RSTs_Asserted | FSM::MOD_LOPWRs_Asserted | FSM::TX_DISs_Asserted | FSM::Soft_MOD_LOPWRs_Asserted | FSM::Soft_TX_DISs_Asserted) & events) {
        fsmp_->to_state(&state_TxTurnOff);
        return;
    }
}

void State_TxTurnOff::enter(void) {
    _enter_time = sys_hrc.current();
    sys_msa.msm_cur_state = ms_TxTurnOff;
    utils::rtos::delay(1); //Fast Turn-off, prev is 3ms

    pm_timer.disable();                     //disable internal pm tick
    sys_msa.internal_write(0xb016, 1 << 7); // B016, module state, tx turn off state
    sys_msa.internal_write_bit(0xb022, 7, 1);
    sys_msa.internal_write_bit(0xb01d, 1, 1); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 1;
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_TxTurnOff, utils::log::FSM_INFO::ENTER);
    #endif
    app::msa::glb_alrm_summary();

      
    apc.active(false);  
    app::vio::AOUT tx_voa(app::vio::AOUT::ID::TX_VOA_DAC);
    // tx_voa.aval(app::ddm::DDM::TX_VOA_SHUTDOWN);
    tx_voa.aval(sys_ddm.tx_voa_shutdown);
    sys_msa.internal_write(0xb4a0, -4000);
    sys_msa.internal_write(0xb330, -4000);

    if (sys_msa.is_MOD_LOPWRs()||task_fsm.fast_lowpwr_flag) {
        fsmp_->to_state(&state_HighPowerDown);
        return;
    }
    fsmp_->to_state(&state_TxOff);
}

void State_TxTurnOff::exit(void) {
    #ifdef DEBUG
    utils::debug::printf("TxTurnOff timing, %10.5f s \n", (sys_hrc.current() - _enter_time) / (float)(utils::clock::hrc::TICKS_PER_S));
    #endif
}

void State_TxTurnOff::process_events(uint32_t events) {
}

void State_HighPowerDown::enter(void) {
    _enter_time = sys_hrc.current();
    sys_msa.msm_cur_state = ms_HighPowerDown;
    sys_msa.dis_abc_polling = true;
    imc_abc_mcu.dis_polling(sys_msa.dis_abc_polling);
    imc_abc_mcu.ENABLE_ABC_POLLING(false);
    imc_abc_mcu.ENABLE_CDM_GAIN_ADJ(false);
    utils::rtos::delay(12); // leave some time for polling and pm task
    // task_pm.suspend(); 
    // task_polling.suspend();   

    sys_msa.internal_write(0xb016, 1 << 8); // B016, module state, high power down state
    sys_msa.internal_write_bit(0xb022, 8, 1);
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_HighPowerDown, utils::log::FSM_INFO::ENTER);
    #endif
    app::msa::glb_alrm_summary();

    imc_abc_mcu.ABC_Process_Lowpwr();
    // Shutdown ITLA
    app::vio::DIO itla_dis_n(app::vio::DIO::ID::ITLA_DIS);
    itla_dis_n.state(app::vio::DIO::State::LOW);// shutdown itla
    sys_hrc.wait_us(50);
    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC);
    rx_voa.aval(0); // Shutdown RX-VOA
    app::vio::DIO DSP_RST_N(app::vio::DIO::ID::DSP_RST_N);
    DSP_RST_N.state(app::vio::DIO::State::LOW);
    ec::dsp::reset_state();
    // p_debug.end(1,0x9ce6,0x9ce7); //26793us from lowpwr int to state 0
    sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2
    oc_cdm.drb.dval(75);
    #if REDEFINE_9008
    sys_msa.flag_DspBringUp = false;
    sys_msa.flag_DspFwLoad = false;
    sys_msa.flag_ItlaRdy = false;
    sys_msa.flag_AbcLock = false;
    sys_msa.flag_ApcLock = false;
    #else  
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 0);
    #endif
    sys_msa.internal_write_bit(0xb01d, 1, 0); // HIPWR_ON
    sys_msa.val_b01d.bit.hiPwrOn_RO = 0;
    sys_msa.prgAlrm_process();

    oc_cdm.tec.active(false);
    itla.deInitialize();

    // app::msa::MSA::internal_write(0xb011, 0x0200); // on-demand
    // app::msa::MSA::internal_write(0xb012, 0x0200);
    // app::msa::MSA::internal_write(0xb014, 0x0);
    sys_msa.theB011ValOld = 0x0200;
    sys_msa.theB012ValOld = 0x0200;
    sys_msa.theB014ValOld = 0;

    fsmp_->to_state(&state_LowPower);
}

void State_HighPowerDown::exit(void) {
    #ifdef DEBUG
    utils::debug::printf("HiPwDown timing,%10.5f \n", (sys_hrc.current() - _enter_time) / (float)(utils::clock::hrc::TICKS_PER_S));
    #endif

}

void State_HighPowerDown::process_events(uint32_t events) {
}

void FSM::spin() {

    utils::rtos::thread::threadStartReleaseMutex();
    uint32_t flags;
    while (true) {
        if (osOK == _mq.get(&flags, nullptr, osWaitForever)) {
            if (flags == BREATH_TRIGGER) {
                _breath_ticks++;
                continue;
            }
            process_events(flags);
        }
    }
}

IState *FSM::current_state(void) { return state_; }
IState *FSM::last_state(void) { return last_state_; }

void FSM::to_state(IState *state, bool force, bool skip_enter) {
    if (force)
        state_ = nullptr;
    if (nullptr != state_)
        state_->exit();
    last_state_ = state_;
    state_ = state;
    if (!skip_enter)
        state_->enter();
}


void FSM::goto_fault(uint16_t err_code) {
    if (is_Fault()) {
        return;
    }
    if (err_code) {
        sys_msa.internal_write(app::msa::FAULT_OTHER_CODE_ADDR, err_code);
    }
    logStop = true;
    #if HAS_LOGGER
    logger.log_FSM(utils::log::FSM_ID::state_Fault, utils::log::FSM_INFO::ENTER);
    logger.enable(false);
    sys_msa.internal_write(0xd816,((!logger.enable()) << 8) | logger.level());
    #endif 
    if (is_Transient()) {
        // restart();
        // to_state(&utils::cfpmsa::fsm::state_Fault, true);
        // task_dip.fault_int();
        pin_dip.fault_int();
        return;
    } else {
        post_event(Fault_Conditions);
    }
}

void FSM::process_events(uint32_t events) {
    if (Fault_Conditions & events)
        to_state(&state_Fault);
    else if (nullptr != state_)
        state_->process_events(events);
}

FSM::FSM()
     : utils::ActiveObject{"FSM", osPriorityNormal, FSM_STACKSIZE},
      //_mq{1, 4, nullptr} {
      _mq{4, 4, nullptr} {

    fast_lowpwr_flag = false;
#if HAS_MODULE_HITLESS

    if (a_cfp2::hitless_flag) {
        // if (0x20 /* Ready */ == sys_msa.internal_read(0xb016)) {
        if(ms_Ready == sys_msa.msm_cur_state) {
            to_state(&utils::cfpmsa::fsm::state_Ready, true, true);
            dsp_canopus.state(9);      
            #if HAS_PLA0_INT
            NVIC_EnableIRQ(PLA0_IRQn);            
            #endif
            pm_timer.enable();
            sys_ddm.init_hardware_version_id();

        // } else if (0x2 /* Low-Power */ == sys_msa.internal_read(0xb016)) {
        } else if (ms_LowPower == sys_msa.msm_cur_state) {
            to_state(&utils::cfpmsa::fsm::state_LowPower, true, true);
            dsp_canopus.state(0);
            pm_timer.disable();
            sys_ddm.init_hardware_version_id();
        // } else if (0x8 /* TX-Off */ == sys_msa.internal_read(0xb016)) {
        } else if (ms_TxOff == sys_msa.msm_cur_state) {
            to_state(&utils::cfpmsa::fsm::state_TxOff, true, true);
            dsp_canopus.state(9);
            #if HAS_PLA0_INT
            NVIC_EnableIRQ(PLA0_IRQn);              
            #endif
            sys_ddm.init_hardware_version_id();
        } else {
            to_state(&utils::cfpmsa::fsm::state_Reset, true);
        }
    } else {
        to_state(&utils::cfpmsa::fsm::state_Reset, true);
    }
#else
	to_state(&utils::cfpmsa::fsm::state_Reset, false);
#endif

}

} // namespace fsm
} // namespace cfpmsa
} // namespace utils
