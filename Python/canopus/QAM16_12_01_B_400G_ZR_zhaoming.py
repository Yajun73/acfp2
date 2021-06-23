####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################

from api.canopus_enum import *

def run(chip):

    chip.api.SetHostBallMap (hrx_mapping=[0, 1, 2, 3], htx_mapping=[0, 1, 2, 3])

    stm_args = {'path': Path.BOTH,
            'line_fec': Line_Fec.ZR,
            'pilot_symbol_separation': 0,
            'line_shaping': 0,
            'line_modulation': Line_Modulation.LM_QAM16,
            'bcd_mode': 0,
            'ltx_osr': Osr_Line.ONE,
            'lrx_osr': Osr_Line.SIX_OVER_FIVE,
            'reference_clock': 0x0,
            'signal_type': [Signal_Type.ST_400GE, Signal_Type.ST_400GE, Signal_Type.ST_400GE, Signal_Type.ST_400GE],
            'line_mapping': [Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE],
            'host_modulation': Host_Modulation.HM_PAM4}

    chip.api.SetTransceiverMode(**stm_args)

    tx_skew = [0, -0.11, -0.37, -0.54]
    #tx_skew = [0, 0,0,0]
    for ii in range(4):
        if ii > 0:
            skew = int(round(tx_skew[ii] * 512)) &0xffff
            chip.api.SetLineEgressLowSrLaneSkew(ii, skew, 0)
            print ii, hex(skew)
            print chip.api.GetLineEgressLowSrLaneSkew(ii)

    pre_coefs = [-0.03, 0.03, -0.09, 0.7, -0.09, 0.03, -0.03,]
#     pre_coefs = [-0., 0., -0.01, 0.7, -0.1, 0.0, -0.0,]

    coefs = [(int(k*128)&0x1ff) for k in pre_coefs]
    chip.api.SetLineEgressLowSrFilterCoefficients(0, coefs)
    chip.api.SetLineEgressLowSrFilterCoefficients(1, coefs)
    chip.api.SetLineEgressLowSrFilterCoefficients(2, coefs)
    chip.api.SetLineEgressLowSrFilterCoefficients(3, coefs)
    chip.api.SetLineEgressLowSrLaneAttenuation(0, int(65536*0.60))
    chip.api.SetLineEgressLowSrLaneAttenuation(1, int(65536*0.60))
    chip.api.SetLineEgressLowSrLaneAttenuation(2, int(65536*0.60))
    chip.api.SetLineEgressLowSrLaneAttenuation(3, int(65536*0.60))
   
 
    #coefs = [int(-0.05*128) & 0x1ff, int(0.05*128) & 0x1ff, int(-0.14*128) & 0x1ff, int(1 * 100) & 0x1ff, int(-0.14*128) & 0x1ff,int(0.05*128) & 0x1ff, int(-0.05*128) & 0x1ff]
    #pre_coefs = [-0.03, 0.03, -0.09, 0.7, -0.09, 0.03, -0.03]
    #pre_coefs = [-0., 0., -0.1, 0.7, -0.1, 0.0, -0.0,]
    #coefs = [(int(k*128)&0x1ff) for k in pre_coefs]
    #chip.api.SetLineEgressLowSrFilterCoefficients(0, coefs)
    #chip.api.SetLineEgressLowSrFilterCoefficients(1, coefs)
    #chip.api.SetLineEgressLowSrFilterCoefficients(2, coefs)
    #chip.api.SetLineEgressLowSrFilterCoefficients(3, coefs)
    
    chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i=-4)
    chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i=9)


 
'''
    chip.api.SetHostIngressLanePolarity(polarity=0)

    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_0, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_1, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_2, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_3, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_4, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_5, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_6, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_7, coefficients=[0x0, 0x3E7, 0x0], low_eye=0x3E7, high_eye=0x7D0)
'''

'''
#coefs = [int(-0.014*128) & 0x1ff, int(0.01*128) & 0x1ff, int(-0.1*128) & 0x1ff, int(1 * 100) & 0x1ff, int(-0.1*128) & 0x1ff,int(0.01*128) & 0x1ff, int(-0.014*128) & 0x1ff]
    
coefs = [int(-0*128) & 0x1ff, int(0*128) & 0x1ff, int(-0*128) & 0x1ff, int(1 * 100) & 0x1ff, int(-0*128) & 0x1ff,int(0*128) & 0x1ff, int(0*128) & 0x1ff]

coefs = [int(-0.05*128) & 0x1ff, int(0.05*128) & 0x1ff, int(-0.14*128) & 0x1ff, int(1 * 100) & 0x1ff, int(-0.14*128) & 0x1ff,int(0.05*128) & 0x1ff, int(-0.05*128) & 0x1ff]
chip.api.SetLineEgressLowSrFilterCoefficients(0, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(1, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(2, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(3, coefs)


tx_amp = [0.78, 0.87, 0.90, 0.83] #[1.0,1.0,1.0,1.0]

tx_amp = [0.40, 0.40, 0.40, 0.40] #[1.0,1.0,1.0,1.0]

tx_amp = [xx * 1.0 for xx in tx_amp]
for ii in range(4):
    x = int(round((1 - tx_amp[ii]) * ((1<<16) - 1)))
    chip.api.SetLineEgressLowSrLaneAttenuation(ii, x)

tx_skew = [0, -0.11, -1.1, -1.4]
for ii in range(4):
    if ii > 0:
        skew = int(round(tx_skew[ii] * 512))
        print ii, skew
        chip.api.SetLineEgressLowSrLaneSkew(ii, skew, 0)

chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i=-4)
chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i=4)

    
tx_skew = [0, -0.11, -0.37, -0.54]
for ii in range(4):
    if ii > 0:
        skew = int(round(tx_skew[ii] * 512))
        print ii, skew
        chip.api.SetLineEgressLowSrLaneSkew(ii, skew, 0)
'''