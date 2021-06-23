import sys
sys.path.append('..')

import unittest
import random
import secrets
import time
import struct

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.ddm import DDM

# random.seed(time.time()

if __name__ == '__main__':
    b = Broker()
    b.port = 'COM25'
    dsp = Canopus(b)
    ddm = DDM(b)
    
    dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
    log_file = open("chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    #log_file.write('Time, BITs, ERRORs,BER, host_bit_count, host_err_count, host_post_err, Postbitcount, post err_count, resync_count, accum_fas_bit_count, accum_fast_err_count, faw_ber\n')
    log_file.write('Time, temperature, txpower, rxpower, pre-fec-ber, post-fec-cwc, A_egress_accum_bit_count, A_egress_accum_corrected_error_count, A_egress_accum_uncorrected_codeword_count, A_egress_accum_prbs_bit_count, A_egress_accum_prbs_error_count, A_ingress_accum_bit_count, A_ingress_accum_corrected_error_count, A_ingress_accum_uncorrected_codeword_count, A_ingress_accum_prbs_bit_count, A_ingress_accum_prbs_error_count')
    log_file.write(      'C_egress_accum_bit_count, C_egress_accum_corrected_error_count, C_egress_accum_uncorrected_codeword_count, C_egress_accum_prbs_bit_count, C_egress_accum_prbs_error_count, C_ingress_accum_bit_count, C_ingress_accum_corrected_error_count, C_ingress_accum_uncorrected_codeword_count, C_ingress_accum_prbs_bit_count, C_ingress_accum_prbs_error_count\n')

    i = 0
    dsp.TriggerMonitors()
    time.sleep(5)
    dsp.TriggerMonitors()
    for i in range(10):
        cha_egr = dsp.get_error_correction_statistics(0, 2)
        chc_egr = dsp.get_error_correction_statistics(2, 2)
        cha_ingr = dsp.get_error_correction_statistics(0, 1)
        chc_ingr = dsp.get_error_correction_statistics(2, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)

        pre_fec_ber = (cha_ingr['accum_corrected_error_count'] + 
                chc_ingr['accum_corrected_error_count']) / (cha_ingr['accum_bit_count'] + 
                chc_ingr['accum_bit_count'])
        post_fec_cwc = (cha_ingr['accum_uncorrected_codeword_count'] +
                chc_ingr['accum_uncorrected_codeword_count'])

        # log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
        #     time.strftime("%Y%m%d%H%M%S"),
        #     cha_egr['accum_bit_count'],
        #     cha_egr['accum_corrected_error_count'],            
        #     chc_egr['accum_bit_count'],
        #     chc_egr['accum_corrected_error_count'],
        #     cha_egr['accum_uncorrected_codeword_count'],
        #     chc_egr['accum_uncorrected_codeword_count'],
        #     cha_ingr['accum_bit_count'],
        #     cha_ingr['accum_corrected_error_count'],
        #     chc_ingr['accum_bit_count'],
        #     chc_ingr['accum_corrected_error_count'],
        #     cha_ingr['accum_uncorrected_codeword_count'],
        #     chc_ingr['accum_uncorrected_codeword_count'],
        #     cha_egr_prbs['accum_prbs_bit_count'],
        #     cha_egr_prbs['accum_prbs_error_count'],
        #     chc_egr_prbs['accum_prbs_bit_count'],
        #     chc_egr_prbs['accum_prbs_error_count'],
        #     cha_ingr_prbs['accum_prbs_bit_count'],
        #     cha_ingr_prbs['accum_prbs_error_count'],
        #     chc_ingr_prbs['accum_prbs_bit_count'],
        #     chc_ingr_prbs['accum_prbs_error_count']
        #     ))

        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}'.format(
            time.strftime("%Y%m%d%H%M%S"),
            ddm.case_temp,
            ddm.tx_power,
            ddm.rx_power,
            pre_fec_ber,
            post_fec_cwc,                        
            cha_egr['accum_bit_count'],
            cha_egr['accum_corrected_error_count'],            
            cha_egr['accum_uncorrected_codeword_count'],
            cha_egr_prbs['accum_prbs_bit_count'],
            cha_egr_prbs['accum_prbs_error_count'],            
            cha_ingr['accum_bit_count'],
            cha_ingr['accum_corrected_error_count'],
            cha_ingr['accum_uncorrected_codeword_count'],
            cha_ingr_prbs['accum_prbs_bit_count'],
            cha_ingr_prbs['accum_prbs_error_count'],
            ))

        log_file.write('{},{},{},{},{},{},{},{},{},{}\n'.format(
            chc_egr['accum_bit_count'],
            chc_egr['accum_corrected_error_count'],            
            chc_egr['accum_uncorrected_codeword_count'],
            chc_egr_prbs['accum_prbs_bit_count'],
            chc_egr_prbs['accum_prbs_error_count'],            
            chc_ingr['accum_bit_count'],
            chc_ingr['accum_corrected_error_count'],
            chc_ingr['accum_uncorrected_codeword_count'],
            chc_ingr_prbs['accum_prbs_bit_count'],
            chc_ingr_prbs['accum_prbs_error_count'],
            ))

        print(cha_egr['accum_bit_count'], cha_egr['accum_uncorrected_codeword_count'], cha_ingr['accum_bit_count'], cha_ingr['accum_uncorrected_codeword_count'])
        print('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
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
        log_file.flush()
        print(i)
        i+=1
        time.sleep(1)
