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

class testLite(unittest.TestCase):
    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()

    def tearDown(self):
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))
        pass

    def func_to_16QAM_200GQPSK(self):
        b.MOD_LOPWR = 1
        time.sleep(1) 
        # switch 200G-16QAM       
        b.mdio_write(0x900b, 0x52d)
        b.mdio_write(0x9015, 22 << 10 | 22100 // 100)  
        b.mdio_write(0x9006, 0x0203)
        b.mdio_write(0x9005, 0x1)
        b.mdio_write(0x9000, 0x2)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertEqual(b.mdio_read(0x900b), 0x52d)
        self.assertEqual(b.mdio_read(0x9015), 22 << 10 | 22100 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x0203)
        self.assertEqual(b.mdio_read(0x9005), 0x1)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['line_modulation'], 8) # 16QAM
        self.assertEqual(stm['line_shaping'], 22)
        self.assertEqual(stm['bcd_mode'], 22100)
        self.assertEqual(stm['signal_type'][2], 2)
        self.assertEqual(stm['signal_type'][3], 2)
        b.MOD_LOPWR = 1
        self.assertNotEqual(b.wait_register(0xb016, 0x2, 180, 0.01), b.WAIT_REGISTER_TIMEOUT) 
        self.assertEqual(b.mdio_read(0x900b), 0x52d)
        self.assertEqual(b.mdio_read(0x9015), 22 << 10 | 22100 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x0203)
        self.assertEqual(b.mdio_read(0x9005), 0x1)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        print('switch to 200G-16QAM OK')       

        # switch 200G-QPSK
        b.mdio_write(0x900b, 0x42d)
        b.mdio_write(0x9015, 0 << 10 | 17000 // 100)  
        b.mdio_write(0x9006, 0x02)
        b.mdio_write(0x9005, 0x2)
        b.mdio_write(0x9000, 0x1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertEqual(b.mdio_read(0x900b), 0x42d)
        self.assertEqual(b.mdio_read(0x9015), 0 << 10 | 17000 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x02)
        self.assertEqual(b.mdio_read(0x9005), 0x2)
        self.assertEqual(b.mdio_read(0x9000), 0x1)
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['line_modulation'], 4) # QPSK
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['bcd_mode'], 17000)
        self.assertEqual(stm['signal_type'][0], 1)
        self.assertEqual(stm['signal_type'][2], 1)
        b.MOD_LOPWR = 1
        self.assertNotEqual(b.wait_register(0xb016, 0x2, 180, 0.01), b.WAIT_REGISTER_TIMEOUT) 
        self.assertEqual(b.mdio_read(0x900b), 0x42d)
        self.assertEqual(b.mdio_read(0x9015), 0 << 10 | 17000 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x02)
        self.assertEqual(b.mdio_read(0x9005), 0x2)
        self.assertEqual(b.mdio_read(0x9000), 0x1)
        print('switch to 200G-QPSK OK')       

    def func_check_default_mode(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)

        host_ball_map = ca.GetHostBallMap()
        print(host_ball_map)

        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('ch1=', ch1, 'ch2=', ch2)
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            sheet_name = '200G-QPSK'
            self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QPSK) # 4:LM_QPSK
        elif cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:
            sheet_name = '16QAM-PS'
            self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QAM16) # 8:LM_QAM16
        else:
            print('invalid dsp mode')
            self.assertTrue(False)
        print('sheet_name=', sheet_name)

        # check against config table
        self.assertEqual(stm['bcd_mode'], cfg.config[sheet_name]['bcd_mode'])
        self.assertEqual(stm['line_shaping'], cfg.config[sheet_name]['line_shaping'])
        self.assertEqual(stm['line_fec'], cfg.config[sheet_name]['line_fec'])
        self.assertEqual(stm['pilot_symbol_separation'], cfg.config[sheet_name]['pilot_symbol_separation'])
        self.assertEqual(stm['signal_type'][0], cfg.config[sheet_name]['signal_type_0'])
        self.assertEqual(stm['signal_type'][1], cfg.config[sheet_name]['signal_type_1'])
        self.assertEqual(stm['signal_type'][2], cfg.config[sheet_name]['signal_type_2'])
        self.assertEqual(stm['signal_type'][3], cfg.config[sheet_name]['signal_type_3'])
        if stm['signal_type'][0] == 1:
            self.assertEqual(stm['line_mapping'][0], 6)
        elif stm['signal_type'][0] == 2:
            self.assertEqual(stm['line_mapping'][0], 4)
        else:            
            self.assertEqual(stm['line_mapping'][0], cfg.config[sheet_name]['line_mapping_0'])

        if stm['signal_type'][1] == 1:
            self.assertEqual(stm['line_mapping'][1], 6)
        elif stm['signal_type'][1] == 2:
            self.assertEqual(stm['line_mapping'][1], 4)
        else:            
            self.assertEqual(stm['line_mapping'][1], cfg.config[sheet_name]['line_mapping_1'])

        if stm['signal_type'][2] == 1:
            self.assertEqual(stm['line_mapping'][2], 6)
        elif stm['signal_type'][2] == 2:
            self.assertEqual(stm['line_mapping'][2], 4)
        else:            
            self.assertEqual(stm['line_mapping'][2], cfg.config[sheet_name]['line_mapping_2'])

        if stm['signal_type'][3] == 1:
            self.assertEqual(stm['line_mapping'][3], 6)
        elif stm['signal_type'][3] == 2:
            self.assertEqual(stm['line_mapping'][3], 4)
        else:            
            self.assertEqual(stm['line_mapping'][3], cfg.config[sheet_name]['line_mapping_3'])

        self.assertEqual(stm['ltx_osr'], cfg.config[sheet_name]['ltx_osr'])
        self.assertEqual(stm['lrx_osr'], cfg.config[sheet_name]['lrx_osr'])
        self.assertEqual(stm['host_modulation'], cfg.config[sheet_name]['host_modulation'])
        self.assertEqual(stm['line_modulation'], cfg.config[sheet_name]['line_modulation'])

        # check against registers
        self.assertEqual(stm['host_modulation'], b.mdio_read(0x900B) >> 12 & 1)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)

        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        print(bin(b.mdio_read(0x90CF)))
        dual1 = host_ball_map['htx_mapping'][ch1]
        dual2 = host_ball_map['htx_mapping'][ch2]
        print('dual1=', dual1, 'dual2=', dual2)
        self.assertEqual(b.mdio_read(0x90CF), 0b11 << (2 * dual1) | 0b11 << (2 * dual2))

    def func_to_rand_mode(self):
        b.MOD_LOPWR = 1
        time.sleep(1)

        # prepare random STM parametes
        if cfg.config['Common']['dsp_version_id'] == 2:
            host_modulation = random.randint(0, 1) # PAM4 OR NRZ for S02 
        else:
            host_modulation = 0
        dsp_mode = random.randint(4, 5)
        if dsp_mode == 4: # QPSK
            print('to 200G-QPSK')
            line_shaping = 0
            bcd_mode = random.randint(160, 180)
            line_modulation = Line_Modulation.LM_QPSK
        elif dsp_mode == 5: # 16QAM
            print('to 200G-16QAM-PS')
            line_shaping = random.randint(21, 23)
            bcd_mode = random.randint(210, 230)
            line_modulation = Line_Modulation.LM_QAM16
        else:
            self.assertTrue(False)
        line_fec = Line_Fec.SDFEC_DC # 1
        pilot_symbol_separation = 20
        signal_type = random.randint(1, 5) # OTU4, FLEXO, 100GE
        print('signal_type=', signal_type)
        if signal_type == 1:
            line_mapping = 6
        elif signal_type == 2:
            line_mapping = 4
        elif signal_type == 3 or signal_type == 4 or signal_type == 5:
            line_mapping = Line_Mapping.GMP_4CP

        # change 2 channels
        ch1 = random.randint(0, 3)
        while True:
            ch2 = random.randint(0, 3)
            if ch2 != ch1:
                break
        b.mdio_write_bit(0x900B, 12, host_modulation)
        b.mdio_write_bitx(0x900B, 11, 8, dsp_mode)
        print('0x900B=', hex(b.mdio_read(0x900B)))
        b.mdio_write(0x9006, ch1 << 8 | ch2)
        print('0x9006=', hex(b.mdio_read(0x9006)))
        b.mdio_write(0x9014, line_fec << 8 | pilot_symbol_separation)
        print('0x9014=', hex(b.mdio_read(0x9014)))
        b.mdio_write(0x9015, line_shaping << 10 | bcd_mode) 
        print('0x9015=', hex(b.mdio_read(0x9015)))

        # change host ball map
        dual = np.array([0,1,2,3])
        np.random.shuffle(dual)
        print('dual=', dual)

        for i in range(4):            
            b.mdio_write_bitx(0x9020 + i, 11, 10, dual[i])
            b.mdio_write_bitx(0x9020 + i, 9, 8, dual[i])
            if i == ch1 or i == ch2:
                b.mdio_write_bitx(0x9020 + i, 7, 4, line_mapping)
                b.mdio_write_bitx(0x9020 + i, 3, 0, signal_type)
            else:
                b.mdio_write_bitx(0x9020 + i, 7, 4, 0)
                b.mdio_write_bitx(0x9020 + i, 3, 0, 0)
        for i in range(4):            
            print(hex(0x9020 + i), hex(b.mdio_read(0x9020 + i)))

        # Go!
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        host_ball_map = ca.GetHostBallMap()
        print(host_ball_map)
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()

        # check against var
        self.assertEqual(stm['line_modulation'], line_modulation)
        self.assertEqual(stm['host_modulation'], host_modulation)
        self.assertEqual(stm['line_fec'], line_fec)
        self.assertEqual(stm['pilot_symbol_separation'], pilot_symbol_separation)
        self.assertEqual(stm['bcd_mode'], bcd_mode * 100)
        self.assertEqual(stm['line_shaping'], line_shaping)
        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        # check against registers
        self.assertEqual(stm['host_modulation'], b.mdio_read(0x900B) >> 12 & 1)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)
        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        print(bin(b.mdio_read(0x90CF)))
        dual1 = host_ball_map['htx_mapping'][ch1]
        dual2 = host_ball_map['htx_mapping'][ch2]
        print('dual1=', dual1, 'dual2=', dual2)
        self.assertEqual(b.mdio_read(0x90CF), 0b11 << (2 * dual1) | 0b11 << (2 * dual2))

    def func_to_2x100GE(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900B, 0x42D) # PAM4 + QPSK
        b.mdio_write(0x9006, 0x2)
        b.mdio_write(0x9014, Line_Fec.SDFEC_DC << 8 | 20) # 0x114, line_fec=1, pilot_symbol_separation = 20
        b.mdio_write(0x9015, 0 << 10 | 170) # 0xAA, line_shaping=0, bcd_mode = 170 * 100
        b.mdio_write(0x9020,  Line_Mapping.GMP_4CP << 4 | Signal_Type.ST_100GEBJLR) # 0x75, Frame A -> dual 0
        b.mdio_write(0x9021, 0x500) # Frame B -> dual 1
        b.mdio_write(0x9022, 0xA << 8 | Line_Mapping.GMP_4CP << 4 | Signal_Type.ST_100GEBJLR) #0xA75, Frame C -> dual 2
        b.mdio_write(0x9023, 0xF00) # Frame C -> dual 3

        print('0x900B=', hex(b.mdio_read(0x900B)))
        print('0x9006=', hex(b.mdio_read(0x9006)))
        print('0x9014=', hex(b.mdio_read(0x9014)))
        print('0x9015=', hex(b.mdio_read(0x9015)))
        for i in range(4):            
            print(hex(0x9020 + i), hex(b.mdio_read(0x9020 + i)))

        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QPSK) # 4:LM_QPSK
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['signal_type'][ch1], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['signal_type'][ch2], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['line_mapping'][ch1], Line_Mapping.GMP_4CP)
        self.assertEqual(stm['line_mapping'][ch2], Line_Mapping.GMP_4CP)
        self.assertEqual(stm['bcd_mode'], 17000)
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['line_fec'], Line_Fec.SDFEC_DC)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        time.sleep(3)

    def test_main(self):
        self.func_check_default_mode()
        self.func_to_16QAM_200GQPSK()
        for cycle in range(3):
            print('cycle=', cycle)
            self.func_to_rand_mode()
        self.func_to_2x100GE()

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
