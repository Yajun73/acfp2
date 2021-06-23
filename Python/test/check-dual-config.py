'''
python check-dual-config -p COM3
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
	print('old single config table')
	cfg = ConfigurationOld(b)
	cfg.load()
else:
	print('new dual config table')

