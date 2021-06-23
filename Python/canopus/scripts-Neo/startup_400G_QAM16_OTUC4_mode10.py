####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################
# 400G QAM16 SDFEC, 4x100GE PAM4

from time import sleep
from canopus.evk.leopard.leopard_board import Leopard_Evk
from api.canopus_enum import *
from canopus.chip.shortcuts import Shortcuts
#import canopus.chip.startups.modes.mode_400G_16QAM_9_I_12A as startup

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
            'ltx_osr': Osr_Line.ONE,     
            'lrx_osr': Osr_Line.SIX_OVER_FIVE,     
            'reference_clock': 0x0,     
            'signal_type': [Signal_Type.ST_FLEXO]*4,     
            'line_mapping': [Line_Mapping.GMP_P]*4,     
            'host_modulation': Host_Modulation.HM_PAM4}

chip.api.SetTransceiverMode(**stm_args)

# DO NOT call HI skew

tx_skew_hq_ui = 0.1 #0.15
skew_hq = int(round(tx_skew_hq_ui * 512))
chip.api.SetLineEgressLowSrLaneSkew(lane=1, skew=skew_hq, reserved=0)

tx_skew_vi_ui = 0.01 #-0.05
skew_vi = int(round(tx_skew_vi_ui * 512))
chip.api.SetLineEgressLowSrLaneSkew(lane=2, skew=skew_vi, reserved=0)

# VI
tx_skew_vq_ui = 0.01
skew_vq = int(round(tx_skew_vq_ui * 512))
chip.api.SetLineEgressLowSrLaneSkew(lane=3, skew=skew_vq, reserved=0)


# Line Egress pre-emphasis

print "LTX pre-emphasis..."
p1 = -0.2 # -0.05 is the best or -0.15
p2 = 0.00  # 0.01
coefs = [0] * 2 + [int(p2 * 128) & 0x1ff, int(p1 * 128) & 0x1ff, int(1 * 100) & 0x1ff, int(p1 * 128) & 0x1ff, int(p2 * 128) & 0x1ff] + [0] * 2
chip.api.SetLineEgressLowSrFilterCoefficients(lane = Line_Lane_Selector.LINE_LANE_HI, coefficients=coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(lane = Line_Lane_Selector.LINE_LANE_HQ,coefficients=coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(lane = Line_Lane_Selector.LINE_LANE_VI, coefficients=coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(lane = Line_Lane_Selector.LINE_LANE_VQ, coefficients=coefs)


print "LTX attenuation..."
# Line Egress attenuation
low_sr_attn = 35000  #35000
chip.api.SetLineEgressLowSrLaneAttenuation(lane=Line_Lane_Selector.LINE_LANE_HI, attenuation=low_sr_attn)
chip.api.SetLineEgressLowSrLaneAttenuation(lane=Line_Lane_Selector.LINE_LANE_HQ, attenuation=low_sr_attn)
chip.api.SetLineEgressLowSrLaneAttenuation(lane=Line_Lane_Selector.LINE_LANE_VI, attenuation=low_sr_attn)
chip.api.SetLineEgressLowSrLaneAttenuation(lane=Line_Lane_Selector.LINE_LANE_VQ, attenuation=low_sr_attn)


# Line Ingress Skew
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i= 0)  #0  1 = 1/64UI
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i= 0)  #5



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


