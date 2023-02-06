import sys
sys.path.append('..')

import unittest
import time 
import os


from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.ddm import DDM
from chameleon.version import Version

def floatrange(start, stop, step):
    resultlist = []
    from decimal import Decimal
    while Decimal(str(start)) < Decimal(str(stop)):
        resultlist.append(float(Decimal(str(start))))
        start = Decimal(str(start)) + Decimal(str(step))
    return resultlist


class TestRxMonitor(unittest.TestCase): 
    RxPowerParamsDict = {
        # -23 dbm
        # 'A0422600089': {"rx_mpd_th_aval_low":0.663,  # rx_mpd.aval @rx_power=-23.5dbm
        #                 "rx_mpd_th_aval_high":0.682, # rx_mpd.aval @rx_power=-22.5dbm
        #                 "coeff_order1":[-57.5537737424897, 0.00194047259158609],  # x0, x1
        #                 "coeff_order4":[-111.34, 289.23, -392.92, 286.22, -77.925],},  # x0, x1, x2, x3, x4
        #-18dbm
        'A0422600089': {"rx_mpd_th_aval_low":0.762,  # rx_mpd.aval @rx_power=-18.5dbm
                        "rx_mpd_th_aval_high":0.782, # rx_mpd.aval @rx_power=-17.5dbm
                        "coeff_order1":[-56.8201428575, 0.0019160884],  # x0, x1 = 0.0019160884x - 56.8201428575
                        "coeff_order4":[-250.15, 1144.4, -2355.9, 2280.2, -834.56],},  # x0, x1, x2, x3, x4, y = -834.56x4 + 2280.2x3 - 2355.9x2 + 1144.4x - 250.15
        'A0522600007': {"rx_mpd_th_aval_low":0.663,  # rx_mpd.aval @rx_power=-23.5dbm
                        "rx_mpd_th_aval_high":0.682, # rx_mpd.aval @rx_power=-22.5dbm
                        "coeff_order1":[-57.4870926367218, 0.00197095267245153],  # x0, x1
                        "coeff_order4":[-249.75, 970.96, -1630, 1273, -369.79],},  # x0, x1, x2, x3, x4
    }
    def get_module_mode(self):
        module_mode = self.b.mdio_read(0x900b)
        print('0x900b = {}\n'.format(hex(module_mode)))
        # self.log_file.write('0x900b = {}\n'.format(hex(module_mode)))
        return hex(module_mode)
    
    def get_opm_dbm(self, offset=12.25):
        return self.opm.get_dbm_value() + offset

    #读取模块SN号
    def get_module_sn(self):
        module_sn_str = ''
        registor = range(0x8044, 0x8054, 1)
        for reg in registor:
            value = self.b.mdio_read(reg)
            module_sn_str = module_sn_str + chr(value)
        print('module_sn = {}'.format(module_sn_str))
        # self.log_file.write('module_sn = {}\n'.format(module_sn_str.rstrip()))
        return module_sn_str.rstrip()

    #获取模块代码版本
    def get_version(self):
        hw_vn = ''
        hw_vn_h = self.b.mdio_read(0x806a)
        hw_vn_l = self.b.mdio_read(0x806b)
        hw_vn = str(hw_vn_h) + '.' + str(hw_vn_l)
        print('hardware_version = {}'.format(hw_vn))#PCBA版本    
        ver = Version(self.b).val #.val是调用version里的一个函数，它是一个property，因此不能打（）
        # mcu_vn = hex(Version(self.b).val['active']) #这一条也是可以用的
        mcu_vn = hex(ver['active'])
        print('mcu_version = {}'.format(mcu_vn))#MCU代码版本
        # self.enter_password('87654321')
        # mcu_vn = hex(int(self.b.mdio_read(0xD80D)*2**16 + self.b.mdio_read(0xD80E) ))
        # print(mcu_vn)
        dsp_vn = ''
        dsp_vn_h = self.b.mdio_read(0x900c)
        dsp_vn_l = self.b.mdio_read(0x900d)
        vn_1 = dsp_vn_h >> 8 & 0xff
        vn_2 = dsp_vn_h & 0xff
        vn_3 = dsp_vn_l >> 8 & 0xff
        vn_4 = dsp_vn_l & 0xff
        dsp_vn = str(vn_1) + '.' + str(vn_2) + '.' + str(vn_3) + '.' + str(vn_4)
        print('dsp_version = {}'.format(dsp_vn))#DSP代码版本
        return hw_vn, mcu_vn, dsp_vn
    
    def enter_password(self):
        self.b.mdio_write(0xb000,0x8765)
        self.b.mdio_write(0xb001,0x4321)
        print('set password!')

    def setequip(self):
        from pyinst import ModelN7744A
        from pyinst import ModelMC711
        # OPM="USB0::0x0957::0x3718::MY48102246::INSTR"
        # opm = ModelN7744A(OPM, 3)
        # ts = ModelMC711('COM1')
        # rx_mpd = Ain(b, "RX_MPD_ADC")
        # def get_opm_dbm(offset=12.25):
        #     return opm.get_dbm_value() + offset
        OPM="USB0::0x0957::0x3718::MY48102246::INSTR"
        self.opm = ModelN7744A(OPM, 3)
        self.ts = ModelMC711('COM1')
        print('Equipments are ready!')
        time.sleep(1)

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        if 1==int(input("has equiqment, yes:1, no:0 : ")):
            self.setequip()
        self.b = Broker()
        # self.b.port = 'COM17'
        self.b.port = input("imput com port:")
        self.ddm = DDM(self.b)
        self.ver = Version(self.b)
        self.enter_password()
        sn = self.get_module_sn()
        val_900b = self.b.mdio_read(0x900b)
        test_dir = "../../TestLog/RxpowerCalib"
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)

        self.log_file = open(os.path.join(test_dir,"Rxpower-{}-{:#06x}-FW({:#010x})-{}.csv".format(sn,
                                                                                            val_900b,
                                                                                            self.ver.active_fw_version(),                                                                                            
                                                                                            time.strftime("%Y%m%d%H%M%S"))), 'a')

        if sn in TestRxMonitor.RxPowerParamsDict.keys():
            print("found module prestored params")
            self.th_low = TestRxMonitor.RxPowerParamsDict[sn]["rx_mpd_th_aval_low"]
            self.th_high = TestRxMonitor.RxPowerParamsDict[sn]["rx_mpd_th_aval_high"]
            self.coeff_1 = TestRxMonitor.RxPowerParamsDict[sn]["coeff_order1"]
            self.coeff_4 = TestRxMonitor.RxPowerParamsDict[sn]["coeff_order4"]
        else:
            print("using default params(A0422600089)")
            self.th_low = TestRxMonitor.RxPowerParamsDict["A0422600089"]["rx_mpd_th_aval_low"]
            self.th_high = TestRxMonitor.RxPowerParamsDict["A0422600089"]["rx_mpd_th_aval_high"]
            self.coeff_1 = TestRxMonitor.RxPowerParamsDict["A0422600089"]["coeff_order1"]
            self.coeff_4 = TestRxMonitor.RxPowerParamsDict["A0422600089"]["coeff_order4"]

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        self.log_file.close()
        pass   
        

    def test_Rx_ddm(self):
        print("test_Rx_ddm")
        looptime = int(input("loop times: "))
        rx_mpd = Ain(self.b, "RX_MPD_ADC")
        tx_mpd_dc = Ain(self.b, 'TX_MPD_DC_ADC')
        self.log_file.write(
            'TXPwr_set, Round,Case_temp,DDM_TX_PWR,DDM_RX_PWR,Tx_ADC,Rx_ADC,Tx_ADC_VOL,Rx_ADC_VOL\n')
        for tx_set in floatrange(-38,-4,step=0.5):
            self.ddm.tx_power = tx_set
            time.sleep(1)
            for i in range(looptime):
                self.log_file.write('{},{},{},{},{},{},{},{},{}\n'.format(tx_set,
                                                              i,
                                                              self.ddm.case_temp,
                                                              self.ddm.tx_power,
                                                              self.ddm.rx_power,
                                                              tx_mpd_dc.dval,
                                                              rx_mpd.dval,
                                                              tx_mpd_dc.aval,
                                                              rx_mpd.aval))
                self.log_file.flush()
                print('TXSet= {:.2f} \ti={} \tTX={:.2f} \tRX={:.2f}'.format(tx_set,
                                                                         i,
                                                                         self.ddm.tx_power,
                                                                         self.ddm.rx_power,))

        self.log_file.close()


    def est_Rx_monitor(self):
        self.log_file.write(
            'TXPwr_set, Amb_temp,Round,OPM_IN,Case_temp,DDM_TX_PWR,DDM_RX_PWR,Tx_ADC,Rx_ADC,Tx_ADC_VOL,Rx_ADC_VOL,CalcRxPower, CalcRxpower1, CalcRxPower4\n')
        rx_mpd = Ain(self.b, "RX_MPD_ADC")
        tx_mpd_dc = Ain(self.b, 'TX_MPD_DC_ADC')
        # for temp_set in [30, 0, -20, 40]:
        for temp_set in [30, 0, 40]:
            # for temp_set in [30]:
            self.ts.set_target_temp(temp_set)
            time_start = time.time()
            while True:
                print('current temp = {}'.format(self.ts.get_current_temp()))
                if abs(self.ts.get_current_temp() - temp_set) < 0.2:
                    break
                if time.time() - time_start > 2 * 60 * 60:
                    print("temp set timeout")
                    return
            if temp_set == 30:
                time.sleep(2 * 60)
            else:
                time.sleep(20 * 60)
            print('temp is ready, {}'.format(temp_set))

            for cycle in range(81):
                tx_set = 0 - 0.5 * cycle
                self.ddm.tx_power = tx_set
                time.sleep(10)
                DDM_Tx = self.ddm.tx_power
                print('TX={}'.format(DDM_Tx))

                for i in range(50):
                    OPM_IN = self.opm.get_dbm_value() + 12.25  # 12.25
                    Case_temp = self.ddm.case_temp
                    DDM_Tx = self.ddm.tx_power
                    DDM_Rx = self.ddm.rx_power
                    Tx_ADC = tx_mpd_dc.dval
                    Tx_ADC_VOL = tx_mpd_dc.aval
                    Rx_ADC = rx_mpd.dval
                    Rx_ADC_VOL = rx_mpd.aval
                    rx_power_pack = self.ddm.rx_power_c_poly(th_low=self.th_low, th_high=self.th_high,
                                                             coeff_1=self.coeff_1, coeff_4=self.coeff_4)
                    self.log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                        tx_set,
                        temp_set,
                        i,
                        OPM_IN,
                        Case_temp,
                        DDM_Tx,
                        DDM_Rx,
                        Tx_ADC,
                        Rx_ADC,
                        Tx_ADC_VOL,
                        Rx_ADC_VOL,
                        rx_power_pack[0],
                        rx_power_pack[1],
                        rx_power_pack[2], ))
                    self.log_file.flush()
                    print(
                        'TempSet= {}, TXSet= {},  i={},   TX={:.2f},  OPM= {:.2f},    RX={:.2f},  RX_CALI={:.2f}'.format(
                            temp_set, tx_set, i, DDM_Tx, OPM_IN, DDM_Rx, rx_power_pack[0]))
                time.sleep(1)
            DDM(self.b).tx_power = 0
        self.log_file.close()
        self.ts.set_target_temp(30)


if __name__ == '__main__':
    unittest.main()