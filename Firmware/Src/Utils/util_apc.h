#pragma once

#include "util_ao.h"
#include "util_pid.h"
#include "app_vio.h"

namespace utils {
namespace ctrl {

class APC : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 100;
  constexpr static int COARSE_TUNE_PERIOD = 20;
  
  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;
    
    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    virtual void target(float value);
    virtual float target(void) { return utils::PID::target(); }


    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    bool isSteady();

    APC();
    ~APC() = default;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    int stage() { return _stage; }
    void stage(int s) { _stage = s; }
    uint16_t breath_ticks(void) { return _breath_ticks; }

  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:
    app::vio::AIN _adc;
    app::vio::AOUT _dac;
    float _value;
    int _period;
    float _last_y;

    int _stage;
    int _stage_cnt;    
    bool ultra_low_output_flag;
    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    static constexpr int APC_STACKSIZE = 5 * 256;
    uint16_t _breath_ticks = 0;
};

class APC_SOA : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 500;
  constexpr static int COARSE_TUNE_PERIOD = 250;
  
  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;
    
    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    virtual void target(float value);
    virtual float target(void) { return utils::PID::target(); }


    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    bool isSteady();

    APC_SOA();
    ~APC_SOA() = default;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    int stage() { return _stage; }
    void stage(int s) { _stage = s; }
    uint16_t breath_ticks(void) { return _breath_ticks; }
    static constexpr float DEFAULT_ATT_TARGET = 0.2f;
    app::vio::AOUT _dac_voa;
    app::vio::AOUT _dac_soa;
    
  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:


    float _last_y;

    int _period;

    int _stage;
    int _stage_cnt;    

    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    static constexpr int APC_SOA_STACKSIZE = 5 * 256;
    uint16_t _breath_ticks = 0;
};


}   // namespace ctrl
}   // namespace utils

extern utils::ctrl::APC apc;
extern utils::ctrl::APC_SOA apc_soa;