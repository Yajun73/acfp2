import sys
sys.path.append('..')
import unittest
import random
import secrets
import time

from chameleon.broker import Broker
from chameleon.version import Version
from chameleon.dpin import DPin
from chameleon.i2c1 import I2C1
from chameleon.flash import Flash
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.imc import IMC

PORTAL = 'COM13'

DELTA_VOLTAGE = 0.05

class TestBringup(unittest.TestCase):

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._broker = Broker()
        self._broker.port = PORTAL
        pass


    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    def test_3V3_DRV(self):
        EN_3V3_DRV = DPin(self._broker, 'EN_3V3_DRV')
        self.assertFalse(EN_3V3_DRV.state)
        EN_3V3_DRV.state = 1
        self.assertTrue(EN_3V3_DRV.state)
        DRV_3V3_ADC = Ain(self._broker, 'DRV_3V3_ADC')
        self.assertTrue(abs(DRV_3V3_ADC.aval - 3.3) < DELTA_VOLTAGE, DRV_3V3_ADC.aval)
        EN_3V3_DRV.state = 0

    def test_4V_DRV(self):
        EN_4V_DRV = DPin(self._broker, 'EN_4V_DRV')
        self.assertFalse(EN_4V_DRV.state)
        EN_4V_DRV.state = 1
        self.assertTrue(EN_4V_DRV.state)
        DRV_4V_ADC = Ain(self._broker, 'DRV_4V_ADC')
        self.assertTrue(abs(DRV_4V_ADC.aval - 4.5) < DELTA_VOLTAGE, DRV_4V_ADC.aval)
        DRV_4V_DAC = Aout(self._broker, 'DRV_4V_DAC')
        self.assertTrue(DRV_4V_DAC.dval == 75)
        DRV_4V_DAC.aval = 4.0
        self.assertTrue(abs(DRV_4V_DAC.aval - 4.0) < DELTA_VOLTAGE, DRV_4V_DAC.aval)
        self.assertTrue(abs(DRV_4V_ADC.aval - 4.0) < DELTA_VOLTAGE, DRV_4V_ADC.aval)
        DRV_4V_DAC.aval = 3.0
        self.assertTrue(abs(DRV_4V_DAC.aval - 3.0) < DELTA_VOLTAGE, DRV_4V_DAC.aval)
        self.assertTrue(abs(DRV_4V_ADC.aval - 3.0) < DELTA_VOLTAGE, DRV_4V_ADC.aval)
        DRV_4V_DAC.aval = 2.1
        self.assertTrue(abs(DRV_4V_DAC.aval - 2.1) < DELTA_VOLTAGE, DRV_4V_DAC.aval)
        self.assertTrue(abs(DRV_4V_ADC.aval - 2.1) < DELTA_VOLTAGE, DRV_4V_ADC.aval)
        DRV_4V_DAC.dval = 75
        EN_4V_DRV.state = 0

    # def test_12V_X(self):
        # EN_12V_X = DPin(self._broker, 'EN_12V_X')
        # self.assertFalse(EN_12V_X.state)
        # EN_12V_X.state = 1
        # self.assertTrue(EN_12V_X.state)
        # X_12V_ADC = Ain(self._broker, 'X_12V_ADC')
        # self.assertTrue(abs(X_12V_ADC.aval - 15.1) < 0.1, X_12V_ADC.aval)
        # EN_12V_X.state = 0

    # def test_12V_Y(self):
        # EN_12V_Y = DPin(self._broker, 'EN_12V_Y')
        # self.assertFalse(EN_12V_Y.state)
        # EN_12V_Y.state = 1
        # self.assertTrue(EN_12V_Y.state)
        # Y_12V_ADC = Ain(self._broker, 'Y_12V_ADC')
        # self.assertTrue(abs(Y_12V_ADC.aval - 15.1) < 0.1, Y_12V_ADC.aval)
        # EN_12V_Y.state = 0

    def test_15V(self):
        EN_15V = DPin(self._broker, 'EN_15V')
        self.assertFalse(EN_15V.state)
        EN_15V.state = 1
        self.assertTrue(EN_15V.state)
        N15V_ADC = Ain(self._broker, 'N15V_ADC')
        self.assertTrue(abs(N15V_ADC.aval - 15.1) < 0.1, N15V_ADC.aval)
        EN_15V.state = 0

    def test_5V_TX(self):
        EN_5V_TX = DPin(self._broker, 'EN_5V_TX')
        self.assertFalse(EN_5V_TX.state)
        EN_5V_TX.state = 1
        self.assertTrue(EN_5V_TX.state)
        TX_5V_ADC = Ain(self._broker, 'TX_5V_ADC')
        self.assertTrue(abs(TX_5V_ADC.aval - 5.26) < DELTA_VOLTAGE, TX_5V_ADC.aval)
        EN_5V_TX.state = 0
    
    def test_5V_RX(self): 
        EN_5V_TX = DPin(self._broker, 'EN_5V_TX')
        EN_5V_TX.state = 1

        EN_5V_RX = DPin(self._broker, 'EN_5V_RX')
        self.assertFalse(EN_5V_RX.state)
        EN_5V_RX.state = 1
        self.assertTrue(EN_5V_RX.state)
        RX_5V_ADC = Ain(self._broker, 'RX_5V_ADC')
        self.assertTrue(abs(RX_5V_ADC.aval - 5.04) < DELTA_VOLTAGE, RX_5V_ADC.aval)
        EN_5V_RX.state = 0

    def test_N4V(self):
        EN_N4V = DPin(self._broker, 'EN_N4V')
        self.assertFalse(EN_N4V.state)
        EN_N4V.state = 1
        self.assertTrue(EN_N4V.state)
        EN_N4V.state = 0

if __name__ == '__main__':
    unittest.main()
