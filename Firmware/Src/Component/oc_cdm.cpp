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
#include "app_msa.h"
#include "app_ddm.h"
#include "app_vio.h"
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_log.h"
namespace oc {
namespace cdm {

void TEC::active(bool state) {
    if (state == false) {
        _tec_3v3_enable.state(app::vio::DIO::LOW);
        y(0.0f);
        _tec_enable.state(app::vio::DIO::LOW);
    } else {
        _tec_3v3_enable.state(app::vio::DIO::HIGH);
        sys_hrc.delay(1000);
        _tec_enable.state(app::vio::DIO::HIGH);
    }
    #if HAS_LOGGER
    logger.log_CTRL(utils::log::CTRL_ID::CDM_TEC, utils::log::CTRL_INFO::SERVICE, state ? 1 : 0);
    #endif
    PID::active(state);
}

F32 TEC::x(void) {
    constexpr int TIMES = 10;
    F32 sum = 0, min = 100.0f, max = 0.0f;
    for (auto i = 0; i < TIMES; i++) {
        auto v = _therm.aval();
        if (v > max)
            max = v;
        if (v < min)
            min = v;
        sum += v;
        utils::rtos::delay(1);
    }
    float temp = (sum - min - max) / (TIMES - 2);
    sys_msa.internal_write(0x921F, (uint16_t)(temp*256));
    return temp;
}

void TEC::y(F32 value) {
    _voltage = value;
    _dac.aval(VOLTAGE_NEUTRAL + value);
}

F32 TEC::y(void) { return _voltage; }

//  Here is the value I use: 0.7, 0.018, 0.05, -100, 100. The converging time is
//  about 150ms. -- Wuchun 2019/01/17
TEC::TEC()
    : utils::ActiveObject{"TEC", osPriorityAboveNormal, TEC_STACKSIZE},
      PID(),
      _therm{app::vio::AIN::MOD_THERM_ADC},
      _dac{app::vio::AOUT::TEC_DAC},
      _tec_enable(app::vio::DIO::EN_TEC),
      _tec_3v3_enable(app::vio::DIO::EN_3V3_TEC) {
   #if HAS_MODULE_HITLESS
        if (a_cfp2::hitless_flag) return;
    #endif
    _period = 20;
    y(0.0f);

    gain(0.11, 0.01, 0);
    integral_range(-100.0, 100.0);

}

void TEC::wait_tec_reach_target(uint32_t timeout_ms, bool need_fault) {
#if !HAS_CDM
    return;
#endif
    int tec_timeout = 0;
    float temp;
    while (fabs((temp = x()) - target()) > 5.0f) {
        if (++tec_timeout > timeout_ms) {

            if (need_fault || temp > 80.0f) {
                #if HAS_LOGGER
                logger.log_HTP(utils::log::HTP_ID::HTP_CDM_TEC, temp);
                logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_CDM_TEC, 0);
                #endif
                utils::debug::write_log("cdm tec %d,%d", (int)(temp * 1000), (int)(target() * 1000));
                app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_CDM_TEC, 0xB024, app::msa::FAULT_CDM_TEC, 1, false);
                task_fsm.goto_fault();
                return;
            } else {
                return;
            }
        }
        utils::rtos::delay(1);
    }
}

constexpr float TEMP_DELTA = 2.0f;
constexpr float TEMP_THRESHOLD = 75.0f;
constexpr int TEMP_THRESHOLD_TIMES = 10;
void TEC::spin(void) {
    int overtemp_times = 0;
    float temp;
    while (true) {
        utils::rtos::delay(_period);
        _breath_ticks ++;
        // utils::rtos::delay_until(_period);   //delay_until() cause Task switching error
        service();
        if (active()) {
            if (task_fsm.is_txOffOrAbove()) {
                if (fabs((temp = x()) - target()) > TEMP_DELTA) {
                    overtemp_times++;
                    if (overtemp_times > TEMP_THRESHOLD_TIMES) {
                        // dsp_canopus.dsp_power_down();
                        // oc_cdm.power(false);
 
                    }
                } else {
                    overtemp_times = 0;
                }
            } else {
                if ((temp = x()) > TEMP_THRESHOLD) {
                    overtemp_times++;
                    if (overtemp_times > TEMP_THRESHOLD_TIMES) {
   
                        // dsp_canopus.dsp_power_down();
                        // oc_cdm.power(false);
                        // utils::debug::write_log("tec OT,%d", int(temp * 1000));
                        // logStop = true;
                        #if HAS_LOGGER
                        logger.log_HTP(utils::log::HTP_ID::HTP_CDM_TEC, temp);
                        logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_CDM_TEC, 0);
                        #endif
                        utils::debug::write_log("tec OT,%d", int(temp * 1000));
                        app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_CDM_TEC, 0xB024, app::msa::FAULT_CDM_TEC, 1, false);
                        task_fsm.goto_fault();
                        while (1) { utils::rtos::delay(1); }
                    }
                } else {
                    overtemp_times = 0;
                }
            }
        }
    }
}

CDM::CDM()
    : vbx{app::vio::AOUT::MOD_VBX_DAC},
      vby{app::vio::AOUT::MOD_VBY_DAC},
      eqx{app::vio::AOUT::EQ_XP_DAC},
      eqy{app::vio::AOUT::EQ_YP_DAC},
      drb_en{app::vio::DIO::EN_4V_DRV},
      drb{app::vio::AOUT::DRV_4V_DAC},
      drs{app::vio::DIO::EN_3V3_DRV},
      x15v{app::vio::DIO::EN_15V},
      y15v{app::vio::DIO::EN_15V},
      ph_xp_dc{app::vio::AOUT::PH_XP_DAC},
      ph_xi_dc{app::vio::AOUT::PH_XI_DAC},
      ph_xq_dc{app::vio::AOUT::PH_XQ_DAC},
      ph_yp_dc{app::vio::AOUT::PH_YP_DAC},
      ph_yi_dc{app::vio::AOUT::PH_YI_DAC},
      ph_yq_dc{app::vio::AOUT::PH_YQ_DAC},
      ph_xp_ac{app::vio::AOUT::PH_XP_AC_DAC},
      ph_xi_ac{app::vio::AOUT::PH_XI_AC_DAC},
      ph_xq_ac{app::vio::AOUT::PH_XQ_AC_DAC},
      ph_yp_ac{app::vio::AOUT::PH_YP_AC_DAC},
      ph_yi_ac{app::vio::AOUT::PH_YI_AC_DAC},
      ph_yq_ac{app::vio::AOUT::PH_YQ_AC_DAC},
      mpd_dc{app::vio::AIN::MZ_MPD_DC_ADC},
      mpd_ac{app::vio::AIN::MZ_MPD_AC_ADC},
      tec{}
      {
    #if HAS_MODULE_HITLESS
        if (a_cfp2::hitless_flag) return;
    #endif
        pw = false;
        drvType = 0;       

      }

void CDM::get_vb_from_freq(void) {
#if !HAS_CDM
    return;
#endif
    float val_vbx, val_vby;
    val_vbx = sys_ddm.ddm_common_inram.vb_k * sys_ddm.itla_thz + sys_ddm.ddm_common_inram.vb_b;
    val_vby = sys_ddm.ddm_common_inram.vb_k * sys_ddm.itla_thz + sys_ddm.ddm_common_inram.vb_b;
    if (val_vbx < 7.5f) {
        val_vbx = 7.5f;
    } else if (val_vbx > 14.0f) {
        val_vbx = 14.0f;
    }
    if (val_vby < 7.5f) {
        val_vby = 7.5f;
    } else if (val_vby > 14.0f) {
        val_vby = 14.0f;
    }
    sys_ddm.VBx = val_vbx;
    sys_ddm.VBy = val_vby;

#if HAS_EQ_BALANCE
    if (sys_ddm.ddm_common_inram.num_of_EQ_freq < 1 || sys_ddm.ddm_common_inram.num_of_EQ_freq > app::ddm::DDM::MAX_DDM_EQ_NUM) { // invalid num
#endif
        sys_ddm.EQx = val_vbx;
        sys_ddm.EQy = val_vby;
#if HAS_EQ_BALANCE
    } else {
        sys_ddm.calc_eq_xy(sys_ddm.itla_thz * 1000, &sys_ddm.EQy, &sys_ddm.EQx);
        if (sys_ddm.EQy > sys_ddm.VBy) {
            sys_ddm.EQy = sys_ddm.VBy;
        }
        if (sys_ddm.EQx > sys_ddm.VBx) {
            sys_ddm.EQx = sys_ddm.VBx;
        }
    }
#endif
}

void CDM::comove_eq(float x, float y) {
#if !HAS_CDM
    return;
#endif
    eqx.aval(x);
    eqy.aval(y);
}

void CDM::comove_vbeq(float oldv, float newv) {
#if !HAS_CDM
    return;
#endif
    if (newv > oldv) {
        auto step_vx = (newv - oldv) / 8.0f;
        auto step_vy = (newv - oldv) / 8.0f;
        for (int i = 1; i < 8; i++) {
            vbx.aval(step_vx * i + oldv);
            vby.aval(step_vy * i + oldv);
            utils::rtos::delay(50);
            eqx.aval(step_vx * i + oldv);
            eqy.aval(step_vy * i + oldv);
        }

        vbx.aval(newv);
        vby.aval(newv);
        utils::rtos::delay(50);
        eqx.aval(newv);
        eqy.aval(newv);
    } else {
        auto step_vx = (oldv - newv) / 8.0f;
        auto step_vy = (oldv - newv) / 8.0f;
        for (int i = 1; i <= 8; i++) {
            eqx.aval(oldv - step_vx * i);
            eqy.aval(oldv - step_vy * i);
            vbx.aval(oldv - step_vx * i);
            vby.aval(oldv - step_vy * i);
        }
    }
}

void CDM::change_vb(void) {
#if !HAS_CDM
    return;
#endif
    if (!pw)
        return;
    auto orig_vbx = sys_ddm.VBx;
    get_vb_from_freq();
    comove_vbeq(orig_vbx, sys_ddm.VBx);

    utils::rtos::delay(20);
    comove_eq(sys_ddm.EQx, sys_ddm.EQy);
}

void CDM::power(bool state) {
#if !HAS_CDM
    return;
#endif
    app::vio::AOUT ph_xi_dac(app::vio::AOUT::PH_XI_DAC);
    app::vio::AOUT ph_xq_dac(app::vio::AOUT::PH_XQ_DAC);
    app::vio::AOUT ph_xp_dac(app::vio::AOUT::PH_XP_DAC);
    app::vio::AOUT ph_yi_dac(app::vio::AOUT::PH_YI_DAC);
    app::vio::AOUT ph_yq_dac(app::vio::AOUT::PH_YQ_DAC);
    app::vio::AOUT ph_yp_dac(app::vio::AOUT::PH_YP_DAC);

    if (state /* Power On */) {
        get_vb_from_freq();

        vbx.aval(0.0f);
        vby.aval(0.0f);
        eqx.aval(0.0f);
        eqy.aval(0.0f);

        x15v.state(app::vio::DIO::State::HIGH); // X 15V Enabled
        utils::rtos::delay(10);                 // 10ms > 4.2ms

        comove_vbeq(0, sys_ddm.VBx);
        utils::rtos::delay(20);
        comove_eq(sys_ddm.EQx, sys_ddm.EQy);

        drs.state(app::vio::DIO::State::HIGH); // 3.3v DRV supply power Enabled
        utils::rtos::delay(50);

        drb.aval(4.0); // first set a small vaule
        utils::rtos::delay(50);

        drb_en.state(app::vio::DIO::State::HIGH); // EN_4V_DRV drv bias
        utils::rtos::delay(30);                   // 5ms > 2.3 ms
        drb.aval(sys_ddm.ddm_other_inram.VDR_bias_vol);

        ph_xi_dac.aval(sys_ddm.ddm_other_inram.default_ph_xi_dac);
        ph_xq_dac.aval(sys_ddm.ddm_other_inram.default_ph_xq_dac);
        ph_xp_dac.aval(sys_ddm.ddm_other_inram.default_ph_xp_dac);
        ph_yi_dac.aval(sys_ddm.ddm_other_inram.default_ph_yi_dac);
        ph_yq_dac.aval(sys_ddm.ddm_other_inram.default_ph_yq_dac);
        ph_yp_dac.aval(sys_ddm.ddm_other_inram.default_ph_yp_dac);

        utils::imc::IMC_CDM_DRV imc_cmd_drv;
        uint8_t retry = 0;
        do {
            drvType = imc_cmd_drv.regr(0x0401);
            utils::rtos::delay(2);
        }while( MACOM_DRV != drvType && INPHI_DRV != drvType && NEOSEMI_DRV != drvType && retry++<2);
        
        if (MACOM_DRV == drvType) { // MACOM-6408
            imc_cmd_drv.regw(0x05260001);           //Enable SPI mode (default Analog)
            imc_cmd_drv.regw(0x04263fff);           //Enable autoupdate ADC (default no autoupdate)
            imc_cmd_drv.regw(0x04243fff);           //Enable ADC (default disables)
            imc_cmd_drv.regw(0x040e0028);           //out_bias_CH0
            imc_cmd_drv.regw(0x04100028);           //vga_bias_CH0
            imc_cmd_drv.regw(0x050e0028);           //out_bias_CH1
            imc_cmd_drv.regw(0x05100028);           //vga_bias_CH1
            imc_cmd_drv.regw(0x060e0028);           //out_bias_CH2
            imc_cmd_drv.regw(0x06100028);           //vga_bias_CH2
            imc_cmd_drv.regw(0x070e0028);           //out_bias_CH3
            imc_cmd_drv.regw(0x07100028);           //vga_bias_CH3
        } else if (INPHI_DRV == drvType) {          // INPHI-6426
            imc_cmd_drv.regw_noread(0x040a0001);    //reset
            imc_cmd_drv.regw(0x04340000);           //Release memory from OTP
            imc_cmd_drv.regw(0x040eff02);           //Set digital mode
        } else if (NEOSEMI_DRV == drvType) {        // NeoSemi Mercury
            imc_cmd_drv.regw_noread(0x040a0001);    // Step 1: Reset
            imc_cmd_drv.regw_noread(0x040e0001);    // Step 2: SPI
        } else { //invalid drvType
            #if HAS_LOGGER
            logger.log_FAULT(utils::log::FAULT_OTHER, utils::log::FAULT_INFO::FAULT_OTHER_CDM_REGW);
            #endif
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            task_fsm.goto_fault(app::msa::FAULT_OTHER_CDM_REGW);
        }
    } else /* Power Down */ {
        ph_xi_dac.aval(0);
        ph_xq_dac.aval(0);
        ph_xp_dac.aval(0);
        ph_yi_dac.aval(0);
        ph_yq_dac.aval(0);
        ph_yp_dac.aval(0);

        drb_en.state(app::vio::DIO::State::LOW); // EN_4V_DRV
        drb.dval(75);
        drs.state(app::vio::DIO::State::LOW); // 3V3_DRV

        comove_vbeq(sys_ddm.VBx, 0);

        x15v.state(app::vio::DIO::State::LOW); // X 15V Disable
    }
    pw = state;
}

} // namespace cdm
} // namespace oc
