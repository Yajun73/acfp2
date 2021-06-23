####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################
from time import sleep
from canopus.evk.leopard.leopard_board import Leopard_Evk
from api.canopus_enum import *
from canopus.chip.shortcuts import Shortcuts
import canopus.chip.startups.modes.QPSK_4_I_66_200G_startup as startup
from decimal import Decimal

print 'Running...'

loopback = False
crossover = False

evk = Leopard_Evk("localhost:7001", 1)
evk.startup()
chip = evk.chips[0]

if crossover:
    evk.set_device_context(1)

chip.load_and_boot_fw(fw_image_path=r"C:\Canopus\v011_N\canopus_dv_A\CANOPUS_CHIP_DV\trunk\canopus\fw\bin\flash_image_normal_v0_13_2_0_N.bin")

#startup.run(chip=chip)

chip.api.SetHostBallMap (hrx_mapping = [0,1,2,3], htx_mapping = [0,1,2,3])
stm_args = {'path': Path.BOTH, 
            'line_fec': Line_Fec.SDFEC_LP_SC, 
            'pilot_symbol_separation': 20, 
            'line_shaping': 0, 
            'line_modulation': Line_Modulation.LM_QPSK, 
            'bcd_mode': 36000, 
            'ltx_osr': Osr_Line.THREE_OVER_TWO, 
            'lrx_osr': Osr_Line.THREE_OVER_TWO, 
            'reference_clock': 0x0, 
            'signal_type': [Signal_Type.ST_DISABLE, Signal_Type.ST_DISABLE, Signal_Type.ST_OTL, Signal_Type.ST_DISABLE], 
            'line_mapping': [Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_P, Line_Mapping.GMP_NONE], 
            'host_modulation': Host_Modulation.HM_PAM4 
            }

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
p1 = -0.25  #-0.40
p2 = 0.0  # 0.025
coefs = [0] * 27 + [int(p2 * 128) & 0xff, int(p1 * 128) & 0xff, int(0.9 * 128) & 0xff, int(p1 * 128) & 0xff, int(p2 * 128) & 0xff] + [0] * 28
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_HI, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_HQ, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_VI, coefficients = coefs, enable = Enable.ENABLE)
chip.api.SetLineEgressHighSrPreEmphasis (lane = Line_Lane_Selector.LINE_LANE_VQ, coefficients = coefs, enable = Enable.ENABLE)

# LTX amplitude
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_HI, amplitude = 0xC000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_HQ, amplitude = 0xC000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_VI, amplitude = 0xC000)
chip.api.SetLineEgressHighSrLaneAmplitude (lane = Line_Lane_Selector.LINE_LANE_VQ, amplitude = 0xC000)


# Line Ingress Skew
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i= 5)  #0  1 = 1/64UI
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i= 20)  #-5

chip.api.SetHostIngressLanePolarity (polarity = 0)

print "Host TX pre-emphasis.."
s1 = [-70, 560, -50]
chip.api.SetHostIngressFilterCoefficients (lane = Host_Lane.HOST_LANE_4, coefficients = s1, low_eye = 1000, high_eye = 2000)
chip.api.SetHostIngressFilterCoefficients (lane = Host_Lane.HOST_LANE_5, coefficients = s1, low_eye = 1000, high_eye = 2000)


'''
Turn on Host Far Loopback

'''

if loopback:
    chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_C, True)


'''
Enable Line framed prbs generator and checker.
'''
print "Test pattern.."
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)

'''
Reading checkers post-fec errors

'''
print "Checker statistics.."
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)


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

chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i= 5)  #5  1 = 1/64UI
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i= 15)  #5

chip.support.dsp_status(display=1, return_str=0)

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

'''
# Host RX
chip.api.TriggerMonitors()
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__EGRESS)
chip.api.TriggerMonitors()
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__EGRESS)
'''

# Post-FEC BER
chip.api.TriggerMonitors()
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)
chip.api.TriggerMonitors()
post_fec_c=chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)
print ""
print "Line Post-FEC BER (Ch C).."
print "    Accum BER       =",printBER(post_fec_c["accum_prbs_error_count"],post_fec_c["accum_prbs_bit_count"])
print "    Max BER       =",printBER(post_fec_c["max_prbs_error_count"],post_fec_c["max_prbs_bit_count"])
print "    Min BER       =",printBER(post_fec_c["min_prbs_error_count"],post_fec_c["min_prbs_bit_count"])


def tdsp():
    reg = chip.api.ReadRegister(0x88800008)['value'] & 0x0
    chip.api.WriteRegister(0x88800008,reg)


