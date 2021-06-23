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
# from chameleon.nvr import NVR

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

    def test_modify_config(self):
        cfg.loadAll()
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            print('current is 200G_QPSK')
        elif cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:
            print('current is 16QAM_PS')
        else:
            print('invalid dsp_mode!')
            sys.exit(0)

        print('200G-QPSK old line_fec', cfg.config['200G-QPSK']['line_fec'])
        print('200G-QPSK old avs_ratio', cfg.config['200G-QPSK']['avs_ratio'])
        print('200G-QPSK old bcd_mode', cfg.config['200G-QPSK']['bcd_mode'])
        self.assertEqual(cfg.config['200G-QPSK']['line_shaping'], 0)
        cfg.config['200G-QPSK']['line_fec'] = 1
        cfg.config['200G-QPSK']['avs_ratio'] = 60
        cfg.config['200G-QPSK']['bcd_mode'] = 8000

        print('16QAM-PS old line_fec', cfg.config['16QAM-PS']['line_fec'])
        print('16QAM-PS old avs_ratio', cfg.config['16QAM-PS']['avs_ratio'])
        print('16QAM-PS old bcd_mode', cfg.config['16QAM-PS']['bcd_mode'])
        self.assertEqual(cfg.config['16QAM-PS']['line_shaping'], 22)

        cfg.config['16QAM-PS']['line_fec'] = 1
        cfg.config['16QAM-PS']['avs_ratio'] = 60
        cfg.config['16QAM-PS']['bcd_mode'] = 8000
        cfg.saveAll()

        power_cycle(1)
        time.sleep(1)
        cfg.loadAll()

        self.assertEqual(cfg.config['200G-QPSK']['line_fec'], 1)
        self.assertEqual(cfg.config['200G-QPSK']['avs_ratio'], 60)
        self.assertEqual(cfg.config['200G-QPSK']['bcd_mode'], 8000)
        self.assertEqual(cfg.config['16QAM-PS']['line_fec'], 1)
        self.assertEqual(cfg.config['16QAM-PS']['avs_ratio'], 60)
        self.assertEqual(cfg.config['16QAM-PS']['bcd_mode'], 8000)

        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        check_module_ready()
        stm = ca.GetTransceiverMode()
        print(stm)
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            self.assertEqual(stm['line_modulation'], 4)
            self.assertEqual(stm['line_fec'], 1)
            self.assertEqual(stm['bcd_mode'], 8000)
        else:
            self.assertEqual(stm['line_modulation'], 8)
            self.assertEqual(stm['line_fec'], 1)
            self.assertEqual(stm['bcd_mode'], 8000)
        
        # b.MOD_LOPWR = 1
        return


def is_Ready_MSA():
    return b.mdio_read(0xB016) == 0x20


def is_TxOff_MSA():
    return b.mdio_read(0xB016) == 1 << 3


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
    while b.mdio_read(0xb016) != 0x20:  # ready
        time.sleep(1)
        print('\rWait_module_ready, i={}, 9008={},9d7f={} ...'.format(
            i, bin(b.mdio_read(0x9008)), b.mdio_read(0x9d7f)), end='')
        if time.time() - epoch > timeout:
            print('module can not reach ready!')
            return False
        i += 1
    print('module reach ready')
    return time.time() - epoch


def wait_9008_ready(timeout=90):
    epoch = time.time()
    i = 0
    while (b.mdio_read(0x9008) >> 3 & 0x7) != 0x7:
        time.sleep(1)
        print('\rwait_9008_ready, i={}, 9008={} ...'.format(
            i, bin(b.mdio_read(0x9008))), end='')
        if time.time() - epoch > timeout:
            print('\n9008 can not reach ready in {}s'.format(timeout))
            return False
        i += 1
    print('\n9008 reach ready')
    return time.time() - epoch


def wait_txpower_steady(timeout=6):
    epoch = time.time()
    while (True):
        if (abs(ddm.tx_power - ddm.tx_power_target)) <= 0.3:
            return time.time() - epoch
        if time.time() - epoch > timeout:
            print('wait_txpower_steady timeout!')
            return False
        time.sleep(0.01)


def wait_dsp_locked(dsp, timeout=300):
    epoch = time.time()
    i = 0
    while dsp.get_ism_status() != 0xff:
        time.sleep(1)
        print('\rWait_dsp_locked, i={}, 9007={} ...'.format(
            i, b.mdio_read(0x9007)), end='')
        if time.time() - epoch > timeout:
            print('dsp can not be locked!')
            return False
        i += 1
    print('dsp is locked')
    return time.time() - epoch


def wait_module_txoff(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x8:  # txoff
        time.sleep(1)
        print('wait txoff')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch


def wait_module_lopwr(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x2:  # ready
        time.sleep(1)
        print('wait module lopwr...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch


def wait_mdio_write_ready(timeout=60):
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
        print('\rwait_abc_locked, i={}, 9008={} ...'.format(
            i, bin(b.mdio_read(0x9008))), end='')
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
    b.mdio_write(0xb001, Flash.VENDOR_NVR_PASSWORD_VALUE &
                 0xffff)  # enter vendor password
    while not b.mdio_write_is_ready():
        pass


def clear_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x0000)  # enter wrong password to clear password
    while not b.mdio_write_is_ready():
        pass


def uint64_little_endian(start_addr):
    return (b.mdio_read(start_addr + 3) << 48) | (b.mdio_read(start_addr + 2) << 32) | (b.mdio_read(start_addr + 1) << 16) | b.mdio_read(start_addr)


def set_prbs_big_loop_one_channel(ch, status):
    ca.SetOtuClientTestPatternGeneratorConfig(
        ch, 1, 7, 0, status)  # host ingress generator
    ca.SetOtuClientTestPatternCheckerConfig(
        ch, 2, 7, status)  # host egress checker
    ca.SetOtuClientTestPatternCheckerConfig(
        ch, 1, 7, status)  # network ingress checker


def set_prbs_big_loop(ch1, ch2, status):
    for ch in [ch1, ch2]:
        set_prbs_big_loop_one_channel(ch, status)
    b.enter_vendor_password()        
    b.mdio_write_bit(0x9016, 10, status)


def bar(t):
    len = 50
    for i in range(len):
        print('\rProgess: {} {:d}%'.format(
            "#" * i, int(i / len * 100)), end='')
        time.sleep(t/len)
    print("\r\n")


def get_mdio_read_timing(count=1):
    epoch = time.time()
    for i in range(0, count):
        b.mdio_read(0xb016)
    return (time.time() - epoch) / count  # about 10ms


if __name__ == '__main__':
    import configparser
    cf = configparser.ConfigParser()
    if os.path.exists("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read(
            "C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read(
            "D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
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
    # nvr = NVR(b)
    cfg.load()
    if cfg.config['Common']['crc32_common'] == 0xffffffff:
        print('use old config table')
        cfg = ConfigurationOld(b)
        cfg.load()
    else:
        print('use new config table')
    unittest.main()
