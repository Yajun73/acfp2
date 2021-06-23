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

PORTAL = 'COM20'

if __name__ == '__main__':
    b = Broker()
    b.port = PORTAL
    dsp = Canopus(b)
    abc = ABC(b)
    cdmt = Ain(b,'MOD_THERM_ADC')
    caset = Ain(b,'CASE_THM_ADC')
    pcbt = Ain(b, 'PCB_TEMP_ADC')
    tec_dac = Aout(b,'UMOD_TEMP_DAC')
    pho_xi_dac = Aout(b,'PH_XI_DAC')
    pho_xq_dac = Aout(b,'PH_XQ_DAC')
    pho_xp_dac = Aout(b,'PH_XP_DAC')
    pho_yi_dac = Aout(b,'PH_YI_DAC')
    pho_yq_dac = Aout(b,'PH_YQ_DAC')
    pho_yp_dac = Aout(b,'PH_YP_DAC')

    

    log_file = open("Chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    # log_file.write('Time, CHA BITs, CHA ERRORs,CHC BITs,CHC ERRORs, CHA Post, CHC Post, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')
    log_file.write('Time, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')

    i = 0
    while True:
        # cha = dsp.get_error_correction_statistics(0, 1)
        # chc = dsp.get_error_correction_statistics(2, 1)

        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
            # cha['accum_bit_count'],
            # cha['accum_corrected_error_count'],
            # chc['accum_bit_count'],
            # chc['accum_corrected_error_count'],
            # cha['accum_uncorrected_codeword_count'],
            # chc['accum_uncorrected_codeword_count'],
            cdmt.aval,
            caset.aval,
            pcbt.aval,
            tec_dac.aval,
            pho_xi_dac.aval,
            pho_xq_dac.aval,
            pho_xp_dac.aval,
            pho_yi_dac.aval,
            pho_yq_dac.aval,
            pho_yp_dac.aval,
            abc.curr_demod(1),
            abc.curr_demod(2),
            abc.curr_demod(0),
            abc.curr_demod(4),
            abc.curr_demod(5),
            abc.curr_demod(3)))
        
        print(i)
        i+=1
        # print(abc.curr_demod(1))
        # time.sleep(1)
    
