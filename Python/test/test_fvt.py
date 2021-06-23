import sys
sys.path.append('..')

import unittest
import time
import random
import struct
import ctypes
import math
# import matplotlib as mpl
# import matplotlib.pyplot as plt
# import numpy as np

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api_old import CanopusApi

class TestFVT(unittest.TestCase): 
    def setUp(self):
        '''
        Setup test environment for each test
        '''

        self.b = Broker()
        self.b.port = 'COM9'
        self.dsp = CanopusApi(Canopus(self.b))
        # self.b.TX_DIS = 1
        # self.b.MOD_LOPWR = 1
        # self.b.MOD_RSTn = 0
        # time.sleep(2)
        # self.b.MOD_RSTn = 1

        pass

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    ## private functions
    def line_ber(self):
        v2 = self.b.mdio_read(0x9070)
        v1 = self.b.mdio_read(0x9071)
        bs = bytearray()
        bs.extend(struct.pack('<H', v1))
        bs.extend(struct.pack('<H', v2))
        return struct.unpack('<f', bs)[0]

    def test_FVT0102001(self):
        '''
        Laser power stable check at ready state after setting power and channel at LOW-POWER state.
        '''
        pass

    def test_FVT0102004(self):
        '''
        LOW-POWER pin at any power check.
        '''
        pass

    def test_FVT0102005(self):
        '''
        Soft Module Low Power disable at any power check.
        '''
        pass

    def test_FVT0102007(self):
        '''
        Laser power stable check at ready state after setting power and channel at TX-DIS state.
        '''
        pass

    def test_FVT0103003(self):
        '''
        Soft Module Low Power assert/de-assert time check.
        '''
        pass

    def test_FVT0103012(self):
        '''
        MOD_FAULT assert time check.
        '''
        pass

    def test_FVT0301002(self):
        '''
        Wavelength stable as RX channel changing check.
        '''
        pass

    def test_FVT0301003(self):
        '''
        Random channel switching and power setting check.
        '''
        pass

    def test_FVT0401001(self):
        '''
        RO Registers Check
        '''
        register_addresses = [0xB340, 0xB390, 0xB450, 0xB460, 0xB470, 0xB480, 0xBE00]
        for addr in register_addresses:
            original_value = self.b.mdio_read(addr)
            write_value = 0xa55a
            self.b.mdio_write(addr, write_value)
            self.assertNotEqual(write_value, self.b.mdio_read(addr), hex(addr))
        pass

    def test_FVT0401002(self):
        '''
        SC Registers Check
        B00Bh.11: PM tick sync
        '''
        self.b.mdio_write_bit(0xB00B, 11, 1)
        while not 0x8000 & self.b.mdio_read(0xb050):
            pass
        self.assertFalse((1 << 11) & self.b.mdio_read(0xB00B))
        pass

    def test_FVT0403005(self):
        '''
        Performance Monitor Tick Synchronization(0xb00b:11) check
        '''
        print(self.line_ber())
        pass

    def test_FVT0403006(self):
        '''
        Error Command(ErrorAddress[0xb00c],ErrorData[0xb00d],ErrorDataMask[0xb00e],CommandErrorStatus[0xb00f]) check	
        '''
        pass

    def test_FVT0405001(self):
        '''
        High-Power-down(State[0xb016],Latch[0xb022],Enable[0xb028]):8 check	
        '''
        pass

    def test_FVT0405003(self):
        '''
        Fault(State[0xb016],Latch[0xb022],Enable[0xb028]):6 check	
        '''
        pass

    def test_FVT0405004(self):
        '''
        Ready(State[0xb016],Latch[0xb022],Enable[0xb028]):5 check	
        '''
        pass

    def test_FVT0405006(self):
        '''
        TX-Off(State[0xb016],Latch[0xb022],Enable[0xb028]):3 check	
        '''
        pass

    def test_FVT0405007(self):
        '''
        High-Power-up(State[0xb016],Latch[0xb022],Enable[0xb028]):2 check	
        '''
        pass

    def test_FVT0406001(self):
        '''
        Module Ready for MDIO Write(State[0xb050], Latch[0xb054],Enable[0xb057]):15 check	
        '''
        pass

    def test_FVT0406002(self):
        '''
        Command Error(State[0xb050], Latch[0xb054],Enable[0xb057]):14 check	
        '''
        pass

    def test_FVT0407003(self):
        '''
        TX Output Power(0xb410) check
        '''
        pass

    def test_FVT0407009(self):
        '''
        RX Frequency (0xb470, 0xb480) check
        '''
        pass

    def test_FVT0601001(self):
        '''
        PRG_CNTL1 Pin check
        '''
        pass

    def test_FVT0601002(self):
        '''
        PRG_CNTL2 Pin check
        '''
        pass

    def test_FVT0601003(self):
        '''
        PRG_CNTL3 Pin check
        '''
        pass

    def test_FVT0701003(self):
        '''
        PRG_ALRM1(0xB00A) = 1, source select function check
        '''
        self.assertTrue(self.b.mdio_read(0xb01d) & (1 << 1)) # HIPWR_ON
        self.assertTrue(self.b.PRG_ALRM1)
        self.b.mdio_write(0xb00a, 0)
        time.sleep(0.1)
        self.assertFalse(self.b.PRG_ALRM1)
        self.b.mdio_write(0xb00a, 1)
        time.sleep(0.1)
        self.assertTrue(self.b.PRG_ALRM1)
        pass

    def test_FVT0701004(self):
        '''
        PRG_ALRM1(0xB00A) = 2, source select function check
        '''
        self.assertTrue(self.b.mdio_read(0xb016) & (1 << 5)) # Module Ready
        self.assertTrue(self.b.PRG_ALRM1)
        self.b.mdio_write(0xb00a, 0)
        time.sleep(0.1)
        self.assertFalse(self.b.PRG_ALRM1)
        self.b.mdio_write(0xb00a, 2)
        time.sleep(0.1)
        self.assertTrue(self.b.PRG_ALRM1)
        self.b.TX_DIS = 1
        time.sleep(0.2)
        self.assertFalse(self.b.PRG_ALRM1)
        self.b.TX_DIS = 0
        time.sleep(1)
        self.assertTrue(self.b.PRG_ALRM1)
        self.b.mdio_write(0xb00a, 1)
        time.sleep(0.1)
        self.assertTrue(self.b.PRG_ALRM1)
        pass

    def test_FVT0701005(self):
        '''
        PRG_ALRM1(0xB00A) = 3, source select function check
        '''
        pass

    def test_FVT0701006(self):
        '''
        PRG_ALRM1(0xB00A) = 4, source select function check
        '''
        pass

    def test_FVT0701008(self):
        '''
        PRG_ALRM1(0xB00A) = 6, source select function check
        '''
        pass

    def test_FVT0701011(self):
        '''
        PRG_ALRM1(0xB00A) = 9, source select function check
        '''
        pass

    def test_FVT0701012(self):
        '''
        PRG_ALRM1(0xB00A) = 10, source select function check
        '''
        pass

    def test_FVT0702003(self):
        '''
        PRG_ALRM2(0xB009) = 1, source select function check
        '''
        self.assertTrue(self.b.mdio_read(0xb016) & (1 << 5)) # Module Ready
        self.assertTrue(self.b.PRG_ALRM2)
        self.b.mdio_write(0xb009, 0)
        time.sleep(0.1)
        self.assertFalse(self.b.PRG_ALRM2)
        self.b.mdio_write(0xb009, 2)
        time.sleep(0.1)
        self.assertTrue(self.b.PRG_ALRM2)
        pass

    def test_FVT0702004(self):
        '''
        PRG_ALRM2(0xB009) = 2, source select function check
        '''
        pass

    def test_FVT0702005(self):
        '''
        PRG_ALRM2(0xB009) = 3, source select function check
        '''
        pass

    def test_FVT0702006(self):
        '''
        PRG_ALRM2(0xB009) = 4, source select function check
        '''
        pass

    def test_FVT0702008(self):
        '''
        PRG_ALRM2(0xB009) = 6, source select function check
        '''
        pass

    def test_FVT0702011(self):
        '''
        PRG_ALRM2(0xB009) = 9, source select function check
        '''
        pass

    def test_FVT0702012(self):
        '''
        PRG_ALRM2(0xB009) = 10, source select function check
        '''
        pass

    def test_FVT0703003(self):
        '''
        PRG_ALRM3(0xB008) = 1, source select function check
        '''
        self.assertFalse(self.b.PRG_ALRM3)
        self.b.mdio_write(0xb008, 2)
        time.sleep(0.1)
        self.assertTrue(self.b.PRG_ALRM3)
        self.b.mdio_write(0xb008, 0)
        time.sleep(0.1)
        self.assertFalse(self.b.PRG_ALRM3)
        self.b.mdio_write(0xb008, 3)
        time.sleep(0.1)
        self.assertFalse(self.b.PRG_ALRM3)
        pass

    def test_FVT0703004(self):
        '''
        PRG_ALRM3(0xB008) = 2, source select function check
        '''
        pass

    def test_FVT0703005(self):
        '''
        PRG_ALRM3(0xB008) = 3, source select function check
        '''
        pass

    def test_FVT0703006(self):
        '''
        PRG_ALRM3(0xB008) = 4, source select function check
        '''
        pass

    def test_FVT0703008(self):
        '''
        PRG_ALRM3(0xB008) = 6, source select function check
        '''
        pass

    def test_FVT0703011(self):
        '''
        PRG_ALRM3(0xB008) = 9, source select function check
        '''
        pass

    def test_FVT0703012(self):
        '''
        PRG_ALRM3(0xB008) = 10, source select function check
        '''
        pass

    def test_FVT0704001(self):
        '''
        RX_LOS pin function check
        '''
        self.assertFalse(self.b.RX_LOS)
        self.b.MOD_LOPWR = 1
        time.sleep(0.1)
        self.assertTrue(self.b.RX_LOS)
        self.b.MOD_LOPWR = 0
        time.sleep(180)
        self.assertFalse(self.b.RX_LOS)
        self.assertTrue(self.b.PRG_ALRM2)
        pass

    def test_FVT0706001(self):
        '''
        GLB_ALRMn pin function check
        '''
        pass

    def test_FVT0802004(self):
        '''
        Network Lane n RX Input Power monitor A/D value(0xB350) Check
        '''
        pass

    def test_FVT0802008(self):
        '''
        Network Lane n RX Laser Output Power Monitor A/D value(0xB390) Check
        '''
        pass

    def test_FVT0802009(self):
        '''
        TX Modulator Bias X/I Monitor A/D value(0xB3A0) Check
        '''
        pass

    def test_FVT0803001(self):
        '''
        Current Output Power(0xB4A0) Check
        '''
        txpwr_real = ctypes.c_short(self.b.mdio_read(0xb4a0)).value/100
        txpwr_target = ctypes.c_short(self.b.mdio_read(0xb410)).value/100
        self.assertGreaterEqual(txpwr_real, txpwr_target - 0.3)
        self.assertLessEqual(txpwr_real, txpwr_target + 0.3)
        pass

    def test_FVT0803002(self):
        '''
        Average Output Power over PM interval(0xB4B0) Check
        '''
        txpwr_real = ctypes.c_short(self.b.mdio_read(0xb4b0)).value/100
        txpwr_target = ctypes.c_short(self.b.mdio_read(0xb410)).value/100
        self.assertGreaterEqual(txpwr_real, txpwr_target - 0.3)
        self.assertLessEqual(txpwr_real, txpwr_target + 0.3)
        pass

    def test_FVT0803003(self):
        '''
        Minimum Output Power over PM interval(0xB4C0) Check
        '''
        txpwr_real = ctypes.c_short(self.b.mdio_read(0xb4c0)).value/100
        txpwr_target = ctypes.c_short(self.b.mdio_read(0xb410)).value/100
        self.assertGreaterEqual(txpwr_real, txpwr_target - 0.3)
        self.assertLessEqual(txpwr_real, txpwr_target + 0.3)
        pass

    def test_FVT0803004(self):
        '''
        Maximum Output Power over PM interval(0xB4D0) Check
        '''
        txpwr_real = ctypes.c_short(self.b.mdio_read(0xb4d0)).value/100
        txpwr_target = ctypes.c_short(self.b.mdio_read(0xb410)).value/100
        self.assertGreaterEqual(txpwr_real, txpwr_target - 0.3)
        self.assertLessEqual(txpwr_real, txpwr_target + 0.3)
        pass

    def test_FVT0804003(self):
        '''
        Minimum Input Power over PM interval(0xB500) Check
        '''
        rxpwr_real = ctypes.c_short(self.b.mdio_read(0xb4e0)).value/100
        rxpwr_high = 10 * math.log10((self.b.mdio_read(0x80c0) *256 + self.b.mdio_read(0x80c1))/10000)
        rxpwr_low = 10 * math.log10((self.b.mdio_read(0x80c6) *256 + self.b.mdio_read(0x80c7))/10000)
        self.assertGreaterEqual(rxpwr_real, rxpwr_low)
        self.assertLessEqual(rxpwr_real, rxpwr_high)
        pass

    def test_FVT0901001(self):
        '''
        Processor Reset (0xB010:8) Normal function check
        '''
        pass

    def test_FVT0901002(self):
        '''
        Input state at processor reset (0xB010:8) check
        '''
        pass

    def test_FVT1001001(self):
        '''
        TX PRBS Generator Enable (0xB011:14) Function check
        '''
        pass

    def test_FVT1001002(self):
        '''
        TX PRBS Pattern (0xB011:12-13) Function check
        '''
        pass

    def test_FVT1001003(self):
        '''
        Network Lane PRBS Data Bit Count (0xB038) check
        '''
        pass

    def test_FVT1002001(self):
        '''
        RX PRBS Checker Enable (0xB012:14) Function check
        '''
        pass

    def test_FVT1002002(self):
        '''
        RX PRBS Pattern (0xB012:12-13) Function check
        '''
        pass

    def test_FVT1401001(self):
        '''
        Disable laser with DDB command TX Power Low Warning / Alarm (0xb180:9-8) check
        '''
        pass

    def test_FVT1402001(self):
        '''
        TX output power monitor at ready state from power on
        '''
        pass

    def test_FVT1402002(self):
        '''
        TX output power monitor at ready state from tx-off state
        '''
        pass

    def test_FVT1402003(self):
        '''
        TX output power monitor at ready state from low-power state
        '''
        pass
   

if __name__ == '__main__':
    unittest.main()