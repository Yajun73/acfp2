#pragma once

#include "util_ao.h"
#include "app_vio.h"

namespace utils {
namespace ctrl {

class TraceTone : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 100;
  constexpr static int COARSE_TUNE_PERIOD = 100;

  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;

    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    
    TraceTone();
    ~TraceTone() = default;
    
    // enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    // int stage() { return _stage; }
    // void stage(int s) { _stage = s; }

  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:
    app::vio::AIN _ac_adc; // MPD_AC_ADC
    app::vio::AIN _dc_adc; // MPD_DC_ADC
    app::vio::AOUT _dac;
    float _value;
    int _period;
    static constexpr int TRACE_STACKSIZE = 2 * 256;    
};

}   // namespace ctrl
} // namespace utils

extern utils::ctrl::TraceTone trace_tone;