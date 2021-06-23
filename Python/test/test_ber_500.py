import unittest
import random
import secrets
import time
import struct
import sys
import os
sys.path.append('..')

from enum import Enum, auto
from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.ddm import DDM
from chameleon.ltc import LTC
from chameleon.common import dumpHex
from chameleon.itla import ITLA
from chameleon.canopus_api_old import CanopusApi

def power_cycle(sleepTime=1):
    print("Begin to module power cycle!")
    b.btn_set_cfpwroff(1)
    time.sleep(sleepTime)
    b.btn_set_cfpwroff(0)

def module_hardware_reset(sleepTime=1):
    print("Begin to module hardware reset!")
    b.pin_set('MRST', 0)
    time.sleep(sleepTime)
    b.pin_set('MRST', 1)

def wait_module_ready(timeout):
    epoch = time.time()
    i = 0
    while b.mdio_read(0xb016) != 0x20: # ready
        time.sleep(1)
        print('\rWait_module_ready, i={}, 9008={},9d7f={} ...'.format(i, bin(b.mdio_read(0x9008)), b.mdio_read(0x9d7f)), end='')
        if time.time() - epoch > timeout:
            print('module can not reach ready!')
            return False
        i += 1
    print('module reach ready')
    return time.time() - epoch

def wait_dsp_locked(dsp, timeout):
    epoch = time.time()
    i = 0
    while dsp.get_ism_status() != 0xff:
        time.sleep(1)
        print('\rWait_dsp_locked, i={}, 9007={} ...'.format(i, b.mdio_read(0x9007)), end='')
        if time.time() - epoch > timeout:
            print('dsp can not be locked!')
            return False
        i += 1
    print('dsp is locked')
    return time.time() - epoch

def bar(t):
    len = 50
    for i in range(len):
        print('\rProgess: {} {:d}%'.format("#" * i, int(i / len * 100)), end='')
        time.sleep(t/len)
    print("\r\n")

def set_prbs_big_loop(ch1, ch2, status):
    ca.SetOtuClientTestPatternGeneratorConfig(ch1, 1, 7, 0, status)
    ca.SetOtuClientTestPatternGeneratorConfig(ch2, 1, 7, 0, status)
    ca.SetOtuClientTestPatternCheckerConfig(ch1, 1, 7, status)
    ca.SetOtuClientTestPatternCheckerConfig(ch2, 1, 7, status)
    ca.SetOtuClientTestPatternCheckerConfig(ch1, 2, 7, status)
    ca.SetOtuClientTestPatternCheckerConfig(ch2, 2, 7, status)
    b.enter_vendor_password()
    b.mdio_write_bit(0x9016, 10, status) 


if __name__ == '__main__':
    try:
        b = Broker()
        b.port = 'COM3'
        b.baudrate = 2000000
        ltc = LTC(b)
        dsp = Canopus(b)
        ddm = DDM(b)
        itla = ITLA(b)
        ca = CanopusApi(dsp)
        print("Current port :{}".format(b.port))
        
        for cycle in range(2):
            print('cycle=', cycle)
            module_hardware_reset(1)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            wait_module_ready(200)
            wait_dsp_locked(dsp, 300)            
            
            ch1 = dsp.get_ch1_id()
            ch2 = dsp.get_ch2_id()
            print('dsp_use_channel:', ch1, ch2)
            set_prbs_big_loop(ch1, ch2, 1)
            
            log_name = os.path.splitext(os.path.basename(__file__))[0]
            log_file = open(('./logs/' + log_name + "-{}-{}.csv").format(cycle, time.strftime("%Y%m%d%H%M%S")), 'w')
            log_file.write(','.join([str(i) for i in [
                'Time',
                'network_bit_count',
                'network_corrected_error_count'
                'network uncorrected codeword count',
                'network BER',
                'client_bit_count',
                'client_corrected_error_count',
                'client uncorrected codeword count',
                'client BER',
				'egress_prbs_bit_count',
				'egress_prbs_bit_error_count',
				'ingress_prbs_bit_count',
				'ingress_prbs_bit_error_count',				
                'TX Power',
                'RX Power',
                'Case temp',
                'ITLA temp',
                'cfppwr',
                '\n'
            ]]))

            for index in range(30):
                ca.TriggerMonitors()
                time.sleep(1)
                ca.TriggerMonitors()

                cha_ingr = ca.GetErrorCorrectionStatistics(ch1, 1)
                chc_ingr = ca.GetErrorCorrectionStatistics(ch2, 1)
                cha_egr = ca.GetErrorCorrectionStatistics(ch1, 2)
                chc_egr = ca.GetErrorCorrectionStatistics(ch2, 2)
                cha_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 2)
                chc_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 2)
                cha_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 1)
                chc_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 1)

                network_bit_count = cha_ingr['accum_bit_count'] + chc_ingr['accum_bit_count']
                network_corrected_error_count = cha_ingr['accum_corrected_error_count'] + chc_ingr['accum_corrected_error_count']
                network_accum_uncorrected_codeword_count = cha_ingr['accum_uncorrected_codeword_count'] + chc_ingr['accum_uncorrected_codeword_count']
                if network_bit_count == 0:
                    network_ber = '---'
                else:
                    network_ber = network_corrected_error_count / network_bit_count

                client_bit_count = cha_egr['accum_bit_count'] + chc_egr['accum_bit_count']
                client_corrected_error_count = cha_egr['accum_corrected_error_count'] + chc_egr['accum_corrected_error_count']
                client_accum_uncorrected_codeword_count = cha_egr['accum_uncorrected_codeword_count'] + chc_egr['accum_uncorrected_codeword_count']
                if client_bit_count == 0:
                    client_ber = '---'
                else:
                    client_ber = client_corrected_error_count / client_bit_count

                egr_accum_prbs_bit_count = cha_egr_prbs['accum_prbs_bit_count'] + chc_egr_prbs['accum_prbs_bit_count']
                egr_accum_prbs_error_count = cha_egr_prbs['accum_prbs_error_count'] + chc_egr_prbs['accum_prbs_error_count']
                ingr_accum_prbs_bit_count = cha_ingr_prbs['accum_prbs_bit_count'] + chc_ingr_prbs['accum_prbs_bit_count']
                ingr_accum_prbs_error_count = cha_ingr_prbs['accum_prbs_error_count'] + chc_ingr_prbs['accum_prbs_error_count']

                values = [
                    time.strftime("%Y-%m-%d %H:%M:%S"),
                    network_bit_count,
                    network_corrected_error_count,
                    network_accum_uncorrected_codeword_count,
                    network_ber,
                    client_bit_count,
                    client_corrected_error_count,
                    client_accum_uncorrected_codeword_count,
                    client_ber,
                    egr_accum_prbs_bit_count,
                    egr_accum_prbs_error_count,
                    ingr_accum_prbs_bit_count,
                    ingr_accum_prbs_error_count,
                    ddm.tx_power,
                    ddm.rx_power,
                    ddm.case_temp,
                    itla.temperature,
                    b.cfppwr,
                    '\n'
                ]
                log_file.write(','.join([str(i) for i in values]))
                log_file.flush()
                print('index=', index, values)

        log_file.close()

    except Exception as e:
        print(e)

    except (KeyboardInterrupt):
        print("KeyboardInterrupt, exit. Bye!")
