import argparse
import ctypes
import struct
import time
import secrets
import numpy as np
import random
import unittest
import sys
import os
import copy
import json
sys.path.append('..')

from chameleon.upgrade import Upgrade
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_file, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.common import dumpHex
from chameleon.log import Log
from chameleon.itla import ITLA
from chameleon.ltc import LTC
from chameleon.apc import APC
from chameleon.ddm import DDM
from chameleon.cdm import CDM
from chameleon.abc import ABC
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.canopus_api_old import CanopusApi
from chameleon.canopus import Canopus
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.config import Config
from chameleon.configurationOld import ConfigurationOld
from chameleon.configuration import Configuration
from chameleon.nvr import NVR
# from pyinst import *
# import pyvisa as visa

class cfpTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass

    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()
        b.mdio_write_set_ready()
        # check_module_ready()

    def tearDown(self):
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))
        pass

    def test_save_nvr(self):
        # nvr.erase()
        # flash.read(0x307000, 0x300)
        nvr.load()
        oldNvr = copy.deepcopy(nvr)
        nvr.show()

        print('prepare to modify NVR')
        nvr.data[0xa8] = 0x12
        nvr.data[0xa9] = 0x5C
        nvr.data[0xaa] = 0xF
        nvr.data[0xab] = 0xA0
        nvr.data[0xac] = 0x1
        nvr.data[0xad] = 0xF4
        nvr.data[0xae] = 0x0
        nvr.data[0xaf] = 0xC8
        self.assertEqual(nvr.save(), True)
        print('NVR changed and saved ...\n\n')

        power_cycle(1)
        time.sleep(1)
        # flash.read(0x307000, 0x300)
        nvr.load()
        nvr.show()        
        for k, v in enumerate(list(nvr.data)):
            if k in [0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf]:                
                # self.assertNotEqual(oldNvr.data[k], nvr.data[k])
                pass
            elif k in [0x7f, 0xff, 0x180, 0x1ff]:
                pass
            else:
                if oldNvr.data[k] != nvr.data[k]:
                    print(k, oldNvr.data[k], nvr.data[k])
                self.assertEqual(oldNvr.data[k], nvr.data[k])
        # self.assertNotEqual(oldNvr.crcInfo['crcAccum'], nvr.crcInfo['crcAccum'])   

        self.assertEqual(b.mdio_read_nvr_uint16(0x80a8), 4700)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80aa), 4000)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80ac), 500)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80ae), 200)
        print('NVR checked OK ...\n\n')


# Function list
def is_Ready_MSA():
    return b.mdio_read(0xB016) == 0x20


def is_TxOff_MSA():
    return b.mdio_read(0xB016) == 1 << 3


def trap_into_fault(timeout = 30, reason = 0):
    if reason == 0:
        b.mdio_write_bit(0x900A, 3, 1)
    elif reason == 1:
        # b.voltage = 3.595
        b.voltage = 3.56
    else:
        print('invalid reason trap_into_fault')
        return False
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x40:  # fault
        print('b016=', hex(b.mdio_read(0xb016)))
        if time.time() - epoch > timeout:
            return False
        time.sleep(1)
    return True


def check_module_ready(op="power_cycle"):
    if b.mdio_read(0xb016) == 2:
        b.MOD_LOPWR = 0
        b.TX_DIS = 0

    begval = time.time()
    sflag = False
    for ii in range(600):
        if b.mdio_read(0xB016) == 0x20:
            sflag = True
            endval = time.time()
            print("Module enter Ready")
            break
        else:
            time.sleep(1)
            print('Power-On Waiting Times:', ii)
            print('current status:', b.mdio_read(0xB016))

    if not sflag:
        raise ValueError("can't enter ready")
    else:
        runval = int(endval - begval)
        print("The timing from %s to module ready is: " % op, runval)
        return runval


def check_module_ready_nowait(op="power_cycle"):
    epoch = time.time()
    while(True):
        if b.mdio_read(0xB016) == 0x20:
            break
        if time.time() - epoch > 600:
            raise ValueError("can't enter ready")
    runval = int(time.time() - epoch)
    print("The timing from %s to module ready is: " % op, runval)

def wait_dsp_ready(dsp, timeout):
    start = time.time()
    i = 0
    while b.mdio_read(0x9d7f) != 9:
        time.sleep(1)
        print('wait dsp ready...', i)
        i += 1
        if time.time() - start > timeout:
            return False
    return True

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

def wait_9008_ready(timeout = 90):
    epoch = time.time()
    i = 0
    while (b.mdio_read(0x9008) >> 3 & 0x7) != 0x7:
        time.sleep(1)
        print('\rwait_9008_ready, i={}, 9008={} ...'.format(i, bin(b.mdio_read(0x9008))), end='')
        if time.time() - epoch > timeout:
            print('\n9008 can not reach ready in {}s'.format(timeout))
            return False
        i += 1
    print('\n9008 reach ready')
    return time.time() - epoch

def wait_txpower_steady(timeout = 6):
    epoch = time.time()
    while (True):
        if (abs(ddm.tx_power - ddm.tx_power_target)) <= 0.3:
            return time.time() - epoch
        if time.time() - epoch > timeout:
            print('wait_txpower_steady timeout!')
            return False
        time.sleep(0.01)

def wait_dsp_locked(dsp, timeout = 300):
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

def wait_module_txoff(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x8: # txoff
        time.sleep(1)
        print('wait txoff')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_module_lopwr(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x2: # ready
        time.sleep(1)
        print('wait module lopwr...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_mdio_write_ready(timeout = 60):
    epoch = time.time()
    while not b.mdio_write_is_ready():
        time.sleep(1)
        print('wait_mdio_write_ready...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_abc_locked(abc, timeout):
    epoch = time.time()
    i = 0
    while abc.stage_get_all() != 0x3f:
        time.sleep(1)
        print('\rwait_abc_locked, i={}, 9008={} ...'.format(i, bin(b.mdio_read(0x9008))), end='')
        if time.time() - epoch > timeout:
            print('wait_abc_locked can not be locked in {}s'.format(timeout))
            return False
        i += 1
    return time.time() - epoch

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


def module_tx_disable(sleepTime=2):
    print("Begin to module tx disable and enable!")
    b.pin_set('TXD', 1)
    time.sleep(sleepTime)
    b.pin_set('TXD', 0)


def module_low_power(sleepTime=2):
    print("Begin to module low power assert and deassert!")
    b.pin_set('LPW', 1)
    time.sleep(sleepTime)
    b.pin_set('LPW', 0)


def from_lopwr_to_ready():
    b.pin_set('LPW', 1)
    time.sleep(3)
    print('b016=', hex(b.mdio_read(0xb016)))
    b.pin_set('LPW', 0)
    b.pin_set('TXD', 0)


def from_txoff_to_ready():
    b.pin_set('TXD', 1)
    time.sleep(3)
    print('b016=', hex(b.mdio_read(0xb016)))
    b.pin_set('TXD', 0)


def enter_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x1100)  # enter user password
    while not b.mdio_write_is_ready():
        pass

def enter_vendor_password():
    b.mdio_write(0xb000, Flash.VENDOR_NVR_PASSWORD_VALUE >> 16)
    b.mdio_write(0xb001, Flash.VENDOR_NVR_PASSWORD_VALUE & 0xffff) # enter vendor password
    while not b.mdio_write_is_ready():
        pass

def clear_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x0000)  # enter wrong password to clear password
    while not b.mdio_write_is_ready():
        pass


def switchWM():
    wait_dsp_locked(dsp)
    print(b.mdio_read(0xb400))
    print("Begin to switch wavelength")
    val = random.randint(41429, 41729)
    val = int(hex(val), 16)
    b.mdio_write(0xb400, val)
    print(b.mdio_read(0xb400))
    time.sleep(15)
    wait_dsp_locked(dsp)

def uint64_little_endian(start_addr):
    return (b.mdio_read(start_addr + 3) << 48) | (b.mdio_read(start_addr + 2) << 32) | (b.mdio_read(start_addr + 1) << 16) | b.mdio_read(start_addr)

def est_voa_off_on():
    n7752A = ModelN7752A('GPIB0::20::INSTR', 1)
    # print (n7752A.get_frequency())
    # print (n7752A.is_enabled())
    print("begin to off/on voa and check ber")
    n7752A.enable(False)
    time.sleep(5)
    n7752A.enable(True)
    time.sleep(5)
    wait_dsp_locked(dsp)

def ber():
    for cycle in range(2):
        print('cycle=', cycle)
        # power_cycle(1)
        module_hardware_reset(1)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        wait_module_ready(200)
        
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)
        set_prbs_big_loop(ch1, ch2, 1)
        
        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + log_name + "-{}-{}.csv").format(cycle, time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'network BER',
            'network uncorrected codeword count',
            'client BER',
            'TX Power',
            'RX Power',
            'Case temp',
            'ITLA temp'
            'cfppwr'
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
            client_bit_count = cha_egr['accum_bit_count'] + chc_egr['accum_bit_count']
            client_corrected_error_count = cha_egr['accum_corrected_error_count'] + chc_egr['accum_corrected_error_count']
            client_accum_uncorrected_codeword_count = cha_egr['accum_uncorrected_codeword_count'] + chc_egr['accum_uncorrected_codeword_count']

            if network_bit_count == 0:
                network_ber = '---'
            else:
                network_ber = network_corrected_error_count / network_bit_count

            if client_bit_count == 0:
                client_ber = '---'
            else:
                client_ber = client_corrected_error_count / client_bit_count

            values = [
                time.strftime("%Y-%m-%d %H:%M:%S"),
                network_ber,
                network_accum_uncorrected_codeword_count,
                client_ber,
                ddm.tx_power,
                ddm.rx_power,
                ddm.case_temp,
                itla.temperature,
                b.cfppwr,
                '\n'
            ]
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            print('index=', index, values, client_bit_count, client_corrected_error_count, client_accum_uncorrected_codeword_count)

    log_file.close()

def zr_ber():
    print("Begin to test 400zr ber: ")
    dsp.SetPcsTestPatternGeneratorConfig(4, 1, 1, 1)
    dsp.SetPcsTestPatternCheckerConfig(4, 2, 1, 1)

    dsp.SetCoreCfecTestPatternGeneratorConfig(6, 1)
    dsp.SetCoreCfecTestPatternCheckerConfig(6, 1)

    log_file = open(
        "chameleon-400zr-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, Bit_count, Error_count, "
                   "Resync_count, Accum_fas_bit_count, "
                   "accum_fas_error_count\n")
    i = 0
    for i in range(21):
        dsp.TriggerMonitors()
        rsp = dsp.get_PcsTestPatternCheckerStatistics(4, 2)
        lineside = dsp.get_CoreCfecTestPatternCheckerCounters()
        FAW = dsp.get_FawErrorStatistics()
        log_file.write('{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
            lineside['bit_count'],
            lineside['error_count'],
            lineside['resync_count'],
            FAW['accum_fas_bit_count'],
            FAW['accum_fas_error_count']))
        print(i, lineside['bit_count'], lineside['error_count'], lineside['resync_count'], FAW['accum_fas_bit_count'],
              FAW['accum_fas_error_count'], FAW['accum_fas_error_count'] / FAW['accum_fas_bit_count'])
        i += 1
        # time.sleep(1)


def set_prbs_big_loop_one_channel(ch, status):
    ca.SetOtuClientTestPatternGeneratorConfig(ch, 1, 7, 0, status) # host ingress generator
    ca.SetOtuClientTestPatternCheckerConfig(ch, 2, 7, status) # host egress checker
    ca.SetOtuClientTestPatternCheckerConfig(ch, 1, 7, status) # network ingress checker

def set_prbs_big_loop(ch1, ch2, status):
    for ch in [ch1, ch2]:
        set_prbs_big_loop_one_channel(ch, status)
    b.enter_vendor_password()
    b.mdio_write_bit(0x9016, 10, status) 

def bar(t):
    len = 50
    for i in range(len):
        print('\rProgess: {} {:d}%'.format("#" * i, int(i / len * 100)), end='')
        time.sleep(t/len)
    print("\r\n")

def get_mdio_read_timing(count = 1):
    epoch = time.time()
    for i in range(0, count):
        b.mdio_read(0xb016)
    return (time.time() - epoch) / count # about 10ms

if __name__ == '__main__':
    import configparser
    cf = configparser.ConfigParser()
    if os.path.exists("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("../Webview/python/settings.ini"):
        cf.read("../Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    else:
        SER_PORT = 'COM25'

    b = Broker()
    b.port = SER_PORT
    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    abc = ABC(b)
    itla = ITLA(b)
    ltc = LTC(b)
    cdm = CDM(b)
    ddm = DDM(b)
    apc = APC(b)
    log = Log(b)
    flash = Flash(b)
    config = Config(b)
    cfg = Configuration(b)
    nvr = NVR(b)
    cfg.load()
    if cfg.config['Common']['crc32_common'] == 0xffffffff:
        print('use old config table')
        cfg = ConfigurationOld(b)
        cfg.load()
    else:
        print('use new config table')
    unittest.main()
