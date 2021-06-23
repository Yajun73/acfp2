import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct


from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC

PORTAL = 'COM19'

if __name__ == '__main__':
    b = Broker()
    b.port = PORTAL
    dsp = Canopus(b)
    
    
    # b.mdio_write(0x906A, 0)
    dsp.SetHostIngressLanePolarity(0x62)
    time.sleep(3)
    dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(3,1,7,0,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(3,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(3,2,7,1)
    
    time.sleep(3)

    log_file = open("Chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, CHA BITs_Egress, CHA ERRORs_Egress, "\
                "CHC BITs_Egress, CHC ERRORs_Egress, "\
                "CHA Post_Egress, CHC Post_Egress, "\
                "CHA BITs_Ingress, CHA ERRORs_Ingress, "\
                "CHC BITs_Ingress, CHC ERRORs_Ingress, "\
                "CHA Post_Ingress, CHC Post_Ingress, "\
                "CHA PRBS_BITs_Egress, CHA PRBS_ERRORs_Egress, "\
                "CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress, "\
                "CHA PRBS_BITs_Ingress, CHA PRBS_ERRORs_Ingress, "\
                "CHC PRBS_BITs_Ingress, CHC PRBS_ERRORs_Ingress\n")
    #log_file.write('Time, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')

    i = 0
    dsp.TriggerMonitors()
    while True:
        cha_egr = dsp.get_error_correction_statistics(2, 2)
        chc_egr = dsp.get_error_correction_statistics(3, 2)
        cha_ingr = dsp.get_error_correction_statistics(2, 1)
        chc_ingr = dsp.get_error_correction_statistics(3, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(3,2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(3,1)


        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
            cha_egr['accum_bit_count'],
            cha_egr['accum_corrected_error_count'],
            chc_egr['accum_bit_count'],
            chc_egr['accum_corrected_error_count'],
            cha_egr['accum_uncorrected_codeword_count'],
            chc_egr['accum_uncorrected_codeword_count'],
            cha_ingr['accum_bit_count'],
            cha_ingr['accum_corrected_error_count'],
            chc_ingr['accum_bit_count'],
            chc_ingr['accum_corrected_error_count'],
            cha_ingr['accum_uncorrected_codeword_count'],
            chc_ingr['accum_uncorrected_codeword_count'],
            cha_egr_prbs['accum_prbs_bit_count'],
            cha_egr_prbs['accum_prbs_error_count'],
            chc_egr_prbs['accum_prbs_bit_count'],
            chc_egr_prbs['accum_prbs_error_count'],
            cha_ingr_prbs['accum_prbs_bit_count'],
            cha_ingr_prbs['accum_prbs_error_count'],
            chc_ingr_prbs['accum_prbs_bit_count'],
            chc_ingr_prbs['accum_prbs_error_count']
            ))
        dsp.TriggerMonitors()
        print(i)
        i+=1
        # print(abc.curr_demod(1))
        # time.sleep(1)
    
