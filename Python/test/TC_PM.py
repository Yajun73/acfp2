import sys
sys.path.append('..')

import unittest
import time
import random
import ctypes
import os

from chameleon.broker import Broker
from chameleon.ddm import DDM
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.cbreg import CBREG
# from chameleon.oha import OHA
from chameleon.apc import APC
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.version import Version
# from CaliScript.CaliCondition import *
# from CaliScript.Common import COMMON
# from CaliScript.TestCase import TESTCASE
# from pyinst import ModelMC711
class TestTempSweep(unittest.TestCase):
    def setUp(self):
        '''
        Setup test environment for each test
        '''
        # self.cali = CALICONDITION()
        # self.tc = ModelMC711('com1')
        self.broker = Broker()
        # self.common = COMMON(self.broker)
        # self.testcase = TESTCASE(self.broker)
        self.broker.port = input("Input evb com port:")
        # self.test_time = int(input("Input test time(s):"))
        # self.SOA_CURR = int(input("Input SOA Current(mA):"))
        self.ddm = DDM(self.broker)
        self.abc = ABC(self.broker)
        self.dsp = Canopus(self.broker)
        self.cb = CBREG(self.broker)
        # self.oha = OHA(self.broker)
        self.ca = CanopusApi(self.dsp)
        self.apc = APC(self.broker)
        self.SNR = 35
        self.ver = Version(self.broker)
        SN = ''
        for i in range(16):
            RegVal = self.broker.mdio_read(0x8044 + i)
            if RegVal == 0 or RegVal == 32:
                continue
            else:
                SN = SN + chr(RegVal)
        # TC = round(self.tc.get_current_temp())
        TC = 0
        val_900b = self.broker.mdio_read(0x900b)
        test_dir = "../../TestLog/Soaking"
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)

        self.log_file = open(os.path.join(test_dir,"{}-{}-FW({:#010x})-Soaking-{}C-{}.csv".format(SN,
                                                                                            val_900b,
                                                                                            self.ver.active_fw_version(),
                                                                                            round(TC),
                                                                                            time.strftime("%Y%m%d%H%M%S"))), 'w')
        # self.broker.MOD_RSTn = 0
        # self.broker.MOD_RSTn = 1
        # time.sleep(2)
        self.broker.enter_vendor_password()
        # self.broker.MOD_LOPWR = 1
        # self.broker.TX_DIS = 1
        # self.broker.mdio_write_int16_cfg(0xd05a, 82)
        # self.broker.mdio_write_int16_cfg(0xd058, 110)
        # self.broker.store_common_cfg_regs_to_exflash()
        # time.sleep(5)
        # self.broker.reload_common_cfg_regs_from_exflash()
        # time.sleep(5)
        # print('Update the case_temp and dsp_temp fault threshold to', self.broker.mdio_read_int16_cfg(0xd05a), 'and', self.broker.mdio_read_int16_cfg(0xd058))
        # self.broker.mdio_write(0x900b,0x203)
        # self.broker.mdio_write(0x9003,0x5555)
        # self.broker.mdio_write(0x9005,3600)
        # self.broker.MOD_LOPWR = 0
        # self.broker.TX_DIS = 0
        print('Power up')
        time_start = time.time()
        while not (self.broker.mdio_read(0xB016) == 32):
            time.sleep(1)
            print("\r",round(time.time() - time_start,0),'s......',end = "",flush=True)
        # if self.broker.mdio_read_bit(0xB051,12):
        #     FW_Ver = self.broker.mdio_read_int32(0xD806,1)
        # else:
        #     FW_Ver = self.broker.mdio_read_int32(0xD804,1)
        # DSP_Ver = self.broker.mdio_read_int32(0x900C,1)
        # self.log_file.write('FW Ver:')
        # self.log_file.write("{},{}\n".format(' ', hex(FW_Ver)))
        # self.log_file.write('DSP Ver:')
        # self.log_file.write("{},{}\n".format(' ', hex(DSP_Ver)))
        # self.oha.test_902e(1)
        # self.oha.test_902e(2)
        # self.oha.test_9037(1)
        # self.log_file.write('Encryption:, Disable\n')
        # self.log_file.write('OHA:,Enable\n')
        # self.apc.service = 0
        # self.log_file.write('APC:,Disable\n')
        self.SOA_DAC = Aout(self.broker,'SOA_DAC')
        self.TX_VOA_DAC = Aout(self.broker,'TX_VOA_DAC')
        self.SOA_CURR_ADC = Ain(self.broker,'SOA_CURR_ADC')
        self.DSP_VDD_ADC = Ain(self.broker,'DSP_VDD_ADC')
        self.MZ_MPD = Ain(self.broker,'MZ_MPD_DC_ADC')
        # self.SOA_DAC.aval = self.SOA_CURR/1000.0
        # self.TX_VOA_DAC.dval = 0
        # self.cali.InstrumentInit(193.3,4)
        # self.common.SetModuleFreq(193.3)
        # self.cali.SetRxVOA(30)
        # self.cali.SetASEVOA(25)
        time.sleep(10)
        # [OSNRTolerance, Ber] =    .OSNRToleranceTest(21.5, 2.3e-2, -10)
        # self.common.ModuleOSNRSet(OSNRTolerance+0.5,0.01)
        # self.common.ModuleRxPowerSet(-10,0.1)
        # self.log_file.write('rOSNR and Pre-fec-berTH:')
        # self.log_file.write("{},{},{}\n".format(' ', OSNRTolerance, Ber))
        framer = [4]
        #framer = [0,1,2,3]
        for i in framer:
            self.cb.cb9613_SetPcsTestPatternGeneratorConfig(i,1,0,1)
            self.cb.cb9613_SetPcsTestPatternGeneratorConfig(i,2,0,1)
            self.cb.cb9613_SetPcsTestPatternCheckerConfig(i,1,0,1)
            self.cb.cb9613_SetPcsTestPatternCheckerConfig(i,2,0,1)
        # self.broker.mdio_write_bit(0xd801,1,0)
        # self.broker.mdio_write_bit(0xd801,6,0)
        # self.broker.mdio_write_bit(0xd802,0,1)
        # self.broker.mdio_write_bit(0xd802,1,1)
        # self.broker.mdio_write_bit(0xd802,2,1)
    def tearDown(self):
        '''
        Teardown test environment for each test
        '''

        self.log_file.close()
        # self.broker.MOD_LOPWR = 1

    def test_fault(self):
        # bcd = ctypes.c_short(self.broker.mdio_read(0x9005)).value
        # line_mode = ctypes.c_int16(self.broker.mdio_read(0x900b)).value
        # client_mode = ctypes.c_int16(self.broker.mdio_read(0x9003)).value
        # Frequency = ctypes.c_short(self.broker.mdio_read(0xb450)).value + ctypes.c_short(self.broker.mdio_read(0xb460)).value * 0.05 / 1000
        # Case_temp_KB = [ctypes.c_double(self.broker.mdio_read_double_cfg(0xD425)).value, ctypes.c_double(self.broker.mdio_read_double_cfg(0xD429)).value]
        # self.log_file.write('Line Mode:')
        # self.log_file.write("{}\n".format(hex(line_mode)))
        # self.log_file.write('Client Mode:')
        # self.log_file.write("{}\n".format(hex(client_mode)))
        # self.log_file.write('BCD:')
        # self.log_file.write("{}\n".format(bcd))
        # self.log_file.write('Frequency (THz):')
        # self.log_file.write("{}\n".format(Frequency))
        # self.log_file.write('TX:')
        # self.log_file.write("{}\n".format(self.ddm.tx_power))
        # self.log_file.write('RX:')
        # self.log_file.write("{}\n".format(self.ddm.rx_power))
        # self.log_file.write('SOA:')
        # self.log_file.write("{}\n".format(self.SOA_CURR_ADC.aval))
        # self.log_file.write('Case_temp_KB:')
        # self.log_file.write("{},{},{}\n".format(' ', Case_temp_KB[0], Case_temp_KB[1]))
        self.log_file.write("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},\n".format(
                             'Time', 'TX_Power_DDM', 'TX_Power_PM','MZ_MPD','Pre-FEC-Ber', 'Post-FEC-Ber', 'self.Post_accumulated','TC', 'Case_Temp', 'aCDM_SOA_Current', 'aCDM_SOA_Voltage', \
                             'DSP_VDD_ADC', 'PH_XI_DAC', 'PH_XQ_DAC', 'PH_YI_DAC', 'PH_YQ_DAC', 'PH_XP_DAC', 'PH_YP_DAC','PH_XI_Demod', 'PH_XQ_Demod', 'PH_YI_Demod', 'PH_YQ_Demod', 'PH_XP_Demod', 'PH_YP_Demod', \
                             'TX_VOA_Voltage', 'RX_VOA_Voltage', 'PI_XI', 'PI_XQ', 'PI_YI', 'PI_YQ', 'GA_XI', 'GA_XQ', 'GA_YI', 'GA_YQ', 'OA_XI', 'OA_XQ', 'OA_YI', 'OA_YQ', 'Driver_Gain_XI', 'Driver_Gain_XQ', \
                             'Driver_Gain_YI', 'Driver_Gain_YQ', 'Driver_PD_XI', 'Driver_PD_XQ', 'Driver_PD_YI', 'Driver_PD_YQ', 'rOSNR_OSA', 'rOSNR_PM', 'ABC_Service'))
        #MCU_Slave_Temp, MCU_Main_Temp, AD5592_Temp, LTC3884_Temp, PCB_Bottom_Temp, DSP_VDD_ADC\
        # self.TX_Power_PM = self.cali.ReadTxPower()
        # self.rOSNR_OSA = self.cali.ReadOSNR()
        self.TX_Power_PM = 0
        self.rOSNR_OSA = 0
        self.Post = self.broker.mdio_read_uint64(0x9052,1)
        # self.tc.set_target_temp(-25)
        # time.sleep(1)
        # self.tc_target = self.tc.get_target_temp()
        # TC = self.tc.get_current_temp()
        # self.error_counter = 0
        # self.tc_stable = False
        self.time_last = 0
        self.time_start = time.time()
        cycle = 0
        while True:
            self.time_now = time.time()
            cycle +=1
            self.time_last = self.time_now - self.time_start
            # if self.time_last > 1200:
            #     # self.broker.mdio_write_int16_cfg(0xD05A,80)\  
            #     # self.broker.store_common_cfg_regs_to_exflash()
            #     # self.broker.reload_common_cfg_regs_from_exflash()
            #     # time.sleep(5)
            #     self.broker.mdio_write_bit(0xD803,3,1)
            #     flag = 0
            # if self.time_last > 1500:
            #     self.broker.MOD_RSTn = 0
            #     self.broker.MOD_RSTn = 1
            #     flag = 1
            #     time.sleep(70)
            # if self.time_last > 2400:
            #     break
            # if (self.time_last > 1800) & (not self.tc_stable):
            #     self.time_start = time.time()
            #     self.time_last = 0
            #     self.tc_stable = True
            #     self.tc_target = self.tc.get_target_temp()
            # if self.tc_stable & (self.time_last > 600):
            #     self.abc.service = 0
            # if self.tc_stable & (self.time_last > 2000):
            #     self.time_start = time.time()                
            #     self.time_last = 0
            #     self.abc.service = 0x3F
            #     self.tc_target = self.tc.get_target_temp()
            #     if self.tc_target < 0:
            #         self.tc.set_target_temp(44)
            #         time.sleep(1)
            #         self.tc_target = self.tc.get_target_temp()
            #     if self.tc_target > 0:
            #         self.tc.set_target_temp(-25)
            #         time.sleep(1)
            #         self.tc_target = self.tc.get_target_temp()
            #     self.tc_stable = False
            # if self.time_last > self.test_time:
            #     break
            # if self.Post > 0:
            #     self.error_counter += 1
            # if self.error_counter > 5:
            #     self.abc.service = 0
            TX_Power_DDM = self.ddm.tx_power
            if round(self.time_last)%50 == 0:
                # self.TX_Power_PM = self.cali.ReadTxPower()
                self.TX_Power_PM = 0
            # Module_Power = self.broker.btn_get_cfppwr()
            BER = self.broker.mdio_read_float(0x9050,1)
            self.Post = self.broker.mdio_read_uint64(0x9052,1)
            self.Post_accumulated = self.broker.mdio_read_uint64(0x906E,1) + self.broker.mdio_read_uint64(0x9076,1) + self.broker.mdio_read_uint64(0x907E,1) + self.broker.mdio_read_uint64(0x9086,1)
            Case_Temp = round(self.ddm.case_temp,2)
            if round(self.time_last)%60 == 0:
                TC = 35
            # ITLA_Case_Temp = self.ddm.laser_case_temperature
            # DSP_LRX = self.broker.mdio_read(0x904c)/256.0
            # aCDM_Driver = self.broker.mdio_read(0x921e)/256.0
            # aCDM_TEC_Temp = self.broker.mdio_read(0x9048)/256.0
            # aCDM_TEC_Voltage = self.broker.mdio_read(0x9211)/1000.0
            # aCDM_TEC_Current = self.broker.mdio_read(0x9212)/1000.0
            aCDM_SOA_Current = self.broker.mdio_read(0x920F)/1000.0
            aCDM_SOA_Voltage = self.broker.mdio_read(0x9210)/1000.0
            # MCU_Slave_Temp = self.broker.mdio_read(0x921D)/256.0
            # MCU_Main_Temp = self.broker.mdio_read(0x9220)/256.0
            # AD5592_Temp = self.broker.mdio_read(0x9221)/256.0
            # LTC3884_Temp = self.broker.mdio_read(0x9222)/256.0
            # PCB_Bottom_Temp = self.broker.mdio_read(0x9047)/256.0
            DSP_VDD_ADC = self.DSP_VDD_ADC.aval
            bias_all = self.abc.get_all_bias()
            PH_XI_DAC = bias_all[1]
            PH_XQ_DAC = bias_all[2]
            PH_YI_DAC = bias_all[4]
            PH_YQ_DAC = bias_all[5]
            PH_XP_DAC = bias_all[0]
            PH_YP_DAC = bias_all[3]
            # PH_XI_Demod = 0
            # PH_XQ_Demod = 0
            # PH_YI_Demod = 0
            # PH_YQ_Demod = 0
            # PH_XP_Demod = 0
            # PH_YP_Demod = 0
            PH_XI_Demod = self.abc.curr_demod(1)
            PH_XQ_Demod = self.abc.curr_demod(2)
            PH_YI_Demod = self.abc.curr_demod(4)
            PH_YQ_Demod = self.abc.curr_demod(5)
            PH_XP_Demod = self.abc.curr_demod(0)
            PH_YP_Demod = self.abc.curr_demod(3)
            TX_VOA_Voltage = self.broker.mdio_read(0x9201)/1000.0
            RX_VOA_Voltage = self.broker.mdio_read(0x9202)/1000.0
            PI_XI = self.broker.mdio_read(0x9203)/1000.0
            PI_XQ = self.broker.mdio_read(0x9204)/1000.0
            PI_YI = self.broker.mdio_read(0x9205)/1000.0
            PI_YQ = self.broker.mdio_read(0x9206)/1000.0
            GA_XI = self.broker.mdio_read(0x9207)/1000.0
            GA_XQ = self.broker.mdio_read(0x9208)/1000.0
            GA_YI = self.broker.mdio_read(0x9209)/1000.0
            GA_YQ = self.broker.mdio_read(0x920A)/1000.0
            OA_XI = self.broker.mdio_read(0x920B)/1000.0
            OA_XQ = self.broker.mdio_read(0x920C)/1000.0
            OA_YI = self.broker.mdio_read(0x920D)/1000.0
            OA_YQ = self.broker.mdio_read(0x920E)/1000.0
            Driver_Gain_XI = self.broker.mdio_read(0x9214)
            Driver_Gain_XQ = self.broker.mdio_read(0x9215)
            Driver_Gain_YI = self.broker.mdio_read(0x9216)
            Driver_Gain_YQ = self.broker.mdio_read(0x9217)
            Driver_PD_XI = self.broker.mdio_read(0x9218)
            Driver_PD_XQ = self.broker.mdio_read(0x9219)
            Driver_PD_YI = self.broker.mdio_read(0x921A)
            Driver_PD_YQ = self.broker.mdio_read(0x921B)
            mz_mpd = self.MZ_MPD.aval
            if round(self.time_last)%70 == 0:
                # self.rOSNR_OSA = self.cali.ReadOSNR()
                self.rOSNR_OSA = 0
            rOSNR_PM = self.broker.mdio_read(0xBA00)/10
            ABC_Service = self.broker.mdio_read_bit(0x9008,4)
            self.log_file.write("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},\n".format(
                time.ctime(),
                TX_Power_DDM,
                self.TX_Power_PM,
                mz_mpd,
                BER,
                self.Post,
                self.Post_accumulated,
                # Module_Power,
                TC,
                Case_Temp,
                # ITLA_Case_Temp,
                # DSP_LRX,
                # aCDM_Driver,
                # aCDM_TEC_Temp,
                # aCDM_TEC_Voltage,
                # aCDM_TEC_Current,
                aCDM_SOA_Current,
                aCDM_SOA_Voltage,
                # MCU_Slave_Temp,
                # MCU_Main_Temp,
                # AD5592_Temp,
                # LTC3884_Temp,
                # PCB_Bottom_Temp,
                DSP_VDD_ADC,
                PH_XI_DAC,               
                PH_XQ_DAC,
                PH_YI_DAC,
                PH_YQ_DAC,
                PH_XP_DAC,
                PH_YP_DAC,
                PH_XI_Demod,               
                PH_XQ_Demod,
                PH_YI_Demod,
                PH_YQ_Demod,
                PH_XP_Demod,
                PH_YP_Demod,
                TX_VOA_Voltage,
                RX_VOA_Voltage,
                PI_XI,
                PI_XQ,
                PI_YI,
                PI_YQ,
                GA_XI,
                GA_XQ,
                GA_YI,
                GA_YQ,
                OA_XI,
                OA_XQ,
                OA_YI,
                OA_YQ,
                Driver_Gain_XI,
                Driver_Gain_XQ,
                Driver_Gain_YI,
                Driver_Gain_YQ,
                Driver_PD_XI,
                Driver_PD_XQ,
                Driver_PD_YI,
                Driver_PD_YQ,
                self.rOSNR_OSA,
                rOSNR_PM,
                ABC_Service
                ))
            # if BER > 2.4e-2:
            #     self.SNR = self.SNR + 0.2
            #     self.ca.SetSnrGaussianNoiseGeneratorConfig(1,snr1=int(self.SNR*2**16),snr2=int(self.SNR*2**16),scale_factor=0)
            #     BER = self.broker.mdio_read_float(0x9050,1)
            #     print("Tuning SNR to",self.SNR)
            #     print("Tuning BER to",BER)
            # if BER < 2.1e-2:
            #     self.SNR = self.SNR - 0.2
            #     self.ca.SetSnrGaussianNoiseGeneratorConfig(1,snr1=int(self.SNR*2**16),snr2=int(self.SNR*2**16),scale_factor=0)
            #     BER = self.broker.mdio_read_float(0x9050,1)
            #     print("Tuning SNR to",self.SNR)
            #     print("Tuning BER to",BER)
            # if BER > 2.32e-2:
            #     self.SNR = self.SNR + 0.01
            #     self.ca.SetSnrGaussianNoiseGeneratorConfig(1,snr1=int(self.SNR*2**16),snr2=int(self.SNR*2**16),scale_factor=0)
            #     BER = self.broker.mdio_read_float(0x9050,1)
            #     print("Tuning SNR to",self.SNR)
            #     print("Tuning BER to",BER)
            # if BER < 2.28e-2:
            #     self.SNR = self.SNR - 0.01
            #     self.ca.SetSnrGaussianNoiseGeneratorConfig(1,snr1=int(self.SNR*2**16),snr2=int(self.SNR*2**16),scale_factor=0)
            #     BER = self.broker.mdio_read_float(0x9050,1)
            #     print("Tuning SNR to",self.SNR)
            #     print("Tuning BER to",BER)
            if cycle%2:
                print("\r"+"/ Running_Times:{},Running_Temp:{},Pre-fec-BER:{},Post:{},rOSNR:{}".format(round(self.time_last),Case_Temp,round(BER,4),self.Post_accumulated,round(rOSNR_PM,3)),end="",flush=True)
            else:
                print("\r"+"\ Running_Times:{},Running_Temp:{},Pre-fec-BER:{},Post:{},rOSNR:{}".format(round(self.time_last),Case_Temp,round(BER,4),self.Post_accumulated,round(rOSNR_PM,3)),end="",flush=True)
            self.log_file.flush()
if __name__ == '__main__':
    unittest.main()