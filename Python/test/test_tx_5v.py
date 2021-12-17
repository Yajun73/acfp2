# coding=utf8
import os
import time
import sys
import matplotlib.pyplot as plt
from math import *
from collections import deque
import numpy as np
import random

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
from chameleon.aout2 import Aout2
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.canopus_api import CanopusApi
from chameleon.canopus import Canopus
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.version import Version
from chameleon.imc import IMC
from chameleon.config import Config
from chameleon.configuration import Configuration
from chameleon.nvr import NVR
from chameleon.canopus_enum import *
from chameleon.i2c1 import I2C1
from chameleon.ltc import LTC
from chameleon.eventlog import EventLog
SER_PORT = 'COM22'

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
log=Log(b)
imc=IMC(b)
apc = APC(b)
result_tuning = {}


def test_5v_tx(log_en=True):
    test_dir = None
    log_file = None
    if log_en:
        run_ver = Version(b)
        test_dir = "./Test_Records/aCFP2-PCBA_TX_5V_test/record_FW({})".format(
            hex(run_ver.val['active']))
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)

    en_ps = DPin(b, 'EN_PS')
    en_5v_tx = DPin(b, 'EN_5V_TX')
    mcu_3v3 = Ain(b, 'MCU_3V3_ADC')
    in_3v3 = Ain(b, 'IN_3V3_ADC')
    tx_5v_adc = Ain(b, 'TX_5V_ADC')
    if log_en:
        log_file = open(
            os.path.join(test_dir, "record-{}.csv".format(time.strftime("%Y-%m-%d-%H-%M-%S"))),
            'w')
        log_file.write('cycle,'
                       'MCU_3V3_ADC,'
                       'IN_3V3_ADC,'
                       'TX_5V_ADC,'
                       '\n')
    cycle = 0
    b.MOD_LOPWR = 1
    time.sleep(1)
    while True:
        b.MOD_RSTn = 0
        time.sleep(1)
        b.MOD_RSTn = 1
        # b.MOD_LOPWR = 1
        cycle += 1
        en_5v_tx.state = 1
        time.sleep(0.2)
        en_ps.state = 1
        for i in range(10):
            print('cycle:{:d}\tmcu_3v3:{:.3f}\tin_3v3:{:.3f}\ttx_5v_adc:{:.3f}'.format(
                cycle,
                mcu_3v3.aval,
                in_3v3.aval,
                tx_5v_adc.aval, ))
            if log_en:
                log_file.write('{:d},{:f},{:f},{:f}\n'.format(
                    cycle,
                    mcu_3v3.aval,
                    in_3v3.aval,
                    tx_5v_adc.aval, ))
                log_file.flush()
            time.sleep(1)

    log_file.close()


if __name__ == '__main__':
    test_5v_tx()
    sys.exit(0)
