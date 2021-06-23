'''
python test_itla_case_temp -p COM3
'''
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
from chameleon.imc import IMC
from chameleon.canopus_enum import *

class cfp2Test(unittest.TestCase):
    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()

    def tearDown(self):
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))
        pass

    def test_main(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        b.enter_vendor_password()
        b.mdio_write_bit(0x9016, 10, 1) # close PM
        b.mdio_write_bit(0x9016, 12, 1) # close Polling

        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./' + log_name + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'laser_case_temp_ITLA',
            '\n'
        ]]))

        for i in range(50):
            _ = itla.read(0x58)
            _ = itla.read(0xB) & 0xffff
            laser_case_temp_api = itla.read(0xB) & 0xffff      
            laser_case_temp_api = ctypes.c_short(laser_case_temp_api).value / 100

            values = [
                time.strftime("%Y-%m-%d %H:%M:%S"),
                laser_case_temp_api,
                '\n'
            ]
            print(i, values)
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            time.sleep(1)

        log_file.close()
        b.enter_vendor_password()        
        b.mdio_write_bit(0x9016, 10, 0)
        b.mdio_write_bit(0x9016, 12, 0)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM3',
                        help='COM Port name of host EVB')
    arguments = parser.parse_args()

    b = Broker()
    b.port = arguments.port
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
    imc = IMC(b)
    cfg.load()
    if cfg.config['Common']['crc32_common'] == 0xffffffff:
        print('use old config table')
        cfg = ConfigurationOld(b)
        cfg.load()
    else:
        print('use new config table')

    unittest.main(argv=[''])
