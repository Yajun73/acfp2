#pragma once

#include "util_ao.h"
#include "util_pid.h"

#include "app_vio.h"

namespace oc {
namespace cdm {

using F32 = float;

class TEC : public utils::PID, public utils::ActiveObject {
  public:
    virtual void active(bool state) override;
    virtual F32 x(void) override;
    virtual void y(F32) override;
    virtual F32 y(void) override;

    virtual bool active(void) {
        return utils::PID::active();
    }

    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void wait_tec_reach_target(uint32_t timeout_ms, bool need_fault);

    TEC();
    ~TEC() = default;
    uint16_t breath_ticks(void) { return _breath_ticks; }

  protected:
    void spin(void);
    static constexpr int TEC_STACKSIZE = 5 * 256;
    static constexpr F32 VREF = 2.5f;
    static constexpr F32 VOLTAGE_NEUTRAL = VREF / 2.0f;
    app::vio::AIN _therm;
    app::vio::AOUT _dac;
    app::vio::DIO _tec_enable;
    app::vio::DIO _tec_3v3_enable;
    F32 _voltage;

    int _period;
    uint16_t _breath_ticks = 0;
};

class CDM {
  public:
    CDM();
    ~CDM() = default;

    void power(bool state);
    void get_vb_from_freq(void);
    void change_vb();
    void comove_vbeq(float oldv, float newv);
    void comove_eq(float x, float y);

    app::vio::AOUT vbx, vby, eqx, eqy;
    app::vio::DIO drs;
    app::vio::DIO x15v, y15v;
    app::vio::DIO drb_en;
    app::vio::AOUT drb;
    app::vio::AOUT ph_xp_dc, ph_xi_dc, ph_xq_dc, ph_yp_dc, ph_yi_dc, ph_yq_dc;
    app::vio::AOUT ph_xp_ac, ph_xi_ac, ph_xq_ac, ph_yp_ac, ph_yi_ac, ph_yq_ac;
    app::vio::AIN mpd_dc, mpd_ac;

    TEC tec;
    static constexpr uint16_t MACOM_DRV = 0x4d41;
    static constexpr uint16_t INPHI_DRV = 0x21b8;
    static constexpr uint16_t NEOSEMI_DRV = 0x1506;
    uint16_t drvType;
    bool pw;
};
} // namespace cdm
} // namespace oc

extern oc::cdm::CDM oc_cdm;
