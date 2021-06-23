####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################

from api.canopus_enum import *


def run(chip):

    chip.api.SetHostBallMap(hrx_mapping=[0,1,2,3], htx_mapping=[0,1,2,3])

    stm_args = {'path': Path.BOTH,     
                'line_fec': Line_Fec.SDFEC_DC,     
                'pilot_symbol_separation': 0,     
                'line_shaping': 22,     
                'line_modulation': Line_Modulation.LM_QAM16,     
                'bcd_mode': 22100,     
                'ltx_osr': Osr_Line.THREE_OVER_TWO,     
                'lrx_osr': Osr_Line.THREE_OVER_TWO,     
                'reference_clock': 0x0,     
                'signal_type': [Signal_Type.ST_FLEXO, Signal_Type.ST_FLEXO, Signal_Type.ST_DISABLE, Signal_Type.ST_DISABLE],     
                'line_mapping': [Line_Mapping.GMP_P, Line_Mapping.GMP_P, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE],     
                'host_modulation': Host_Modulation.HM_PAM4}

    chip.api.SetTransceiverMode(**stm_args)

    chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_HI, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
    chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_HQ, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
    chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_VI, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
    chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_VQ, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)

    chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_HI, amplitude=0xD70A)
    chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_HQ, amplitude=0xD70A)
    chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_VI, amplitude=0xD70A)
    chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_VQ, amplitude=0xD70A)

    chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_HI, skew=0)
    chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_HQ, skew=0)
    chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_VI, skew=0)
    chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_VQ, skew=0)

    p = 0.3
    coefs = [0] * 28 + [int(-p * 128) & 0xff, int(0.9 * 128) & 0xff, int(-p * 128) & 0xff] + [0] * 29
    chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_HI, coefficients=coefs, enable=Enable.ENABLE)
    chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_HQ, coefficients=coefs, enable=Enable.ENABLE)
    chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_VI, coefficients=coefs, enable=Enable.ENABLE)
    chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_VQ, coefficients=coefs, enable=Enable.ENABLE)

    chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i=0)
    chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i=0)

    chip.api.SetHostIngressLanePolarity(polarity=0)

    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_0, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_1, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_2, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_3, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_4, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_5, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_6, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
    chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_7, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)