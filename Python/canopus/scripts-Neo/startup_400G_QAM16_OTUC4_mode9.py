####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################
# 400G QAM16 SDFEC, 4x100GE PAM4, 69Gbaud

from time import sleep
from canopus.evk.leopard.leopard_board import Leopard_Evk
from api.canopus_enum import *
from canopus.chip.shortcuts import Shortcuts
import canopus.chip.startups.modes.mode_400G_16QAM_9_I_12 as startup

print 'Running...'

loopback = False
crossover = False

evk = Leopard_Evk("localhost:7001", 1)
evk.startup()
chip = evk.chips[0]

if crossover:
    evk.set_device_context(1)

chip.load_and_boot_fw(fw_image_path=r"C:\Canopus\v011_N\canopus_dv_A\CANOPUS_CHIP_DV\trunk\canopus\fw\bin\flash_image_normal_v0_11_2_0_N.bin")

#startup.run(chip=chip)

chip.api.SetHostBallMap(hrx_mapping=[0,1,2,3], htx_mapping=[0,1,2,3])

stm_args = {'path': Path.BOTH,     
            'line_fec': Line_Fec.SDFEC_LP_DC,   
            'pilot_symbol_separation': 20,     
            'line_shaping': 0,     
            'line_modulation': Line_Modulation.LM_QAM16,     
            'bcd_mode': 7200,     
            'ltx_osr': Osr_Line.THREE_OVER_TWO,     
            'lrx_osr': Osr_Line.THREE_OVER_TWO,     
            'reference_clock': 0x0,     
            'signal_type': [Signal_Type.ST_FLEXO]*4,     
            'line_mapping': [Line_Mapping.GMP_P]*4,     
            'host_modulation': Host_Modulation.HM_PAM4}

chip.api.SetTransceiverMode(**stm_args)


# pulse shaping, roll off=0.2, root raised cosine
chip.api.SetLineEgressHighSrPulseShaping (lane = Line_Lane_Selector.LINE_LANE_HI, roll_off_factor = Roll_Off_Factor.PSF_ROF_0P2, pulse_shaping_filter = Pulse_Shaping_Filter.ROOT_RAISED_COSINE)
chip.api.SetLineEgressHighSrPulseShaping (lane = Line_Lane_Selector.LINE_LANE_HQ, roll_off_factor = Roll_Off_Factor.PSF_ROF_0P2, pulse_shaping_filter = Pulse_Shaping_Filter.ROOT_RAISED_COSINE)
chip.api.SetLineEgressHighSrPulseShaping (lane = Line_Lane_Selector.LINE_LANE_VI, roll_off_factor = Roll_Off_Factor.PSF_ROF_0P2, pulse_shaping_filter = Pulse_Shaping_Filter.ROOT_RAISED_COSINE)
chip.api.SetLineEgressHighSrPulseShaping (lane = Line_Lane_Selector.LINE_LANE_VQ, roll_off_factor = Roll_Off_Factor.PSF_ROF_0P2, pulse_shaping_filter = Pulse_Shaping_Filter.ROOT_RAISED_COSINE)

# Line TX skew
chip.api.SetLineEgressHighSrLaneSkew (lane = Line_Lane_Selector.LINE_LANE_HI, skew = 0) #0
chip.api.SetLineEgressHighSrLaneSkew (lane = Line_Lane_Selector.LINE_LANE_HQ, skew = 0)  # 5 n*1/64UI
chip.api.SetLineEgressHighSrLaneSkew (lane = Line_Lane_Selector.LINE_LANE_VI, skew = 0) #0 
chip.api.SetLineEgressHighSrLaneSkew (lane = Line_Lane_Selector.LINE_LANE_VQ, skew = 0)  #5

# Line TX pre-emphasis
p1 = -0.1  #-0.40
p2 = 0.0  # 0.025
coefs = [0] * 27 + [int(p2 * 128) & 0xff, int(p1 * 128) & 0xff, int(0.9 * 128) & 0xff, int(p1 * 128) & 0xff, int(p2 * 128) & 0xff] + [0] * 28
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_HI, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_HQ, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_VI, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_VQ, coefficients = coefs, enable = Enable.ENABLE)

# LTX amplitude
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_HI, amplitude = 0x9000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_HQ, amplitude = 0x9000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_VI, amplitude = 0x9000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_VQ, amplitude = 0x9000)


# Line Ingress Skew
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i= 0)  #0  1 = 1/64UI
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i= 0)  #5


# HTX pre-emphasis
s1 = [-70, 560, -50]
amp_low = 1000
amp_high = 2000
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_0, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_1, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_2, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_3, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_4, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_5, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_6, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_7, coefficients=s1, low_eye=amp_low, high_eye=amp_high)
                                          


'''
Turn on Host Far Loopback

'''

if loopback:
    chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_A, True)
    chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_B, True)
    chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_C, True)
    chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_D, True)


'''
Enable Line PCS generator and checker.
'''

'''
Enable Line framed prbs generator and checker.
'''


print "Test pattern.."
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_B, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_D, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)

chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_B, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_D, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)


''''
 Checking ISM status
'''
time_out = 0
while (chip.api.ReadRegister(chip.api.ReadRegister(0x800002d0)['value']| 0x10000000)['value'] != 0xFF and (time_out<20)):
    print 'Waiting for Line Ingress SM'
    sleep(1)
    time_out +=1
    if time_out >=20:
        print "Time out reached"

# useful command
chip.support.dsp_status(display=1, return_str=0)  # DSP status


'''
Faw error statistics
'''

def printBER( error_count , bit_count ):
    if bit_count > 0:
        ber = str(1.0*error_count/bit_count)
    else:
        ber = "unlocked"
    response = ber + " ( error = "+str(error_count)+", bit count = "+str(bit_count)+" )"
    return response


#Pre-Fec BER
chip.api.TriggerMonitors() # clear error counter
chip.api.GetFawErrorStatistics()  # Discard 1st reading 
chip.api.TriggerMonitors()  # clear error counter
faw=chip.api.GetFawErrorStatistics()
print "FAW..."
print "    Accum BER       =",printBER(faw["accum_fas_error_count"],faw["accum_fas_bit_count"])
print "    Max BER       =",printBER(faw["max_fas_error_count"],faw["max_fas_bit_count"])
print "    Min BER       =",printBER(faw["min_fas_error_count"],faw["min_fas_bit_count"])

'''
#Post-FEC errors
'''

# Post-FEC BER
chip.api.TriggerMonitors()
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__INGRESS)
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_B, Direction.DIRECTION__INGRESS)
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_D, Direction.DIRECTION__INGRESS)

chip.api.TriggerMonitors()
post_fec_a=chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__INGRESS)
post_fec_b=chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_B, Direction.DIRECTION__INGRESS)
post_fec_c=chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)
post_fec_d=chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_D, Direction.DIRECTION__INGRESS)

print "Line Post-FEC BER (Ch A).."
print "    Accum BER       =",printBER(post_fec_a["accum_prbs_error_count"],post_fec_a["accum_prbs_bit_count"])
print "    Max BER       =",printBER(post_fec_a["max_prbs_error_count"],post_fec_a["max_prbs_bit_count"])
print "    Min BER       =",printBER(post_fec_a["min_prbs_error_count"],post_fec_a["min_prbs_bit_count"])

print "Line Post-FEC BER (Ch B).."
print "    Accum BER       =",printBER(post_fec_b["accum_prbs_error_count"],post_fec_b["accum_prbs_bit_count"])
print "    Max BER       =",printBER(post_fec_b["max_prbs_error_count"],post_fec_b["max_prbs_bit_count"])
print "    Min BER       =",printBER(post_fec_b["min_prbs_error_count"],post_fec_b["min_prbs_bit_count"])

print ""
print "Line Post-FEC BER (Ch C).."
print "    Accum BER       =",printBER(post_fec_c["accum_prbs_error_count"],post_fec_c["accum_prbs_bit_count"])
print "    Max BER       =",printBER(post_fec_c["max_prbs_error_count"],post_fec_c["max_prbs_bit_count"])
print "    Min BER       =",printBER(post_fec_c["min_prbs_error_count"],post_fec_c["min_prbs_bit_count"])

print "Line Post-FEC BER (Ch D).."
print "    Accum BER       =",printBER(post_fec_d["accum_prbs_error_count"],post_fec_d["accum_prbs_bit_count"])
print "    Max BER       =",printBER(post_fec_d["max_prbs_error_count"],post_fec_d["max_prbs_bit_count"])
print "    Min BER       =",printBER(post_fec_d["min_prbs_error_count"],post_fec_d["min_prbs_bit_count"])

def tdsp():
    reg = chip.api.ReadRegister(0x88800008)['value'] & 0x0
    chip.api.WriteRegister(0x88800008,reg)


'''
# AGC on (default)
chip.api.WriteRegister(address=0x888000b4, value=0x38700100)  # AGC on
chip.api.WriteRegister(address=0x888000b0, value=0x40100400) # AGC on

# AGC off
chip.api.WriteRegister(address=0x888000b4, value=0x38703d00)  # AGC off
chip.api.WriteRegister(address=0x888000b0, value=0x40100401) # AGC off

# constellation plot
from canopus.chip.support_standalone.canopus_support_du  import *

fcrdu=FcrDu(chip.api)
fcrdu.run_du()
fcrdu.show()

# Frequency domain filter mask
gain=0.5  # -1 <= gain <= 3.0 
mag = int(round(abs(gain) * (1<<5)))
if gain < 0: mag = 256 - mag

chip.api.SetLineEgressHighSrFrequencyMaskBoost(lane=0, frequency_bin=25, gain=mag, frequency_mask_width=2)



'''
