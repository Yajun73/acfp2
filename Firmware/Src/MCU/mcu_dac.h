#pragma once

#include <stdint.h>

#include <DacLib.h>
#include <DioLib.h>

namespace mcu {
namespace dac {

enum class ID : uint8_t {

#if defined(MCU_MAIN)

    TX_VOA_DAC,     //DAC0  TX VOA control, Vtx_voa = Vdac * 3
    DRV_4V_DAC,     //DAC1  4V_DRV Control, 4V_DRV = 5.03 -Vdac
    TEC_DAC,        //DAC4  TEC control, VTEC= -5* (Vdac - 1.25)


#elif defined(MCU_ABC)
    RX_LOS_TH_DAC,  //DAC1  //RX_LOS_TH control, V = Vdac
    MOD_VBX_DAC,    //DAC3/P4.0 //modulator bias voltage, V = 6.17* Vdac
    MOD_VBY_DAC,    //DAC4      //modulator bias voltage, V = 6.17* Vdac
    PH_XI_AC_DAC,   //DAC5/P4.4 //modulator dither AC signal, V =  Vdac/3
    PH_XQ_AC_DAC,   //DAC6/P4.1 //modulator dither AC signal, V =  Vdac/3
    PH_YI_AC_DAC,   //DAC7/P4.2 //modulator dither AC signal, V =  Vdac/3
    PH_YQ_AC_DAC,   //DAC8/P5.0 //modulator dither AC signal, V =  Vdac/3
    PH_XP_AC_DAC,   //DAC9/P5.1 //modulator dither AC signal, V =  Vdac/3
    PH_YP_AC_DAC,   //DAC10/P5.2    //modulator dither AC signal, V =  Vdac/3
    SOA_PW_DAC,     //DAC11/P5.3,    used to control the output voltage of SOA_PW.  Vout = 3.3V - 2.249*VDAC
#else
#warning "only support MCU_MAIN and MCU_ABC"
#endif
    ID_MAX
};

class VDAC {
   public:
    VDAC();
    ~VDAC() = default;

    float aval(int);
    void aval(int, float);
    uint16_t dval(int);
    void dval(int, uint16_t);
};

}  // namespace dac
}  // namespace mcu

extern mcu::dac::VDAC mcu_vdac;
