import sys
sys.path.append('..')
import unittest
import random
import numpy as np
import secrets
import time
import struct
import ctypes
import argparse
from chameleon.configuration import Configuration
from chameleon.configurationOld import ConfigurationOld
from chameleon.config import Config
from chameleon.broker import Broker
from chameleon.common import dumpHex
from chameleon.crc32 import CRC32
from chameleon.upgrade import Upgrade
from chameleon.crc32 import DEFAULT_CRC32_INIT_VALUE
from chameleon.canopus import Canopus
from chameleon.flash import Flash

b = Broker()
b.port = 'COM25'
cfg = Configuration(b)
cfg.loadCommon()
if cfg.config['crc32_common'] == 0xffffffff:
    print('old config table')        
    oldcfg = ConfigurationOld(b)
    oldcfg.load()    
    # oldcfg.config['line_shaping'] = 22
    # oldcfg.config['line_modulation'] = 8
    # oldcfg.config['bcd_mode'] = 22100
    # oldcfg.config['dsp_mode'] = Canopus.DSP_MODE_16QAM_PS  # DSP_MODE_200G_QPSK
    oldcfg.config['line_shaping'] = 0
    oldcfg.config['line_modulation'] = 4
    oldcfg.config['bcd_mode'] = 17000
    oldcfg.config['dsp_mode'] = Canopus.DSP_MODE_200G_QPSK
    oldcfg.save()    
else:
    print('new config table')
    # cfg.config['dsp_mode'] = Canopus.DSP_MODE_16QAM_PS  # DSP_MODE_200G_QPSK
    cfg.config['dsp_mode'] = Canopus.DSP_MODE_200G_QPSK
    cfg.saveCommon()

print('save OK')    


