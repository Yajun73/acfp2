import sys
sys.path.append('..\..')
import configparser
import unittest
from Python.chameleon.broker import Broker
from Python.chameleon.dpin import DPin
import reg

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

# b = Broker()
# b.port = SER_PORT

class PcbaTest1(unittest.TestCase):

    def setUp(self):
        print('setUp ok ...')
        self._broker = Broker()
        self._broker.port = SER_PORT
        pass

    def tearDown(self):
        print('tearDown ok ...')
        pass

    def test_OT2_PRG_CNTL1(self):
        print('test_OT2_PRG_CNTL1 ...')
        # 1. Host Board, PRG_CNTL[3:1]=L；Module A010.bit[3:1]=0
        # 2. Host Board, PRG_CNTL[3:1]=H；Module A010.bit[3:1]=1
        self._broker.pin_set('PCNTL1', 0)
        reg_val = reg.get_reg_bitval('B010', 1)
        # print('reg_val: {},{}'.format(type(reg_val), reg_val))
        self.assertEqual(reg_val, 0)
        # ------------------------------------------------------
        self._broker.pin_set('PCNTL1', 1)
        reg_val = reg.get_reg_bitval('B010', 1)
        self.assertEqual(reg_val, 1)


    def test_OT2_PRG_CNTL2(self):
        print('test_OT2_PRG_CNTL2 ...')
        self._broker.pin_set('PCNTL2', 0)
        reg_val = reg.get_reg_bitval('B010', 2)
        # print('reg_val: {},{}'.format(type(reg_val), reg_val))
        self.assertEqual(reg_val, 0)
        # ------------------------------------------------------
        self._broker.pin_set('PCNTL2', 1)
        reg_val = reg.get_reg_bitval('B010', 2)
        self.assertEqual(reg_val, 1)


    def test_OT2_PRG_CNTL3(self):
        print('test_OT2_PRG_CNTL3 ...')
        self._broker.pin_set('PCNTL3', 0)
        reg_val = reg.get_reg_bitval('B010', 3)
        # print('reg_val: {},{}'.format(type(reg_val), reg_val))
        self.assertEqual(reg_val, 0)        
        # ------------------------------------------------------
        self._broker.pin_set('PCNTL3', 1)
        reg_val = reg.get_reg_bitval('B010', 3)
        self.assertEqual(reg_val, 1)


    def test_OT3_TX_DIS(self):
        print('test_OT3_TX_DIS ...')
        # 1. Host Board, TX_DIS=H, A016.bit3=1
        # 2. Host Board, TX_DIS=L, A016.bit3=0"
        self._broker.pin_set('TXD', 1)
        reg_val = reg.get_reg_bitval('B016', 3)
        self.assertEqual(reg_val, 1)     
        # ------------------------------------------------------
        self._broker.pin_set('TXD', 0)
        reg_val = reg.get_reg_bitval('B016', 3)
        self.assertEqual(reg_val, 0)




if __name__ == '__main__':
    # unittest.main()
    suite = unittest.TestLoader().loadTestsFromTestCase(PcbaTest1)
    # unittest.TextTestRunner(verbosity=2).run(suite)

    with open('UnittestTextReport.txt', 'w') as f:
        runner = unittest.TextTestRunner(stream=f, verbosity=2)
        runner.run(suite)
