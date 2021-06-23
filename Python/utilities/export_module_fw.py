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

def export_module_fw():
    print('export slave FW code')
    with open('../tmp/{}-slave-image-B.bin'.format(nvr.SN), 'wb') as f:
        for i in range(0, 0x200): # 0x1e0, 0x200
            print(hex(i))
            arr = imc.mem_read(0x20000 + i * 0x100, 0x100 // 2)
            f.write(arr)     

    # with open('../tmp/{}-slave-image-A.bin'.format(nvr.SN), 'wb') as f:
    #     for i in range(0, 0x200): # 0x1e0 (120k,includeing code+key1+key2), 0x200
    #         print(hex(i))
    #         arr = imc.mem_read(i * 0x100, 0x100 // 2)
    #         f.write(arr)     

    print('export main FW code')
    with open('../tmp/{}-main-image-B.bin'.format(nvr.SN), 'wb') as f:
        for i in range(0, 0x200): # 0x1e0, 0x200
            print(hex(i))
            arr = flash.mem_read(0x20000 + i * 0x100, 0x100 // 2)
            f.write(arr)     

    # with open('../tmp/{}-main-image-A.bin'.format(nvr.SN), 'wb') as f:
    #     for i in range(0, 0x200): # 0x1e0 (120k,includeing code+key1+key2), 0x200
    #         print(hex(i))
    #         arr = flash.mem_read(i * 0x100, 0x100 // 2)
    #         f.write(arr)     


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Export MCU Firmware From Module')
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
    export_module_fw()
