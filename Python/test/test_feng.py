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
import csv
from chameleon.configuration import Configuration
from chameleon.configurationOld import ConfigurationOld
from chameleon.config import Config
from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api_old import CanopusApi
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC
from chameleon.cdm import CDM
from chameleon.ddm import DDM
from chameleon.apc import APC
from chameleon.ltc import LTC
from chameleon.itla import ITLA
from chameleon.dpin import DPin
from chameleon.log import Log
from chameleon.common import dumpHex
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_file, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.upgrade import Upgrade
from chameleon.version import Version
from chameleon.flash import Flash

# from chameleon.crc32 import DEFAULT_CRC32_INIT_VALUE
# from chameleon.crc32 import CRC32_old
# from chameleon.crc32 import DEFAULT_CRC32_INIT_VALUE_OLD


 

class cfpTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass   
    
    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()
        b.mdio_write_set_ready()        
        #check_module_ready()
                
    def tearDown(self):
        # b.mdio_write_bit(0xb011,14,0)
        # b.mdio_write_bit(0xb012,14,0)
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))                    
        pass

    #反复读取MDIO
    def est_mdioX(self):
        for i in range(1, 100):
            log_file = open("upgrade-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
            log_file.write("Time, version,9000, 9005, 9006, b400\n")
            rx1 = b.get_MDIOX(0xbc01,100000)
            rx1 = str(rx1)
            print(rx1)
            if "pass" not in rx1 :
                break
            
        pass
    
    def est_ZTE_PreTest_stress(self):
        ls= put_into_execl("ZTE_PreTest_stress{}-{}-{}-{}".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")))
        ls[1].writerow(('Get the Module info'))
        ls[1].writerow(('vendor','module_name','module_sn','FW-Version','DSP-Version')) 
        
        #读取厂商
        vendor_str = ''
        for reg in range(0x8021, 0x8021 + 16):
            ret = b.mdio_read(reg)
            vendor_str = vendor_str + chr(ret)
        #读取模块名称
        module_name_str = ''
        for reg in range(0x8034, 0x8034 + 16):
            ret = b.mdio_read(reg)
            module_name_str = module_name_str + chr(ret)

        #读取SN号
        module_sn_str = get_module_sn()
        
        ls[1].writerow((vendor_str,module_name_str,module_sn_str,Version(b),get_mod_dsp_info()))
        ls[1].writerow((' '))

        #TX OFF 
        b.pin_set('TXD', 1)
        time.sleep(1)
        rx_power = ddm.rx_power
        tx_power = ddm.tx_power
        b.pin_set('TXD', 0)
        relTime= check_module_ready("Hardware_tx_disable")
        dspTime= check_dsp_status()
        ls[1].writerow(('operate','tx-power','tx_power','ready time','DSP recover time')) 
        ls[1].writerow(('TXDISABLE',tx_power,rx_power,relTime,dspTime))

        #reset
        b.pin_set('MRST', 0)
        time.sleep(1)
        b.pin_set('MRST', 1)
        relTime= check2_module_ready("Hardware_reset")
        dspTime= check_dsp_status()
        ls[1].writerow(('operate','ready time','DSP recover time')) 
        ls[1].writerow(('RESET',relTime,dspTime))

        #lowpower
        b.pin_set('LPW', 1)
        time.sleep(1)
        b016 = b.mdio_read(0xB016)
        b.pin_set('LPW', 0)
        relTime= check2_module_ready("Hardware_reset")
        dspTime= check_dsp_status()
        ls[1].writerow(('operate','b016','ready time','DSP recover time')) 
        ls[1].writerow(('LowPower',b016,relTime,dspTime))

        #按照有要求，将发送功率降低到-28dbm
        ddm.tx_power = -27

        ls[1].writerow((' '))
        ls[1].writerow(("ID", "TIME","905f(9270 9271)", "b016", "9007", "9009", "ModulePCBATemperature", "ModuleTemperature", "Power consumption", \
            "Tx Power", "Rx Power", "Vol", "ALLALARM", "ALLALARMResult", "ALLLATCH", "ALLLATCHResult", "Host interface#0 TX Pre-FEC BER", "Host interface#1 TX Pre-FEC BER","Host interface#0 TX FEC uncorrected","Host interface#1 TX FEC uncorrected",\
                "Network RX Pre-FEC BER","Network FEC uncorrected", "Host#0_Prbs_Generate" , "Host#1_Prbs_Generate","Host#0_Prbs_error" ,"Host#1_Prbs_error","Network_Prbs_bits" ,"Network_Prbs_error" ,"WaveLength", "CD", "ITLA Case Temperature", "DSP Sensor 1",\
                    "DSP Sensor 2", "DSP Sensor 3", "DSP Sensor 4" ,"ESNRX","ESNRY","OSNRCurrent","OSNRaverage","OSNRminimum","OSNRmaximum","9214","9215")) 
        b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        b.mdio_write(0xb011, 0x0) # open rx generator 
        b.mdio_write(0xb012, 0x7200) # open rx checker
        i = 1
        allAlarm = [ "0xB01D", "0xB01E", "0xB01F", "0xB020","0xB021","0xB050", "0xB100","0xB180", "0xB190", "0xB1A0", "0xB210", "0xB240", "0xB250", "0xB280", "0xB580", "0xB5B0", "0xB600", "0xB650", "0xB651", "0xB680", "0xB690", "0xB6C0", "0xB700", "0xB730"]
        allLatch = [ "0xB022","0xB023","0xB024","0xB025","0xB026", "0xB054", "0xB110", "0xB1A0", "0xB1B0", "0xB1C0", "0xB1D0", "0xB220", "0xB260", "0xB590", "0xB610", "0xB660", "0xB661", "0xB6A0", "0xB710" ]
        for k  in allLatch:
            b.mdio_read(int(k,16))

        while 1:
            print("the time",i,"test")
            allAlarmResult = ''
            allLatchResult = ''
            allAlarmVal = "Pass"
            allLatchVal = "Pass"
            allAlarmFailVal = ""
            allLatchFailVal = ""
            for j  in allAlarm:
                AlarmVal = b.mdio_read(int(j,16))
                if j == '0xB01D':
                    if AlarmVal != 6 and AlarmVal != 2:
                        allAlarmVal = "Fail "
                        allAlarmFailVal = allAlarmFailVal + '0xB01D '
                elif j == '0xB050':
                    if AlarmVal != 32768:
                        allAlarmVal = "Fail"
                        allAlarmFailVal = allAlarmFailVal + '0xB050 '
                elif j == '0xB180':
                    if AlarmVal != 258 and AlarmVal != 0:
                        allAlarmVal = "Fail" 
                        allAlarmFailVal = allAlarmFailVal + '0xB180 '
                elif j == '0xB190':
                    if AlarmVal != 32768:
                        allAlarmVal = "Fail" 
                        allAlarmFailVal = allAlarmFailVal + '0xB190 '
                elif j == '0xB01F':
                    if AlarmVal != 1024 and AlarmVal != 0:
                        allAlarmVal = "Fail" 
                        allAlarmFailVal = allAlarmFailVal + '0xB01F '
                else:
                    if AlarmVal != 0:
                        allAlarmVal = "Fail"
                        allAlarmFailVal = allAlarmFailVal + j + " "
                allAlarmResult = allAlarmResult + str(j) + '=' + str(AlarmVal) + ' '
            allAlarmVal = allAlarmVal + allAlarmFailVal

            for k  in allLatch:
                LatchVal = b.mdio_read(int(k,16))
                if k == '0xB054':
                    if LatchVal != 32768 and LatchVal != 0 :
                        allLatchVal = "Fail "
                        allLatchFailVal = allLatchFailVal + '0xB054 '
                elif k == '0xB023' :
                    if LatchVal != 4 and LatchVal != 0: 
                        allLatchVal = "Fail " 
                        allLatchFailVal = allLatchFailVal + '0xB023 '
                elif k == 'B025' :
                    if LatchVal != 1024 and LatchVal != 0: 
                        allLatchVal = "Fail "   
                        allLatchFailVal = allLatchFailVal + '0xB025 '   
                else:
                    if LatchVal != 0:
                        allLatchVal = 'Fail'
                        allLatchFailVal = allLatchFailVal + k + " "
                allLatchResult = allLatchResult + str(k) + '=' + str(LatchVal) + ' '
            allLatchVal = allLatchVal + allLatchFailVal

            b.mdio_write_bit(0x905f, 0, 1) # clear network
            b.mdio_write_bit(0x9270, 0, 1) # clear host interface #0
            b.mdio_write_bit(0x9271, 0, 1) # clear host interface #1
            PowerConsumption = b.btn_get_cfpv() * b.current
            hostTemperature = b.mdio_read(0x901B) / 255
            ModuleTemperature = b.mdio_read(0xB02F) / 255


            time.sleep(5)
            ls[1].writerow((i, time.strftime("%Y%m%d%H%M%S"), 1, b.mdio_read(0xb016), \
                b.mdio_read(0x9007), b.mdio_read(0x9009), hostTemperature, ModuleTemperature, PowerConsumption, (b.mdio_read(0xB4A0) - 65535) / 100, \
                    (b.mdio_read(0xB4E0) - 65535) /100, b.mdio_read(0xB030) / 1000, allAlarmResult, allAlarmVal,allLatchResult, allLatchVal, b.mdio_read_float(0x9292, Broker.BIG_ENDIAN), \
                        b.mdio_read_float(0x9294, Broker.BIG_ENDIAN), b.mdio_read_uint32(0x9272, Broker.BIG_ENDIAN), b.mdio_read_uint32(0x9274, Broker.BIG_ENDIAN),b.mdio_read_float(0x9050, Broker.BIG_ENDIAN),  b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN), \
                            b.mdio_read_uint64(0x9040, Broker.BIG_ENDIAN),b.mdio_read_uint64(0x9048, Broker.BIG_ENDIAN),b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN),b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),\
                                (b.mdio_read(0xB450)+b.mdio_read(0xB460)/20000), (b.mdio_read(0xB860)*2**16+b.mdio_read(0xB870)), b.mdio_read(0x9094) / 256 ,\
                               b.mdio_read(0x9090) / 256 , b.mdio_read(0x9091) / 256 ,b.mdio_read(0x9092) / 256 ,b.mdio_read(0x9093) / 256 ,\
                                  b.mdio_read(0x905C), b.mdio_read(0x905D),b.mdio_read(0xBA00)*0.1,b.mdio_read(0xBA10)*0.1,b.mdio_read(0xBA20)*0.1,\
                                     b.mdio_read(0xBA20)*0.1,b.mdio_read(0x9214),b.mdio_read(0x9215), ))
            i = i + 1
            if i > 17000:
                break
            ls[0].flush()

                
        


    def est_temp(self):
        print(' start the test of mdio write')
        for i in range(1,35):
            b.mdio_write_nowait(0xb400, i*10)
            print('set channel',i*10)
        print('the setting is over')
        print('start to get channel')
        print('over')
        # for i in range(1800):
        #     realval= b.mdio_read(0xb400)
        #     chanid= realval&0x7ff
        #     print("Test mdio channel id is : %d" %chanid)
        #     print('the itla channel id is :',itla.channel)
        #     time.sleep(1)

    

        


    def est_temp2(self):
        print('check the optical output is low')
        testresult = 1
        for i in range(30):
            if testresult == 0:
                break
            print('the ',i+1,'time test')
            module_hardware_reset()
            readyTime= check_module_ready("reset ready time")
            time.sleep(30)
            ddm.tx_power = -1
            # begtime = time.time()
            # recover_time = get_laser_abc_abc_dsp_time(begtime)
            # print(recover_time)
            time.sleep(1)
            for i in range(1,30):
                val9007 = b.mdio_read(0x9007)
                val9008 = b.mdio_read(0x9008)
                B4e0 = ctypes.c_short(b.mdio_read(0xB4e0)).value/100
                if val9007 != 255 or val9008 != 31 or B4e0 < -30:
                    testresult = 0
                    print('val9007:',val9007,'val9008:',val9008,'B4e0:',B4e0)
                time.sleep(1)
             
            
            
            time.sleep(1)





              



    def est_try_run_die(self):
        ver = Version(b)            
        for cycle in range(100):
            print('cycle=', cycle)
            print(ver)
            upgrade = Upgrade(b)
            current_image = upgrade.ReadCurrentImage()
            if current_image == 'A':
                image = 'B'
            else:
                image = 'A'

            print('try run:', image)
            images = {'A':3, 'B':4}        
            b.mdio_write_bits(0xB04D, 0b1111 << 12, images[image] << 12)            
            time.sleep(5)    
            for _ in range(5):
                print('b051.15-14=', b.mdio_read(0xb051) >> 14, 'b050=', b.mdio_read(0xb050) >> 15 & 1, 'b016', hex(b.mdio_read(0xb016)), '905a=', hex(b.mdio_read(0x905a)))
                self.assertEqual(b.mdio_read(0xb050) >> 15 & 1, 1)
                time.sleep(0.5)
            time.sleep(random.randint(0,10))




    def est_DDM_stress(self):
        print('let us start DDM stress test')
        ls= put_into_execl("DDMDtress")
        ls[1].writerow(("times","time","laser_tec_tx_temperature","laser_tec_rx_temperature","laser_case_temperatures","laser_rx_power",\
                "laser_rx_bias_current_90c8","laser_rx_bias_current_B360","laser_rx_bias_current_B370","module_tx_power_B4A0","module_tx_power_B330","module_rx_power_B4E0",\
            "module_rx_power_B350","module_case_temperature","module_power_supply","module_SIOP","DSP_temperature_9090","DSP_temperature_9091","DSP_temperature_9092","DSP_temperature_9093",'TEC_temperature', 'tx_voa(v)', 'rx_voa(v)', 'PI_XI(v)', \
                'PI_YI', 'PI_XQ', 'PI_YQ', 'GA_XI', 'GA_YI', 'GA_XQ', 'GA_YQ','OA_XI', 'OA_XQ', 'OA_YI', 'OA_YQ', 'DRV_4V_DAC',\
                     'ITLA_AGE', 'DSP_mse_hi_dB', 'DSP_mse_hq_dB', 'DSP_mse_vi_dB', 'DSP_mse_vq_dB', 'DSP_amplitude_hi(v)', \
                         'DSP_amplitude_hq(v)', 'DSP_amplitude_vi(v)', 'DSP_amplitude_vq(v)', 'DSP_AGC_gain_hi(v)', \
                             'DSP_AGC_gain_hq(v)', 'DSP_AGC_gain_vi(v)', 'DSP_AGC_gain_vq(v)', 'CDM_gain_XI', 'CDM_gain_XQ', \
                                 'CDM_gain_YI', 'CDM_gain_YQ', 'CDM_peak_detector_XI', 'CDM_peak_detector_XQ',\
                                      'CDM_peak_detector_YI', 'CDM_peak_detector_YQ', 'ABC_stage_all', 'PH_XI_DAC', 'PH_XQ_DAC', 'PH_XP_DAC', 'PH_YI_DAC', 'PH_YQ_DAC', 'PH_YP_DAC')) 
       
       
        for i in range(2000):
            print('the ',i+1,'time test')
            PH_XI_DAC = Aout(b,'PH_XI_DAC').aval
            PH_XQ_DAC = Aout(b,'PH_XQ_DAC').aval
            PH_XP_DAC = Aout(b,'PH_XP_DAC').aval
            PH_YI_DAC = Aout(b,'PH_YI_DAC').aval
            PH_YQ_DAC = Aout(b,'PH_YQ_DAC').aval
            PH_YP_DAC = Aout(b,'PH_YP_DAC').aval
            laser_tec_tx_temperature = ctypes.c_short(b.mdio_read(0xB340)).value / 256
            laser_tec_rx_temperature = ctypes.c_short(b.mdio_read(0xB380)).value / 256
            laser_case_temperatures = ctypes.c_short(b.mdio_read(0x9094)).value / 256
            laser_rx_power = ctypes.c_short(b.mdio_read(0xB390)).value / 100
            laser_rx_bias_current_90c8 = ctypes.c_short(b.mdio_read(0x90C8)).value/ 10000
            laser_rx_bias_current_B360 = b.mdio_read(0xB360) / 10000
            laser_rx_bias_current_B370 = b.mdio_read(0xB370) / 10000
            module_tx_power_B4A0 = ctypes.c_short(b.mdio_read(0xB4A0)).value / 100
            module_tx_power_B330 = ctypes.c_short(b.mdio_read(0xB330)).value / 100
            module_rx_power_B4E0 = ctypes.c_short(b.mdio_read(0xB4E0)).value / 100
            module_rx_power_B350 = b.mdio_read(0xB350) / 10
            module_case_temperature = ctypes.c_short(b.mdio_read(0xB02f)).value / 256
            module_power_supply = b.mdio_read(0xB030) / 1000 
            module_SIOP = ctypes.c_short(b.mdio_read(0xB5cf)).value / 100
            DSP_temperature_9090 =  ctypes.c_short(b.mdio_read(0x9090)).value / 256
            DSP_temperature_9091 =  ctypes.c_short(b.mdio_read(0x9091)).value / 256
            DSP_temperature_9092 =  ctypes.c_short(b.mdio_read(0x9092)).value / 256
            DSP_temperature_9093 =  ctypes.c_short(b.mdio_read(0x9093)).value / 256

            #以下为1020d26版本新增加的DDM监控
            TEC_temperature = ctypes.c_short(b.mdio_read(0x901C)).value /256
            tx_voa =  b.mdio_read(0x92B0) / 1000
            rx_voa =  b.mdio_read(0x92B1) / 1000
            PI_XI =   b.mdio_read(0x92B2) / 1000
            PI_YI =   b.mdio_read(0x92B3) / 1000
            PI_XQ =   b.mdio_read(0x92B4) / 1000
            PI_YQ =   b.mdio_read(0x92B5) / 1000
            GA_XI =   b.mdio_read(0x92B6) / 1000
            GA_YI =   b.mdio_read(0x92B7) / 1000
            GA_XQ =   b.mdio_read(0x92B8) / 1000
            GA_YQ =   b.mdio_read(0x92B9) / 1000
            OA_XI =   b.mdio_read(0x92BA) / 1000
            OA_XQ =   b.mdio_read(0x92BB) / 1000
            OA_YI =   b.mdio_read(0x92BC) / 1000
            OA_YQ =   b.mdio_read(0x92BD) / 1000
            DRV_4V_DAC =   b.mdio_read(0x92BE) / 1000
            ITLA_AGE =   b.mdio_read(0x92BF) / 1000
            DSP_mse_hi_dB =  ctypes.c_short(b.mdio_read(0x92C0)).value /100
            DSP_mse_hq_dB =   ctypes.c_short(b.mdio_read(0x92C1)).value /100
            DSP_mse_vi_dB =   ctypes.c_short(b.mdio_read(0x92C2)).value /100
            DSP_mse_vq_dB =   ctypes.c_short(b.mdio_read(0x92C3)).value /100
            DSP_amplitude_hi =   b.mdio_read(0x92C4) / 1000
            DSP_amplitude_hq =   b.mdio_read(0x92C5) / 1000
            DSP_amplitude_vi =   b.mdio_read(0x92C6) / 1000
            DSP_amplitude_vq =   b.mdio_read(0x92C7) / 1000
            DSP_AGC_gain_hi =   b.mdio_read(0x92C8) / 1000
            DSP_AGC_gain_hq =   b.mdio_read(0x92C9) / 1000
            DSP_AGC_gain_vi =   b.mdio_read(0x92CA) / 1000
            DSP_AGC_gain_vq =   b.mdio_read(0x92CB) / 1000
            CDM_gain_XI =    b.mdio_read(0x92CC)
            CDM_gain_XQ =   b.mdio_read(0x92CD)
            CDM_gain_YI =   b.mdio_read(0x92CE)
            CDM_gain_YQ =   b.mdio_read(0x92CF)
            CDM_peak_detector_XI =   b.mdio_read(0x92D0)
            CDM_peak_detector_XQ =   b.mdio_read(0x92D1)
            CDM_peak_detector_YI =   b.mdio_read(0x92D2)
            CDM_peak_detector_YQ =   b.mdio_read(0x92D3)
            ABC_stage_all =   b.mdio_read(0x92D4)
            PH_XI_DAC =   b.mdio_read(0xB3A0) / 500
            PH_XQ_DAC =   b.mdio_read(0xB3B0) / 500
            PH_XP_DAC =   b.mdio_read(0xB3C0) / 500
            PH_YI_DAC =   b.mdio_read(0xB3D0) / 500
            PH_YQ_DAC =   b.mdio_read(0xB3E0) / 500
            PH_YP_DAC =   b.mdio_read(0xB3F0) / 500
        
            

            ls[1].writerow((time.strftime("%Y%m%d%H%M%S"),i+1,laser_tec_tx_temperature,laser_tec_rx_temperature,laser_case_temperatures,laser_rx_power,\
                laser_rx_bias_current_90c8,laser_rx_bias_current_B360,laser_rx_bias_current_B370,module_tx_power_B4A0,module_tx_power_B330,module_rx_power_B4E0,\
            module_rx_power_B350,module_case_temperature,module_power_supply,module_SIOP,DSP_temperature_9090,DSP_temperature_9091,DSP_temperature_9092,DSP_temperature_9093,\
                TEC_temperature, tx_voa, rx_voa, PI_XI, \
                PI_YI, PI_XQ, PI_YQ, GA_XI, GA_YI, GA_XQ, GA_YQ,OA_XI, OA_XQ, OA_YI, OA_YQ, DRV_4V_DAC,\
                     ITLA_AGE, DSP_mse_hi_dB, DSP_mse_hq_dB, DSP_mse_vi_dB, DSP_mse_vq_dB, DSP_amplitude_hi, \
                         DSP_amplitude_hq, DSP_amplitude_vi, DSP_amplitude_vq, DSP_AGC_gain_hi, \
                             DSP_AGC_gain_hq, DSP_AGC_gain_vi, DSP_AGC_gain_vq, CDM_gain_XI, CDM_gain_XQ, \
                                 CDM_gain_YI, CDM_gain_YQ, CDM_peak_detector_XI, CDM_peak_detector_XQ,\
                                      CDM_peak_detector_YI, CDM_peak_detector_YQ, ABC_stage_all, PH_XI_DAC, PH_XQ_DAC, PH_XP_DAC, PH_YI_DAC, PH_YQ_DAC, PH_YP_DAC))
            ls[0].flush()
        
            

    #check the prbs and fec mdio dsp api
    def est_PRBS_fec(self):
        

        # b.mdio_write_bit(0x905f, 0, 1) # clear network
        # b.mdio_write_bit(0x9270, 0, 1) # clear host interface #0
        # b.mdio_write_bit(0x9271, 0, 1) # clear host interface #1
        # time.sleep(1)
        
        for i in range(0, 5):
            print('time',i)
            print('PRBS')
            

            cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
            chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
            cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,1)
            chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)
            print('network bit ,b5d0 =',b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN),'DSP=',(cha_ingr_prbs['accum_prbs_bit_count'] + chc_ingr_prbs['accum_prbs_bit_count']))
            print('network error ,b5d4 =',b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),'DSP=',(cha_ingr_prbs['accum_prbs_error_count'] + chc_ingr_prbs['accum_prbs_error_count']))
            print('-------------')
            print('host#1 bit ,9040 =',b.mdio_read_uint64(0x9040, Broker.BIG_ENDIAN),'DSP=',cha_egr_prbs['accum_prbs_bit_count'])
            print('host#2 bit ,9048 =',b.mdio_read_uint64(0x9048, Broker.BIG_ENDIAN),'DSP=',chc_egr_prbs['accum_prbs_bit_count'])
            print('host#1 error ,9044 =',b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),'DSP=',cha_egr_prbs['accum_prbs_error_count'])
            print('host#2 error ,904c =',b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),'DSP=',chc_egr_prbs['accum_prbs_error_count'])
            print('-------------')
            print('-------------')
            print('FEC')

            cha_egr = dsp.get_error_correction_statistics(0, 2)
            chc_egr = dsp.get_error_correction_statistics(2, 2)
            cha_ingr = dsp.get_error_correction_statistics(0, 1)
            chc_ingr = dsp.get_error_correction_statistics(2, 1)
            print('network bit ,B5CB =',b.mdio_read_uint64(0xB5CB, Broker.BIG_ENDIAN),'DSP=',(cha_ingr['accum_bit_count'] + chc_ingr['accum_bit_count']))
            print('network correted error ,b5c0 =',b.mdio_read(0xb5c0) << 32 | b.mdio_read(0xb5c1) << 16 | b.mdio_read(0xb5c2),'DSP=',(cha_ingr['accum_corrected_error_count'] + chc_ingr['accum_corrected_error_count']))
            print('network #1 ber  ,9070 =',b.mdio_read_float(0x9070, Broker.BIG_ENDIAN),'count=',(cha_ingr['accum_corrected_error_count'] / cha_ingr['accum_bit_count']))
            print('network #1 ber  ,9050 =',b.mdio_read_float(0x9050, Broker.BIG_ENDIAN),'count=',(chc_ingr['accum_corrected_error_count'] / chc_ingr['accum_bit_count']))
            print('network uncorrect count ,B5CB =',b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),'DSP=',(cha_ingr['accum_uncorrected_codeword_count'] + chc_ingr['accum_uncorrected_codeword_count']))
            print('-------------')
            print('host#1 bit ,9030 =',b.mdio_read_uint64(0x9030, Broker.LITTLE_ENDIAN),'DSP=',cha_egr['accum_bit_count'])
            print('host#2 bit ,9038 =',b.mdio_read_uint64(0x9038, Broker.LITTLE_ENDIAN),'DSP=',chc_egr['accum_bit_count'])
            print('host#1 correted error ,9034 =',b.mdio_read_uint64(0x9034, Broker.LITTLE_ENDIAN),'DSP=',cha_egr['accum_corrected_error_count'])
            print('host#2 correted error ,903c =',b.mdio_read_uint64(0x903c, Broker.LITTLE_ENDIAN),'DSP=',chc_egr['accum_corrected_error_count'])
            print('host#1 uncorrect count ,906e =',b.mdio_read(0x906e),'DSP=',cha_egr['accum_uncorrected_codeword_count'])
            print('host#2 uncorrect count ,906f =',b.mdio_read(0x906f),'DSP=',chc_egr['accum_uncorrected_codeword_count'])
            print('-------------')
            print('-------------')
            print('-------------')
            # print('unframe prbs host')
            # print('host lane 3 bit ,906f(all) =',b.mdio_read_exponent_mantissa(0xB039),'DSP=',ca.GetHostUnframedTestPatternCheckerStatistics(3)['bit_count'] )
            # print('host lane 3 error ,906f(all) =',b.mdio_read_exponent_mantissa(0xb633),'DSP=',ca.GetHostUnframedTestPatternCheckerStatistics(3)['error_count']  )
            print(' ')
            print(' ')
            


       

    def est_CD_CHECK(self):
        
        BeginTime= time.time()
        ls= put_into_execl(CDCheck)
        ls[1].writerow(("ID","CurrentCD","AverageCD","MininumCD","MaximunCD",)) 
        for i in range(1, 10000):
            CurrentCD = ctypes.c_int32(b.mdio_read(0xb800) << 16 | b.mdio_read(0xb810)).value
            AverageCD = ctypes.c_int32(b.mdio_read(0xb820) << 16 | b.mdio_read(0xb830)).value
            MininumCD = ctypes.c_int32(b.mdio_read(0xb840) << 16 | b.mdio_read(0xb850)).value
            MaxinumCD = ctypes.c_int32(b.mdio_read(0xb860) << 16 | b.mdio_read(0xb870)).value
            ls[1].writerow((i,CurrentCD ,AverageCD ,MininumCD ,MaxinumCD ))  
            print("the time",i,CurrentCD ,AverageCD ,MininumCD ,MaxinumCD)
            if CurrentCD < 0 or AverageCD <0 or MininumCD < 0 or MaxinumCD < 0 :
                break

            time.sleep(5)
            
           
            
        
        



    def est_mdio(self):
        for i in range(1, 100):
            
            rx1 = b.get_MDIOX(0xbc01,100000)
            rx1 = str(rx1)
            print(rx1)
            if "pass" not in rx1 :
                break
            
        pass
    

    def est_LowPowerTime(self):
        for i in range(1, 100):
            
            rx1 = b.get_MDIOX(0xbc01,100000)
            rx1 = str(rx1)
            print(rx1)
            if "pass" not in rx1 :
                break
            
        pass

    def est_connect_reset(self):
        ls= put_into_execl("_Reset_Connect_operate")
        ls[1].writerow(("ID", "DUT1_READY_TIME", "DSP1_LOCKING", "DSP2_LOCKING", "DUT1_PRE_FEC", "DUT2_PRE_FEC", "dut1_post_fec", "dut2_post_fec"))
        for ii in range(200):
            print("Do %d times test"%ii)
            b2.MOD_RSTn = 0
            time.sleep(1)
            b2.MOD_RSTn = 1
            time.sleep(0.1)
            BeginTime= time.time()
            while True:
                if  b2.mdio_read(0xB016) == 0x20:
                    ReadyTime= time.time()-BeginTime
                    print ("DUT2 ready time ", ReadyTime)
                    break
                else:
                    time.sleep(0.1)
            start_ticks=time.time()    
            while True:
                if  dsp.get_ism_status()==255:
                    dsp1spt= time.time() - start_ticks
                    print ("DUT1_DSP be locked need", dsp1spt)
                    break
                if (time.time() - start_ticks) >180:
                    raise ValueError("DUT1_DSP can't be locked in 3 min after DUT2 Reset")                
            while True:        
                if  dsp2.get_ism_status()==255:
                    dsp2spt= time.time() - start_ticks
                    print ("DUT2_DSP be locked need", dsp2spt)
                    break
                if (time.time() - start_ticks) >180:
                    raise ValueError("DUT2_DSP can't be locked in 3 min after DUT2 Reset")
            # Retrieve BER
            time.sleep(1)
            for i in range(5):
                if b.mdio_read(0x901e) % 2 == 1:
                    b_9070 = b.mdio_read(0x9070).to_bytes(2, 'little')
                    b_9071 = b.mdio_read(0x9071).to_bytes(2, 'little')
                    dut1_pre_fec = struct.unpack('<f', b_9071 + b_9070)[0]
                    dut1_post_fec= b.mdio_read(0xb5c3)*2**16+b.mdio_read(0xb5c4)
                else:
                    print ("dut1 901e value", b.mdio_read(0x901e))
                    raise ValueError("DUT1_DUT Pre-fec is zero")
            for i in range(5):
                if b.mdio_read(0x901e) % 2 == 1:
                    b_9070 = b2.mdio_read(0x9070).to_bytes(2, 'little')
                    b_9071 = b2.mdio_read(0x9071).to_bytes(2, 'little')
                    dut2_pre_fec = struct.unpack('<f', b_9071 + b_9070)[0]
                    dut2_post_fec= b2.mdio_read(0xb5c3)*2**16+b2.mdio_read(0xb5c4)
                else:
                    print ("dut2 901e value", b2.mdio_read(0x901e))
                    raise ValueError("DUT2_DUT Pre-fec is zero")                       
            ls[1].writerow((ii, ReadyTime, dsp1spt, dsp2spt, dut1_pre_fec, dut2_pre_fec,dut1_post_fec,dut2_post_fec))
      
    def est_upgrade(self):
        filenames = [
            '../../FVT/cfg/version/chameleon-merged-fw-20d2a.bin',
        #    '../../FVT/cfg/version/chameleon-merged-fw-20d1e.bin',
        ]
        for i in range(0, 50):
            print(i,"time upgrade")
            for filename in filenames:
                print(filename)
                self.upgrade_fw(filename)
        pass
    

    def test_6PowerOFF_Stress(self):
        log_file = open("PowerOFF_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, laser recover time, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power,  Host#0_fec_bits,Host#1_fec_bits,Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_bits,Host#1_Prbs_bits,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_fec_bits,Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_bits,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215," \
                        "register2414DC,DSP,caseTemp,9008,9009,lasercasetemp,lasertectemp,VCC,\n")
        log_sum_file = open("PowerOFF_stress_sum_{}-{}-{}-{}.csv".format(get_module_sn(), get_module_dsp(), get_module_fw(),
                                                                time.strftime("%Y%m%d%H%M%S")), 'w')
        log_sum_file.write("cycle, ready_time,0x9321\n")
        log_sum_file.flush()
        for j in range(1000):
            
            print ("begin to %d rounds POWEROFF test"%j)
            b.btn_set_cfpwroff(1)
            time.sleep(2)
            b.btn_set_cfpwroff(0)
            readyTime= check_module_ready("lowpower ready time")
            log_sum_file.write("{},{},{}\n".format(
                j,
                readyTime,
                b.mdio_read(0x9321),
            ))
            log_sum_file.flush()

            begtime = time.time()
            recover_time = get_laser_abc_abc_dsp_time(begtime)
            enablelaser = recover_time[0]
            enableABC= recover_time[1]
            enableAPC= recover_time[2]

            dspTime= recover_time[3]
             
            check_MDIO_Ready_ForWrite()

            #在进入ready后，打开大环回，打开两个check和host侧的generator
            b.mdio_write(0x9f02, 0x70E0)
            b.mdio_write(0xB011,0)
            b.mdio_write(0xB012, 0x7000)
            #3秒读一次数据，这里将PM设置为6秒
            b.mdio_write(0xB00B, 0x50)
            time.sleep(12)
            

            Error0Time = check_register_error0()
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            ber3(log_file, j, chanid,readyTime, enablelaser,enableABC,enableAPC,dspTime,Error0Time)


    def est_5upgrade(self):
        filenames = [
            '../../FVT/cfg/version/MERGE_1020d22_o_dsp.bin',
            '../../FVT/cfg/version/MERGE_20d3f_w_dsp_17_4_1.bin',
        ]
        
        log_file = open("Upgrade_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Times, time, upgradefle,fileFWVersion,fileDSPVersion, moduleFWVersion, moduleDSPVersion,check\n")
        for i in range(1, 200):
            checkresult = "Fail"
            print(i,"time upgrade")
            filename = filenames[random.randint(0,1)]
            print(filename)

            moduleDSPVERSION = get_module_dsp()
            moduleFWVERSION = get_module_fw()
            alist = get_dsp_fw_version_from_upgradefile(filename)
            targetFWVERSION = alist[0]
            targetDSPVERSION = alist[1]
            if targetDSPVERSION == 'none' :
                targetDSPVERSION = moduleDSPVERSION
            elif  targetDSPVERSION <= moduleDSPVERSION:
                print("erase DSP")
                dsp_erase('A')
                time.sleep(5)
                dsp_erase('B')
                time.sleep(5)
            self.upgrade_fw(filename)
            check_module_ready()
            #读取升级后的FW和DSP版本是否符合预期
            if get_module_dsp() == targetDSPVERSION and get_module_fw() == targetFWVERSION:
                checkresult = "Pass"

            
            log_file.write('{},{},{},{},{},{},{},{}\n'.format(i, time.strftime("%Y%m%d%H%M%S") ,filename,targetFWVERSION,targetDSPVERSION,get_module_fw(),get_module_dsp(),checkresult))
            log_file.flush()
            
        pass


    def upgrade_fw(self, filename):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)
        status = upgrade.start()
        self.assertEqual(status, 'Success!')   
        print('start Success')
            
        status = upgrade.download(filename)    
        self.assertEqual(status, 'Success!')   
        print('download Success!')
        
        status = upgrade.complete()
        self.assertEqual(status, 'Success!')   
        print('complete Success!')
        
        # test begin hehbtest
        #return
        # test end
                         
        current_image = upgrade.ReadCurrentImage()
        if current_image == 'A':
            run_image = 'B'
        else:
            run_image = 'A'
            
        status = upgrade.run_image(run_image)
        self.assertEqual(status, 'Success!')   
        print('run_image Success!', run_image)
        
        status = upgrade.commit(run_image)
        self.assertEqual(status, 'Success!')   
                        
        print('Upgrade done, time: {:.3f} s'.format(time.time() - upgrade_epoch))


    def upgrade_activate(self):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)
        current_image = upgrade.ReadCurrentImage()
        if current_image == 'A':
            run_image = 'B'
        else:
            run_image = 'A'
            
        status = upgrade.run_image(run_image)
        self.assertEqual(status, 'Success!')   
        print('run_image Success!', run_image)
        
        status = upgrade.commit(run_image)
        self.assertEqual(status, 'Success!')   
                        
        print('Upgrade done, time: {:.3f} s'.format(time.time() - upgrade_epoch))

    def est_upgrade_activate(self):
        
        for i in range(0, 200):
            print("i=", i)
            self.upgrade_activate()
            check_module_ready()


    def est_4LowPower_Stress(self):
        log_file = open("LowPower_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, laser recover time, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power,  Host#0_fec_bits,Host#1_fec_bits,Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_bits,Host#1_Prbs_bits,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_fec_bits,Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_bits,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215," \
                        "register2414DC,DSP,caseTemp,9008,9009,lasercasetemp,lasertectemp,VCC,\n")
        for j in range(100):
            
            print ("begin to %d rounds LowPower test"%j)
            b.pin_set('LPW', 1)
            check_module_low_power()
            b.pin_set('LPW', 0)
            readyTime= check_module_ready("lowpower ready time")
            
            

            begtime = time.time()
            recover_time = get_laser_abc_abc_dsp_time(begtime)
            enablelaser = recover_time[0]
            enableABC= recover_time[1]
            enableAPC= recover_time[2]

            dspTime= recover_time[3]
             
            check_MDIO_Ready_ForWrite()

            #在进入ready后，打开大环回，打开两个check和host侧的generator
            b.mdio_write(0x9f02, 0x70E0)
            b.mdio_write(0xB011,0)
            b.mdio_write(0xB012, 0x7000)
            #3秒读一次数据，这里将PM设置为6秒
            b.mdio_write(0xB00B, 0x50)
            time.sleep(12)
            

            Error0Time = check_register_error0()
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            ber3(log_file, j, chanid,readyTime, enablelaser,enableABC,enableAPC,dspTime,Error0Time)


    def est_ZTE_HOST_ERROR_test(self):
        log_file = open("ZTE_HOST_ERROR-{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, resettime,9214,9215,frame0ber,frame1ber,frame0error,frame1error\n")
        for j in range(100):
            
            print ("begin to %d rounds reset test"%j)
            module_hardware_reset()
            readyTime= check_module_ready("reset ready time")
            check_MDIO_Ready_ForWrite()
            b.mdio_write(0x9F02,0x70E0)
            time.sleep(10)
            val9214 = b.mdio_read(0x9214)
            val9215 = b.mdio_read(0x9215)
            check_MDIO_Ready_ForWrite()
            b.mdio_write_bit(0x9270,0,1)
            b.mdio_write_bit(0x9271,0,1)
            time.sleep(2)
            
            starttime = time.time()
            while True:
                log_file.write('{},{},{},{},{},{},{},{},{}\n'.format(
                    time.strftime("%Y%m%d%H%M%S"),
                    j,
                    readyTime,
                    val9214,
                    val9215,
                    b.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
                    b.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
                    b.mdio_read_uint32(0x9272, Broker.BIG_ENDIAN),
                    b.mdio_read_uint32(0x9274, Broker.BIG_ENDIAN),

                ))
                time.sleep(0.5)
                log_file.flush()
                if time.time() - starttime > 1800:
                    break
            

    def est_3hardware_reset(self):
        log_file = open("reset_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime,laser recover time, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power,  Host#0_fec_bits,Host#1_fec_bits,Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_bits,Host#1_Prbs_bits,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_fec_bits,Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_bits,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215," \
                        "register2414DC,DSP,caseTemp,9008,9009,lasercasetemp,lasertectemp,VCC,\n")
        for j in range(500):
            
            print ("begin to %d rounds reset test"%j)
            module_hardware_reset()
            readyTime= check_module_ready("reset ready time")
            
            
            

            begtime = time.time()
            recover_time = get_laser_abc_abc_dsp_time(begtime)
            enablelaser = recover_time[0]
            enableABC= recover_time[1]
            enableAPC= recover_time[2]

            dspTime= recover_time[3]
            #在进入ready后，打开大环回，打开两个check和host侧的generator
            b.mdio_write(0x9f02, 0x70E0)
            b.mdio_write(0xB011,0)
            b.mdio_write(0xB012, 0x7000) 
            check_MDIO_Ready_ForWrite()
            #3秒读一次数据，这里将PM设置为6秒
            b.mdio_write(0xB00B, 0x50)
            time.sleep(12)

            Error0Time = check_register_error0()
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            ber3(log_file, j, chanid,readyTime, enablelaser,enableABC,enableAPC,dspTime,Error0Time)                    

    def est_2hardware_Tx_disable(self):
        log_file = open("TXDisable_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, laser recover time, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power,  Host#0_fec_bits,Host#1_fec_bits,Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_bits,Host#1_Prbs_bits,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_fec_bits,Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_bits,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215," \
                        "register2414DC,DSP,caseTemp,9008,9009,lasercasetemp,lasertectemp,VCC,\n")
        #大环回，打开两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)
        #3秒读一次数据，这里将PM设置为6秒
        b.mdio_write(0xB00B, 0x50)
        for j in range(1000):
            
            print ("begin to %d rounds TX Dis test"%j)
            print ("Begin to module2 tx disable and enable!")
            b.pin_set('TXD', 1)
            time.sleep(1)
            b.pin_set('TXD', 0)
            readyTime= 0
            begtime = time.time()
            #time.sleep(2)
            recover_time = get_laser_abc_abc_dsp_time(begtime)
            enablelaser = recover_time[0]
            enableABC= recover_time[1]
            enableAPC= recover_time[2]

            dspTime= recover_time[3]
            
            
            time.sleep(12)
            Error0Time = check_register_error0()
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            
            ber3(log_file, j, chanid,readyTime, enablelaser,enableABC,enableAPC,dspTime,Error0Time)

        
    def est_1sw_channel(self):
        log_file = open("Channel_Switch_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, Laser revocer time,ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power,  Host#0_fec_bits,Host#1_fec_bits,Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_bits,Host#1_Prbs_bits,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_fec_bits,Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_bits,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215," \
                        "register2414DC,DSP,caseTemp,9008,9009,lasercasetemp,lasertectemp,VCC\n")
        #大环回，打开两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b.mdio_write(0xB00B, 0x50)

        firstval= b.mdio_read(0xb4a0)
        print ("target output power:", (firstval-65535)/100)
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Current channel id is : %d" %chanid)
        print("Begin to switch wavelength") 
        pre_val =1
        starttime = time.time()       
        for j in range(500):
            # #这里设置循环运行的时间，单位为秒。43200就是12个小时
            # if time.time() - starttime > 43200 :
            #     break

            print ("begin to %d rounds test"%j)
            val= random.randint(40961, 41721)
            #val= random.randint(40561, 41721)
            #val = 40960 + j
            # if j%2 == 0:
            #     val= random.randint(40961, 41061)
            # else:
            #     val= random.randint(41621, 41721)

            walval= int(hex(val), 16)
            print(pre_val, walval)
            if int(pre_val) == int(walval):
                continue
            begtime = time.time()
            b.mdio_write(0xb400, walval)
            time.sleep(2)
            realval= b.mdio_read(0xb400)
            chanid= realval&0x7ff
            print("Test channel id is : %d" %chanid)
            #relTime= check_module_ready("Hardware_channel_switch")
            readyTime = 0
            recover_time = get_laser_abc_abc_dsp_time(begtime)
            enablelaser = recover_time[0]
            enableABC= recover_time[1]
            enableAPC= recover_time[2]

            dspTime= recover_time[3]
            
            Error0Time = check_register_error0()
            
            
            ber3(log_file, j, chanid,readyTime, enablelaser,enableABC,enableAPC,dspTime,Error0Time)
            if enablelaser == -1 or enableABC == -1 or  enableAPC == -1 or dspTime == -1 :
                print('wahaha,there is an issue on testing ,we should stop it and close abc,apc')
                abc.service = 0
                apc.service = 0
                break

            


    def est_connect_sw_channel(self):
        log_file = open("Connect_Channel_Switch_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power, Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215,90B7,90B9," \
                        "register2414DC,DSP,caseTemp,9008,9009,ABC Revover Time2,APC Revover Time2,DSP Revover Time2, PRBS line error Time2," \
            "DDM_TX_Power2, DDM_RX_Power2, Host#0_Pre-fec_Ber2,Host#1_Pre-fec_Ber2,Host#0_Post_Fec2,Host#1_Post_Fec2,Host#0_Prbs_error2,Host#1_Prbs_error2,"\
             "Network_Pre-fec_Ber2,Network_Post_Fec2,Network_Prbs_error2,ESNRX2,ESNRY2,OSNRCurrent2,OSNRaverage2,OSNRminimum2,OSNRmaximum2,9214,92152,90B72,90B92," \
                        "register2414DC2,DSP2,caseTemp2,90082,90092,\n")
        #大环回，打开两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b.mdio_write(0xB00B, 0x50)


        #大环回，打开模块2的两个check和host侧的generator
        b2.mdio_write(0x9f02, 0x7000)
        b2.mdio_write(0xB011,0)
        b2.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b2.mdio_write(0xB00B, 0x50)

        firstval= b.mdio_read(0xb4a0)
        print ("target output power:", (firstval-65535)/100)
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Current channel id is : %d" %chanid)
        print("Begin to switch wavelength") 
        pre_val =1
        starttime = time.time()       
        for j in range(700):
            # #这里设置循环运行的时间，单位为秒。43200就是12个小时
            # if time.time() - starttime > 43200 :
            #     break

            print ("begin to %d rounds test"%j)
            val= random.randint(40961, 41721)
            #val= random.randint(40561, 41721)
            #val = 40960 + j
            walval= int(hex(val), 16)
            print(pre_val, walval)
            if int(pre_val) == int(walval):
                continue
            begtime = time.time()
            b.mdio_write(0xb400, walval)
            b2.mdio_write(0xb400, walval)
            realval= b.mdio_read(0xb400)
            chanid= realval&0x7ff
            print("Test channel id is : %d" %chanid)
            #relTime= check_module_ready("Hardware_channel_switch")
            readyTime = 0
            enableABC= check_register_ABC(begtime)
            enableAPC= check_register_APC(begtime)
            enableABC2= check_register_ABC2(begtime)
            enableAPC2= check_register_APC2(begtime)

            dspTime= check_dsp_status()
            dspTime2= check_dsp_status2()
            #等待12秒
            time.sleep(12)


            Error0Time = check_register_error0()
            Error0Time2 = check_register_error02()
            
            
            ber5(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time,enableABC2,enableAPC2,dspTime2,Error0Time2)


    def est_gang_sw_channel(self):
        log_file = open("gang_Channel_Switch_stress{}-{}-{}-{}-{}.csv".format(get_module_sn(),get_module_sn2(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power, Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215,90B7,90B9," \
                        "register2414DC,DSP,caseTemp,9008,9009,ABC Revover Time2,APC Revover Time2,DSP Revover Time2, PRBS line error Time2," \
            "DDM_TX_Power2, DDM_RX_Power2, Host#0_Pre-fec_Ber2,Host#1_Pre-fec_Ber2,Host#0_Post_Fec2,Host#1_Post_Fec2,Host#0_Prbs_error2,Host#1_Prbs_error2,"\
             "Network_Pre-fec_Ber2,Network_Post_Fec2,Network_Prbs_error2,ESNRX2,ESNRY2,OSNRCurrent2,OSNRaverage2,OSNRminimum2,OSNRmaximum2,9214,92152,90B72,90B92," \
                        "register2414DC2,DSP2,caseTemp2,90082,90092,\n")
        #大环回，打开模块1的两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b.mdio_write(0xB00B, 0x50)

        #大环回，打开模块2的两个check和host侧的generator
        b2.mdio_write(0x9f02, 0x7000)
        b2.mdio_write(0xB011,0)
        b2.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b2.mdio_write(0xB00B, 0x50)



        firstval= b.mdio_read(0xb4a0)
        print ("module 1 target output power:", (firstval-65535)/100)
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("module 1 Current channel id is : %d" %chanid)

        firstval2= b2.mdio_read(0xb4a0)
        print ("module 2 target output power:", (firstval2-65535)/100)
        val2= b2.mdio_read(0xb400)
        chanid2= val2&0x7ff
        print("module 2 Current channel id is : %d" %chanid2)


        print("Begin to switch wavelength") 
        pre_val = chanid
        pre_val2 = chanid2

        starttime = time.time() 

        for j in range(700):
            # #这里设置循环运行的时间，单位为秒。43200就是12个小时
            # if time.time() - starttime > 43200 :
            #     break

            print ("begin to %d rounds test"%j)
            val= random.randint(40961, 41701)
            #val= random.randint(40561, 41721)
            #val = 40960 + j
            val2 = val +20

            walval= int(hex(val), 16)
            print(pre_val, walval&0x7ff)
            walval2= int(hex(val2), 16)
            print(pre_val2, walval2&0x7ff)


            
            begtime = time.time()
            b.mdio_write(0xb400, walval)
            b2.mdio_write(0xb400, walval2)
            realval= b.mdio_read(0xb400)
            chanid= realval&0x7ff
            realval2= b2.mdio_read(0xb400)
            chanid2= realval2&0x7ff

            print("module 1 Test channel id is : %d" %chanid)
            print("module 2 Test channel id is : %d" %chanid2)
            pre_val = chanid
            pre_val2 = chanid2

            #relTime= check_module_ready("Hardware_channel_switch")
            readyTime = 0
            enableABC= check_register_ABC(begtime)
            enableAPC= check_register_APC(begtime)
            enableABC2= check_register_ABC2(begtime)
            enableAPC2= check_register_APC2(begtime)

            dspTime= check_dsp_status()
            dspTime2= check_dsp_status2()
            #等待12秒
            time.sleep(12)


            Error0Time = check_register_error0()
            Error0Time2 = check_register_error02()
            
            
            ber5(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time,enableABC2,enableAPC2,dspTime2,Error0Time2)




    def est_gang_TX_DIS(self):
        log_file = open("gang_TX_DIS_stress{}-{}-{}-{}-{}.csv".format(get_module_sn(),get_module_sn2(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power, Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215,90B7,90B9," \
                        "register2414DC,DSP,caseTemp,9008,9009,ABC Revover Time2,APC Revover Time2,DSP Revover Time2, PRBS line error Time2," \
            "DDM_TX_Power2, DDM_RX_Power2, Host#0_Pre-fec_Ber2,Host#1_Pre-fec_Ber2,Host#0_Post_Fec2,Host#1_Post_Fec2,Host#0_Prbs_error2,Host#1_Prbs_error2,"\
             "Network_Pre-fec_Ber2,Network_Post_Fec2,Network_Prbs_error2,ESNRX2,ESNRY2,OSNRCurrent2,OSNRaverage2,OSNRminimum2,OSNRmaximum2,9214,92152,90B72,90B92," \
                        "register2414DC2,DSP2,caseTemp2,90082,90092,\n")
        #大环回，打开模块1的两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b.mdio_write(0xB00B, 0x50)

        #大环回，打开模块2的两个check和host侧的generator
        b2.mdio_write(0x9f02, 0x7000)
        b2.mdio_write(0xB011,0)
        b2.mdio_write(0xB012, 0x7000)
        
        #3秒读一次数据，这里将PM设置为6秒
        b2.mdio_write(0xB00B, 0x50)



       
        starttime = time.time() 

        for j in range(700):
            print ("begin to %d rounds TX Dis test"%j)
            module_hardware_tx_disable()
            module_hardware_tx_disable2()
            begtime = time.time()

            #relTime= check_module_ready("Hardware_channel_switch")
            readyTime = 0
            enableABC= check_register_ABC(begtime)
            enableAPC= check_register_APC(begtime)
            enableABC2= check_register_ABC2(begtime)
            enableAPC2= check_register_APC2(begtime)

            dspTime= check_dsp_status()
            dspTime2= check_dsp_status2()
            #等待12秒
            time.sleep(12)


            Error0Time = check_register_error0()
            Error0Time2 = check_register_error02()
            
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            ber5(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time,enableABC2,enableAPC2,dspTime2,Error0Time2)


    def est_ZTE_sw_channel(self):
        ls= put_into_execl("ZTE_API_SW_channel")
        log_file = ls[0]
        #log_file = open("Chameleon-ZTE-SW-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, chanid,times, DDM_TX_Power, DDM_RX_Power, 9008_Time, DSP_Recovergence,"\
             "CHA BITs_Egress, CHA ERRORs_Egress, CHC BITs_Egress, CHC ERRORs_Egress," \
                        "CHA Post_Egress, CHC Post_Egress, CHA BITs_Ingress, CHA ERRORs_Ingress," \
                        "CHC BITs_Ingress, CHC ERRORs_Ingress, CHA Post_Ingress, CHC Post_Ingress," \
                        "CHA PRBS_BITs_Egress,CHA PRBS_ERRORs_Egress,CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress," \
                        "CHA PRBS_BITs_Ingress, CHA PRBS_ERRORs_Ingress,CHC PRBS_BITs_Ingress, CHC PRBS_ERRORs_Ingress,90B7,90B9,9214,9215," \
                        "xi_dac , xq_dac, pho_xp_dac,pho_yi_dac,pho_yq_dac,pho_yp_dac,register2414DC,DSP,caseTemp," \
                        "otnohpalarm_frameA_Host_ddeg_bus,otnohpalarm_frameA_Host_dtim_bus,otnohpalarm_frameA_Host_diae_bus,otnohpalarm_frameA_Host_dbiae_bus,otnohpalarm_frameA_Host_dbdi_bus,otnohpalarm_frameA_Host_dltc_bus,otnohpalarm_frameA_Host_dais_bus,otnohpalarm_frameA_Host_doci_bus,otnohpalarm_frameA_Host_dlck_bus,otnohpalarm_frameA_Host_dmsim,otnohpalarm_frameA_Host_dplm,otnohpalarm_frameA_Host_dcsf, " \
                        "otnohpalarm_frameB_Host_ddeg_bus,otnohpalarm_frameB_Host_dtim_bus,otnohpalarm_frameB_Host_diae_bus,otnohpalarm_frameB_Host_dbiae_bus,otnohpalarm_frameB_Host_dbdi_bus,otnohpalarm_frameB_Host_dltc_bus,otnohpalarm_frameB_Host_dais_bus,otnohpalarm_frameB_Host_doci_bus,otnohpalarm_frameB_Host_dlck_bus,otnohpalarm_frameB_Host_dmsim,otnohpalarm_frameB_Host_dplm,otnohpalarm_frameB_Host_dcsf, " \
                        "otnohpalarm_frameA_MAP2_ddeg_bus,otnohpalarm_frameA_MAP2_dtim_bus,otnohpalarm_frameA_MAP2_diae_bus,otnohpalarm_frameA_MAP2_dbiae_bus,otnohpalarm_frameA_MAP2_dbdi_bus,otnohpalarm_frameA_MAP2_dltc_bus,otnohpalarm_frameA_MAP2_dais_bus,otnohpalarm_frameA_MAP2_doci_bus,otnohpalarm_frameA_MAP2_dlck_bus,otnohpalarm_frameA_MAP2_dmsim,otnohpalarm_frameA_MAP2_dplm,otnohpalarm_frameA_MAP2_dcsf, " \
                        "otnohpalarm_frameB_MAP2_ddeg_bus,otnohpalarm_frameB_MAP2_dtim_bus,otnohpalarm_frameB_MAP2_diae_bus,otnohpalarm_frameB_MAP2_dbiae_bus,otnohpalarm_frameB_MAP2_dbdi_bus,otnohpalarm_frameB_MAP2_dltc_bus,otnohpalarm_frameB_MAP2_dais_bus,otnohpalarm_frameB_MAP2_doci_bus,otnohpalarm_frameB_MAP2_dlck_bus,otnohpalarm_frameB_MAP2_dmsim,otnohpalarm_frameB_MAP2_dplm,otnohpalarm_frameB_MAP2_dcsf, " \
                        "otnohpalarm_frameA_LINE_ddeg_bus,otnohpalarm_frameA_LINE_dtim_bus,otnohpalarm_frameA_LINE_diae_bus,otnohpalarm_frameA_LINE_dbiae_bus,otnohpalarm_frameA_LINE_dbdi_bus,otnohpalarm_frameA_LINE_dltc_bus,otnohpalarm_frameA_LINE_dais_bus,otnohpalarm_frameA_LINE_doci_bus,otnohpalarm_frameA_LINE_dlck_bus,otnohpalarm_frameA_LINE_dmsim,otnohpalarm_frameA_LINE_dplm,otnohpalarm_frameA_LINE_dcsf, " \
                        "otnohpalarm_frameB_LINE_ddeg_bus,otnohpalarm_frameB_LINE_dtim_bus,otnohpalarm_frameB_LINE_diae_bus,otnohpalarm_frameB_LINE_dbiae_bus,otnohpalarm_frameB_LINE_dbdi_bus,otnohpalarm_frameB_LINE_dltc_bus,otnohpalarm_frameB_LINE_dais_bus,otnohpalarm_frameB_LINE_doci_bus,otnohpalarm_frameB_LINE_dlck_bus,otnohpalarm_frameB_LINE_dmsim,otnohpalarm_frameB_LINE_dplm,otnohpalarm_frameA_LINE_dcsf, " \
                        "otnalarm_frameA_network_otu_dloflane_bus,otnalarm_frameA_network_otu_dlol,otnalarm_frameA_network_otu_dlof,otnalarm_frameA_network_otu_dlom, " \
                        "otnalarm_frameC_network_otu_dloflane_bus,otnalarm_frameC_network_otu_dlol,otnalarm_frameC_network_otu_dlof,otnalarm_frameC_network_otu_dlom, " \
                        "otnalarm_frameA_host_otu_dloflane_bus,otnalarm_frameA_host_otu_dlol,otnalarm_frameA_host_otu_dlof,otnalarm_frameA_host_otu_dlom, " \
                        "otnalarm_frameC_host_otu_dloflane_bus,otnalarm_frameC_host_otu_dlol,otnalarm_frameC_host_otu_dlof,otnalarm_frameC_host_otu_dlom, " \
                        "otngmpalarm_frameA_odu_map1_dloflom,otngmpalarm_frameA_odu_map2_dloflom,otngmpalarm_frameA_gmp_host_dloomfi,otngmpalarm_frameA_gmp_map1_dloomfi,otngmpalarm_frameA_gmp_map2_dloomfi," \
                        "otngmpalarm_frameC_odu_map1_dloflom,otngmpalarm_frameC_odu_map2_dloflom,otngmpalarm_frameC_gmp_host_dloomfi,otngmpalarm_frameC_gmp_map1_dloomfi,otngmpalarm_frameC_gmp_map2_dloomfi," \
                        "flex0alarm_frameA_flexo_dlol,flex0alarm_frameA_flexo_dlom,flex0alarm_frameA_flexo_dloflom,flex0alarm_frameA_flexo_drdi,flex0alarm_frameA_flexo_dgidm,flex0alarm_frameA_flexo_dpmm," \
                        "flex0alarm_frameC_flexo_dlol,flex0alarm_frameC_flexo_dlom,flex0alarm_frameC_flexo_dloflom,flex0alarm_frameC_flexo_drdi,flex0alarm_frameC_flexo_dgidm,flex0alarm_frameC_flexo_dpmm,\n")

        # ls2= put_into_execl("ZTE_SW_channel_ABC_DC_BIAS")
        # log_file2 = ls2[0]
        # #log_file = open("Chameleon-ZTE-SW-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        # log_file2.write("Time,times,xi_dac , xq_dac, pho_xp_dac,pho_yi_dac,pho_yq_dac,pho_yp_dac,register,DSP\n")
        
        firstval= b.mdio_read(0xb4a0)
        print ("target output power:", (firstval-65535)/100)
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Current channel id is : %d" %chanid)
        print("Begin to switch wavelength") 
        pre_val =1

        chanA=0
        chanB=2
        # Give interface for verify traffic via DSP
        b.mdio_write_bit(0x9016, 10, 1)
        b.mdio_write_bit(0x9016, 12, 1)
        # b.mdio_write(0x907d, 0x62)
        # dsp.SetHostIngressLanePolarity(0x62)
        time.sleep(1)
        # dsp.ResetTransceiver(2)
        dsp.SetOtuClientTestPatternGeneratorConfig(chanA,1,7,0,1)
        dsp.SetOtuClientTestPatternGeneratorConfig(chanB,1,7,0,1)

        dsp.SetOtuClientTestPatternCheckerConfig(chanA,1,7,1)
        dsp.SetOtuClientTestPatternCheckerConfig(chanB,1,7,1)
        dsp.SetOtuClientTestPatternCheckerConfig(chanA,2,7,1)
        dsp.SetOtuClientTestPatternCheckerConfig(chanB,2,7,1)
        time.sleep(3)  

        for j in range(1,10):
            print ("begin to %d rounds test"%j)
            val= random.randint(40961, 41721)
            #val= random.randint(40561, 41721)
            #val = 40960 + j
            walval= int(hex(val), 16)
            print(pre_val, walval)
            while int(pre_val) == int(walval):
                continue
            begval= time.time()
            b.mdio_write(0xb400, walval)
            realval= b.mdio_read(0xb400)
            chanid= realval&0x7ff
            print("Test channel id is : %d" %chanid)
            enable9008= check_register_9008(begval)
            dspTime= check_dsp_status()
            #切波后要先将DSP的告警的latch读取一遍，确保后面知会记录新的告警
            dsp_alarm_result = get_dsp_alarm()
            print(dsp_alarm_result)
            dsp.TriggerMonitors()
            time.sleep(0.5)
            dsp.TriggerMonitors()
            #log_file.write('the dsp alarm is:,{},\n'.format(dsp_alarm_result))

            #在trigger计数期间，进行基础的数据的读取
            starttime = time.time()
            #这里将脚本更改为 ，当DSP锁定后，每3秒读取一次全数据，包括trigger3秒的数据，一共读取30次
            for i in range(1,60):
                
                timenow = time.strftime("%Y%m%d%H%M%S")
                tx_power = ddm.tx_power
                rx_power = ddm.rx_power
                val90B7 = b.mdio_read(0x90B7)
                val90B9 = b.mdio_read(0x90B9)
                val9214 = b.mdio_read(0x9214)
                val9215 = b.mdio_read(0x9215)
                dspstatus = dsp.get_ism_status()
                caseTemp = Ain(b,'CASE_THM_ADC').aval

                PH_XI_DAC = Aout(b,'PH_XI_DAC').aval
                PH_XQ_DAC = Aout(b,'PH_XQ_DAC').aval
                PH_XP_DAC = Aout(b,'PH_XP_DAC').aval
                PH_YI_DAC = Aout(b,'PH_YI_DAC').aval
                PH_YQ_DAC = Aout(b,'PH_YQ_DAC').aval
                PH_YP_DAC = Aout(b,'PH_YP_DAC').aval
            

                #如果数据读取完了还没有达到trigger的等待时间，就等一下,trigge时间可以修改
                while True:
                    if time.time() - starttime > 3:
                        break
                    time.sleep(1) 


                #time.sleep(6)
                dsp.TriggerMonitors()
                #循环的时候，这次trigger就是下次计数结束的开始时间，要开始计算时间
                starttime = time.time()

                time.sleep(0.5)
                cha_egr = dsp.get_error_correction_statistics(chanA, 2)
                chc_egr = dsp.get_error_correction_statistics(chanB, 2)
                cha_ingr = dsp.get_error_correction_statistics(chanA, 1)
                chc_ingr = dsp.get_error_correction_statistics(chanB, 1)
                cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanA,2)
                chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanB,2)
                cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanA,1)
                chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanB,1)
                
                ReadRegister = ca.ReadRegister(0x2414DC)['value']
                dsp_alarm_result = get_dsp_alarm()
                
                
                pre_fec_ber = (cha_ingr['accum_corrected_error_count'] + 
                    chc_ingr['accum_corrected_error_count']) / (cha_ingr['accum_bit_count'] + 
                    chc_ingr['accum_bit_count'])
                post_fec_cwc = (cha_ingr['accum_uncorrected_codeword_count'] +
                    chc_ingr['accum_uncorrected_codeword_count'])
                
                print ("PRE FEC BER is: ",  pre_fec_ber)
                print ("POST FEC BER is: ",  post_fec_cwc)
                    
                log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},' \
                    '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},' \
                    '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},\n'.format(
                    timenow,
                    chanid,
                    i,
                    tx_power,
                    rx_power,
                    enable9008,
                    dspTime ,
                    cha_egr['accum_bit_count'],
                    cha_egr['accum_corrected_error_count'],
                    chc_egr['accum_bit_count'],
                    chc_egr['accum_corrected_error_count'],
                    cha_egr['accum_uncorrected_codeword_count'],
                    chc_egr['accum_uncorrected_codeword_count'],
                    cha_ingr['accum_bit_count'],
                    cha_ingr['accum_corrected_error_count'],
                    chc_ingr['accum_bit_count'],
                    chc_ingr['accum_corrected_error_count'],
                    cha_ingr['accum_uncorrected_codeword_count'],
                    chc_ingr['accum_uncorrected_codeword_count'],
                    cha_egr_prbs['accum_prbs_bit_count'],
                    cha_egr_prbs['accum_prbs_error_count'],
                    chc_egr_prbs['accum_prbs_bit_count'],
                    chc_egr_prbs['accum_prbs_error_count'],
                    cha_ingr_prbs['accum_prbs_bit_count'],
                    cha_ingr_prbs['accum_prbs_error_count'],
                    chc_ingr_prbs['accum_prbs_bit_count'],
                    chc_ingr_prbs['accum_prbs_error_count'],
                    val90B7,
                    val90B9,
                    val9214,
                    val9215,
                    PH_XI_DAC,
                    PH_XQ_DAC,
                    PH_XP_DAC,
                    PH_YI_DAC,
                    PH_YQ_DAC,
                    PH_YP_DAC,
                    ReadRegister,
                    dspstatus,
                    caseTemp,
                    dsp_alarm_result[3][0]['ddeg_bus'],
                    dsp_alarm_result[3][0]['dtim_bus'],
                    dsp_alarm_result[3][0]['diae_bus'],
                    dsp_alarm_result[3][0]['dbiae_bus'],
                    dsp_alarm_result[3][0]['dbdi_bus'],
                    dsp_alarm_result[3][0]['dltc_bus'],
                    dsp_alarm_result[3][0]['dais_bus'],
                    dsp_alarm_result[3][0]['doci_bus'],
                    dsp_alarm_result[3][0]['dlck_bus'],
                    dsp_alarm_result[3][0]['dmsim'],
                    dsp_alarm_result[3][0]['dplm'],
                    dsp_alarm_result[3][0]['dcsf'],
                    dsp_alarm_result[3][1]['ddeg_bus'],
                    dsp_alarm_result[3][1]['dtim_bus'],
                    dsp_alarm_result[3][1]['diae_bus'],
                    dsp_alarm_result[3][1]['dbiae_bus'],
                    dsp_alarm_result[3][1]['dbdi_bus'],
                    dsp_alarm_result[3][1]['dltc_bus'],
                    dsp_alarm_result[3][1]['dais_bus'],
                    dsp_alarm_result[3][1]['doci_bus'],
                    dsp_alarm_result[3][1]['dlck_bus'],
                    dsp_alarm_result[3][1]['dmsim'],
                    dsp_alarm_result[3][1]['dplm'],
                    dsp_alarm_result[3][1]['dcsf'],
                    dsp_alarm_result[3][2]['ddeg_bus'],
                    dsp_alarm_result[3][2]['dtim_bus'],
                    dsp_alarm_result[3][2]['diae_bus'],
                    dsp_alarm_result[3][2]['dbiae_bus'],
                    dsp_alarm_result[3][2]['dbdi_bus'],
                    dsp_alarm_result[3][2]['dltc_bus'],
                    dsp_alarm_result[3][2]['dais_bus'],
                    dsp_alarm_result[3][2]['doci_bus'],
                    dsp_alarm_result[3][2]['dlck_bus'],
                    dsp_alarm_result[3][2]['dmsim'],
                    dsp_alarm_result[3][2]['dplm'],
                    dsp_alarm_result[3][2]['dcsf'],
                    dsp_alarm_result[3][3]['ddeg_bus'],
                    dsp_alarm_result[3][3]['dtim_bus'],
                    dsp_alarm_result[3][3]['diae_bus'],
                    dsp_alarm_result[3][3]['dbiae_bus'],
                    dsp_alarm_result[3][3]['dbdi_bus'],
                    dsp_alarm_result[3][3]['dltc_bus'],
                    dsp_alarm_result[3][3]['dais_bus'],
                    dsp_alarm_result[3][3]['doci_bus'],
                    dsp_alarm_result[3][3]['dlck_bus'],
                    dsp_alarm_result[3][3]['dmsim'],
                    dsp_alarm_result[3][3]['dplm'],
                    dsp_alarm_result[3][3]['dcsf'],
                    dsp_alarm_result[3][4]['ddeg_bus'],
                    dsp_alarm_result[3][4]['dtim_bus'],
                    dsp_alarm_result[3][4]['diae_bus'],
                    dsp_alarm_result[3][4]['dbiae_bus'],
                    dsp_alarm_result[3][4]['dbdi_bus'],
                    dsp_alarm_result[3][4]['dltc_bus'],
                    dsp_alarm_result[3][4]['dais_bus'],
                    dsp_alarm_result[3][4]['doci_bus'],
                    dsp_alarm_result[3][4]['dlck_bus'],
                    dsp_alarm_result[3][4]['dmsim'],
                    dsp_alarm_result[3][4]['dplm'],
                    dsp_alarm_result[3][4]['dcsf'],
                    dsp_alarm_result[3][5]['ddeg_bus'],
                    dsp_alarm_result[3][5]['dtim_bus'],
                    dsp_alarm_result[3][5]['diae_bus'],
                    dsp_alarm_result[3][5]['dbiae_bus'],
                    dsp_alarm_result[3][5]['dbdi_bus'],
                    dsp_alarm_result[3][5]['dltc_bus'],
                    dsp_alarm_result[3][5]['dais_bus'],
                    dsp_alarm_result[3][5]['doci_bus'],
                    dsp_alarm_result[3][5]['dlck_bus'],
                    dsp_alarm_result[3][5]['dmsim'],
                    dsp_alarm_result[3][5]['dplm'],
                    dsp_alarm_result[3][5]['dcsf'],
                    dsp_alarm_result[0][0]['otu_dloflane_bus'],
                    dsp_alarm_result[0][0]['otu_dlol'],
                    dsp_alarm_result[0][0]['otu_dlof'],
                    dsp_alarm_result[0][0]['otu_dlom'],
                    dsp_alarm_result[0][1]['otu_dloflane_bus'],
                    dsp_alarm_result[0][1]['otu_dlol'],
                    dsp_alarm_result[0][1]['otu_dlof'],
                    dsp_alarm_result[0][1]['otu_dlom'],
                    dsp_alarm_result[0][2]['otu_dloflane_bus'],
                    dsp_alarm_result[0][2]['otu_dlol'],
                    dsp_alarm_result[0][2]['otu_dlof'],
                    dsp_alarm_result[0][2]['otu_dlom'],
                    dsp_alarm_result[0][3]['otu_dloflane_bus'],
                    dsp_alarm_result[0][3]['otu_dlol'],
                    dsp_alarm_result[0][3]['otu_dlof'],
                    dsp_alarm_result[0][3]['otu_dlom'],
                    dsp_alarm_result[1][0]['odu_map1_dloflom'],
                    dsp_alarm_result[1][0]['odu_map2_dloflom'],
                    dsp_alarm_result[1][0]['gmp_host_dloomfi'],
                    dsp_alarm_result[1][0]['gmp_map1_dloomfi'],
                    dsp_alarm_result[1][0]['gmp_map2_dloomfi'],
                    dsp_alarm_result[1][1]['odu_map1_dloflom'],
                    dsp_alarm_result[1][1]['odu_map2_dloflom'],
                    dsp_alarm_result[1][1]['gmp_host_dloomfi'],
                    dsp_alarm_result[1][1]['gmp_map1_dloomfi'],
                    dsp_alarm_result[1][1]['gmp_map2_dloomfi'],
                    dsp_alarm_result[2][0]['flexo_dlol'],
                    dsp_alarm_result[2][0]['flexo_dlom'],
                    dsp_alarm_result[2][0]['flexo_dloflom'],
                    dsp_alarm_result[2][0]['flexo_drdi'],
                    dsp_alarm_result[2][0]['flexo_dgidm'],
                    dsp_alarm_result[2][0]['flexo_dpmm'],
                    dsp_alarm_result[2][1]['flexo_dlol'],
                    dsp_alarm_result[2][1]['flexo_dlom'],
                    dsp_alarm_result[2][1]['flexo_dloflom'],
                    dsp_alarm_result[2][1]['flexo_drdi'],
                    dsp_alarm_result[2][1]['flexo_dgidm'],
                    dsp_alarm_result[2][1]['flexo_dpmm'],
                    ))
                
                log_file.flush()
            pre_val= walval

        dsp.SetOtuClientTestPatternGeneratorConfig(chanA,1,7,0,0)
        dsp.SetOtuClientTestPatternGeneratorConfig(chanB,1,7,0,0)

        dsp.SetOtuClientTestPatternCheckerConfig(chanA,1,7,0)
        dsp.SetOtuClientTestPatternCheckerConfig(chanB,1,7,0)
        dsp.SetOtuClientTestPatternCheckerConfig(chanA,2,7,0)
        dsp.SetOtuClientTestPatternCheckerConfig(chanB,2,7,0) 
        b.mdio_write_bit(0x9016, 10, 0)
        b.mdio_write_bit(0x9016, 12, 0)



    def est_ZTE_Mdio_sw_channel(self):
        ls= put_into_execl("ZTE_Mdio_SW_channel")
        log_file = ls[0]
        #log_file = open("Chameleon-ZTE-SW-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, times, chanid, readyTime, ABC Revover Time,APC Revover Time,DSP Revover Time, PRBS line error Time," \
            "DDM_TX_Power, DDM_RX_Power, Host#0_Pre-fec_Ber,Host#1_Pre-fec_Ber,Host#0_Post_Fec,Host#1_Post_Fec,Host#0_Prbs_error,Host#1_Prbs_error,"\
             "Network_Pre-fec_Ber,Network_Post_Fec,Network_Prbs_error,ESNRX,ESNRY,OSNRCurrent,OSNRaverage,OSNRminimum,OSNRmaximum,9214,9215,"\
                 "caseTemp,ReadRegister,PH_XI_DAC,PH_XQ_DAC,PH_XP_DAC,PH_YI_DAC,PH_YQ_DAC,PH_YP_DAC,\n")
        #大环回，打开两个check和host侧的generator
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)

        #将PM设设置为一个比较长的值，例如8秒
        b.mdio_write(0xB00B, 0x70)

        firstval= b.mdio_read(0xb4a0)
        print ("target output power:", (firstval-65535)/100)
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Current channel id is : %d" %chanid)
        print("Begin to switch wavelength") 
        pre_val =1
        starttime = time.time()       
        for j in range(700):
            # #这里设置循环运行的时间，单位为秒。43200就是12个小时
            # if time.time() - starttime > 43200 :
            #     break

            print ("begin to %d rounds test"%j)
            val= random.randint(40961, 41721)
            #val= random.randint(40561, 41721)
            #val = 40960 + j
            walval= int(hex(val), 16)
            print(pre_val, walval)
            if int(pre_val) == int(walval):
                continue
            begtime = time.time()
            b.mdio_write(0xb400, walval)
            realval= b.mdio_read(0xb400)
            chanid= realval&0x7ff
            print("Test channel id is : %d" %chanid)
            #relTime= check_module_ready("Hardware_channel_switch")
            readyTime = "NA"
            enableABC= "NA"
            enableAPC= "NA"

            dspTime= "NA"
            Error0Time = "NA"

            #在这里不用检查APC等，直接就是切波后等待60秒，然后进行读数，这里等待55秒进入循环，循环是先读4秒的mdio然后进行数据读取
            time.sleep(55)
            ber4(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time)
                

###  Function list

#这个函数是用来针对ZTE的瞬时误码问题进行验证，会先反复读取寄存器4秒，然后进行业务数据读取
def ber4(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time):
    #先读取数据4秒，然后进行业务数据的写入
    starttime = time.time()
    #先将要读取的寄存器先列出来
    allAlarm = [ "0xB01D", "0xB01E", "0xB01F", "0xB020","0xB021","0xB050", "0xB100","0xB180", "0xB190", "0xB1A0", "0xB210", "0xB240", "0xB250", "0xB280", "0xB580", "0xB5B0", "0xB600", "0xB650", "0xB651", "0xB680", "0xB690", "0xB6C0", "0xB700", "0xB730"]
    allLatch = [ "0xB022","0xB023","0xB024","0xB025","0xB026", "0xB054", "0xB110", "0xB1A0", "0xB1B0", "0xB1C0", "0xB1D0", "0xB220", "0xB260", "0xB590", "0xB610", "0xB660", "0xB661", "0xB6A0", "0xB710" ]
    zteOthers = ["0xB4A0","0xB4E0","0xB02F","0xB340","0xB360","0xB4A0","0xB800","0xB810","0xB880","0xB9C0","0xB360","0xB450","0xB460","0xB470","0xB480","0x9002","0x9003","0x9006","0x9007","0xB016","0xB470","0x900B","0xB400","0xB450","0xB460","0x9008","0x9009",\
        "0xB800","0xB810","0xB02F","0xB340","0xB810","0xB880","0xB9C0","0x9204","0x9205","0x9206","0x9207","0x9208","0x9209","0x917B","0x9200","0x9201", \
           "0x920E","0x920F",]
    allregister = allAlarm + allLatch + zteOthers
    print("all register is :",allregister)

    for k in range(30):
        caseTemp = ddm.case_temp
        ReadRegister = ca.ReadRegister(0x2414DC)['value']
        PH_XI_DAC = Aout(b,'PH_XI_DAC').aval
        PH_XQ_DAC = Aout(b,'PH_XQ_DAC').aval
        PH_XP_DAC = Aout(b,'PH_XP_DAC').aval
        PH_YI_DAC = Aout(b,'PH_YI_DAC').aval
        PH_YQ_DAC = Aout(b,'PH_YQ_DAC').aval
        PH_YP_DAC = Aout(b,'PH_YP_DAC').aval
        ii = 1
        while True:
            print("read times:",ii)
            read_zte_mdio_register(allregister)
            if time.time() - starttime > 4:
                break
            ii = ii +1
        
        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
        time.strftime("%Y%m%d%H%M%S"),
        j,
        chanid,
        readyTime,
        enableABC,
        enableAPC,
        dspTime,
        Error0Time,
        ddm.tx_power,
        ddm.rx_power,
        b.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
        b.mdio_read(0x906e),
        b.mdio_read(0x906f),
        b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9070, Broker.BIG_ENDIAN),
        b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),
        b.mdio_read(0x905C),
        b.mdio_read(0x905D),
        b.mdio_read(0xBA00)*0.1,
        b.mdio_read(0xBA10)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0x9214),
        b.mdio_read(0x9215),
        caseTemp,
        ReadRegister,
        PH_XI_DAC,
        PH_XQ_DAC,
        PH_XP_DAC,
        PH_YI_DAC,
        PH_YQ_DAC,
        PH_YP_DAC,
        ))
        
        starttime = time.time()

        log_file.flush()
    



def ber3(log_file, j, chanid,readyTime, lasertime,enableABC,enableAPC,dspTime,Error0Time):
    starttime = time.time()
    for k in range(21):
        
        dspstatus = dsp.get_ism_status()
        caseTemp = ddm.case_temp
        lasercasetemp = ctypes.c_short(b.mdio_read(0x9094)).value / 256
        laserTECTemp = b.mdio_read(0xb340) / 256
        module_power_supply = b.mdio_read(0xB030) / 1000

        
        ReadRegister = ca.ReadRegister(0x2414DC)['value']
        
        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},' \
            '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
        time.strftime("%Y%m%d%H%M%S"),
        j,
        chanid,
        readyTime,
        lasertime,
        enableABC,
        enableAPC,
        dspTime,
        Error0Time,
        ddm.tx_power,
        ddm.rx_power,
        b.mdio_read_uint64(0x9030, Broker.LITTLE_ENDIAN),
        b.mdio_read_uint64(0x9038, Broker.LITTLE_ENDIAN),
        b.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
        b.mdio_read(0x906e),
        b.mdio_read(0x906f),
        b.mdio_read_uint64(0x9040, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x9048, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xB5CB, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9070, Broker.BIG_ENDIAN),
        b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),
        b.mdio_read(0x905C),
        b.mdio_read(0x905D),
        b.mdio_read(0xBA00)*0.1,
        b.mdio_read(0xBA10)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0x9214),
        b.mdio_read(0x9215),
        ReadRegister,
        dspstatus,
        caseTemp,
        b.mdio_read(0x9008),
        b.mdio_read(0x9009),
        lasercasetemp,
        laserTECTemp,
        module_power_supply,
        ))
        while True:
            if time.time() - starttime > 3:
                break
            time.sleep(0.1)
        log_file.flush()
        starttime = time.time()

#为了配合多个模块互联的误码检测，需要同时检测两个或两个以上的模块的相关信息
def ber5(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time,enableABC2,enableAPC2,dspTime2,Error0Time2):
    starttime = time.time()
    for k in range(23):
        val90B7 = b.mdio_read(0x90B7)
        val90B9 = b.mdio_read(0x90B9)
        dspstatus = dsp.get_ism_status()
        caseTemp = ddm.case_temp

        
        ReadRegister = ca.ReadRegister(0x2414DC)['value']

        #这里增加获取第二个模块的参数
        val90B72 = b2.mdio_read(0x90B7)
        val90B92 = b2.mdio_read(0x90B9)
        dspstatus2 = dsp2.get_ism_status()
        caseTemp2 = ddm2.case_temp

        
        ReadRegister2 = ca2.ReadRegister(0x2414DC)['value']
        
        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},' \
            '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},' \
            '{},{},{},{},{},{},{},{},{}\n'.format(
        time.strftime("%Y%m%d%H%M%S"),
        j,
        chanid,
        readyTime,
        enableABC,
        enableAPC,
        dspTime,
        Error0Time,
        ddm.tx_power,
        ddm.rx_power,
        b.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
        b.mdio_read(0x906e),
        b.mdio_read(0x906f),
        b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9070, Broker.BIG_ENDIAN),
        b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),
        b.mdio_read(0x905C),
        b.mdio_read(0x905D),
        b.mdio_read(0xBA00)*0.1,
        b.mdio_read(0xBA10)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0x9214),
        b.mdio_read(0x9215),
        val90B7,
        val90B9,
        ReadRegister,
        dspstatus,
        caseTemp,
        b.mdio_read(0x9008),
        b.mdio_read(0x9009),
        enableABC2,
        enableAPC2,
        dspTime2,
        Error0Time2,
        ddm2.tx_power,
        ddm2.rx_power,
        b2.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
        b2.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
        b2.mdio_read(0x906e),
        b2.mdio_read(0x906f),
        b2.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),
        b2.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),
        b2.mdio_read_float(0x9070, Broker.BIG_ENDIAN),
        b2.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),
        b2.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),
        b2.mdio_read(0x905C),
        b2.mdio_read(0x905D),
        b2.mdio_read(0xBA00)*0.1,
        b2.mdio_read(0xBA10)*0.1,
        b2.mdio_read(0xBA20)*0.1,
        b2.mdio_read(0xBA20)*0.1,
        b2.mdio_read(0x9214),
        b2.mdio_read(0x9215),
        val90B72,
        val90B92,
        ReadRegister2,
        dspstatus2,
        caseTemp2,
        b2.mdio_read(0x9008),
        b2.mdio_read(0x9009),
        ))
        while True:
            if time.time() - starttime > 3:
                break
            time.sleep(0.5)
        log_file.flush()
        starttime = time.time()


def ber3_for_increase(log_file, j, chanid,readyTime, enableABC,enableAPC,dspTime,Error0Time):
    for k in range(23):
        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
        time.strftime("%Y%m%d%H%M%S"),
        j,
        chanid,
        readyTime,
        enableABC,
        enableAPC,
        dspTime,
        Error0Time,
        ddm.tx_power,
        ddm.rx_power,
        b.mdio_read_float(0x9292, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9294, Broker.BIG_ENDIAN),
        b.mdio_read(0x906e),
        b.mdio_read(0x906f),
        b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN),
        b.mdio_read_float(0x9070, Broker.BIG_ENDIAN),
        b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN),
        b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN),
        b.mdio_read(0x905C),
        b.mdio_read(0x905D),
        b.mdio_read(0xBA00)*0.1,
        b.mdio_read(0xBA10)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0xBA20)*0.1,
        b.mdio_read(0x9214),
        b.mdio_read(0x9215),
        ))
        time.sleep(3)
    log_file.flush()




    
def ber2(log_file, j, reltime, Dsptime):
    cor_ber_list=[]
    uncor_cw_list=[]
    b.mdio_write_bit(0xb011,14,1)
    b.mdio_write_bit(0xb012,14,1)
    time.sleep(1)
    b_9070 = b.mdio_read(0x9070).to_bytes(2, 'little')
    b_9071 = b.mdio_read(0x9071).to_bytes(2, 'little')
    time.sleep(3)    
    for i in range(3):
        if b.mdio_read(0x901e) % 2 == 1:
            b_9070 = b.mdio_read(0x9070).to_bytes(2, 'little')
            b_9071 = b.mdio_read(0x9071).to_bytes(2, 'little')
            pre_fec = struct.unpack('<f', b_9071 + b_9070)[0]
            print('Value', pre_fec)    
            cor_ber_list.append(pre_fec)
            uncor_cw_list.append(b.mdio_read(0xb5c3)*2**16+b.mdio_read(0xb5c4))
            post_fec= b.mdio_read(0xb5c3)*2**16+b.mdio_read(0xb5c4)
            time.sleep(1)
            SNR = b.mdio_read(0xBA00)*0.1
            log_file.write('{},{},{},{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
            j,
            #n74A.get_power_value(),
            ddm.tx_power,
            ddm.rx_power,
            reltime if i==0 else 0,
            Dsptime if i==0 else 0,
            pre_fec,
            post_fec,
            SNR
            ))
    print (uncor_cw_list)
    print (cor_ber_list)
    b.mdio_write_bit(0xb011,14,0)
    b.mdio_write_bit(0xb012,14,0)

    
def check_module_ready(op="power_cycle"):
    begval= time.time()
    sflag= False
    for ii in range(190) :
        if b.mdio_read(0xB016) == 0x20:
            sflag= True
            endval= time.time()
            print ("Module enter Ready")
            break              
        else:
            time.sleep(1)    
    if not sflag:

        print("0x9321:{}".format(b.mdio_read(0x9321)))
        raise ValueError("can't enter ready in 190s")
    else:
        runval= float(endval -begval)
        if b.mdio_read(0x9321)!=0:
            print("0x9321:{}".format(b.mdio_read(0x9321)))
        print("The timing from %s to module ready is: "%op, runval)
    return  runval

 
def check2_module_ready(op="power_cycle"):
    ls= put_into_execl("_Retrieve_information_before_ready")
    ls[1].writerow(("ID", "Moduel_state", "Measure_TX_Power", "DDM_TX_Power", "DDM_RX_Power"))
    begval= time.time()
    sflag= False
    for ii in range(190) :
        if b.mdio_read(0xB016) == 0x20:
            sflag= True
            endval= time.time()
            print ("Module enter Ready")
            break              
        else:
            # ls[1].writerow((ii, b.mdio_read(0xB016), n74A.get_power_value(), ddm.tx_power, ddm.rx_power))
            ls[1].writerow((ii, b.mdio_read(0xB016), ddm.tx_power, ddm.rx_power))
            time.sleep(1)
    ls[0].close()     
    if not sflag:
        raise ValueError("can't enter ready in 190s")
    else:
        runval= float(endval -begval)
        print ("The timing from %s to module ready is: "%op, runval)
    return  runval

    
def Collect_relate_info():
    modinfo={}
    modinfo["tx_power"]=ddm.tx_power
    modinfo["rx_power"]=ddm.rx_power
    modinfo["siop"]=ddm.siop
    modinfo["tx_power"]=ddm.tx_power
    modinfo["vcc"]=ddm.vcc
    modinfo["case_temp"]=ddm.case_temp
    modinfo["current"]=b.btn_get_cfpi()
    modinfo["voltage"]=b.btn_get_cfpv()
    modinfo["consumption"]=b.btn_get_cfpi()*b.btn_get_cfpv()
    modinfo["current_module_state"]=b.mdio_read(0xb016)
    modinfo["module_tx_indicator"]=b.mdio_read(0x9008)
    modinfo["dsp_vdd"]=dsp._vdd.aval
    modinfo["dsp_state"]=dsp.get_ism_status()
    modinfo["dsp_start_state"]=b.mdio_read(0x9d7f)
    return modinfo
    
def check_dsp_status():
    aflag= False
    begval= time.time()
    for z in range(180):
        if dsp.get_ism_status()==255:
            print('DSP be locked:', b.mdio_read(0x9007))
            aflag= True
            endval= time.time()
            break
        else:        
            time.sleep(1)
    if not aflag:
        print (b.mdio_read(0x9007))
        raise ValueError("DSP RX can't be Convergence")
        endval= time.time()
    runval= float(endval -begval)
    print  (runval)
    return  runval

def check_dsp_status2():
    aflag= False
    begval= time.time()
    for z in range(180):
        if dsp2.get_ism_status()==255:
            print('DSP be locked:', b2.mdio_read(0x9007))
            aflag= True
            endval= time.time()
            break
        else:        
            time.sleep(1)
    if not aflag:
        print (b2.mdio_read(0x9007))
        raise ValueError("DSP2 RX can't be Convergence")
        endval= time.time()
    runval= float(endval -begval)
    print  (runval)
    return  runval


def check_module_low_power():
    sflag= False
    for ii in range(10) :
        if b.mdio_read(0xB016) == 0x2:
            sflag= True
            print ("Module enter low power")
            break              
        else:
            time.sleep(1)
            print('current status:', b.mdio_read(0xB016))
            
    if not sflag:
        raise ValueError("can't enter low power in 10sec")

def power_cycle(sleepTime=1):
    print ("Begin to module power cycle!")
    b.btn_set_cfpwroff(1)
    time.sleep(sleepTime)    
    b.btn_set_cfpwroff(0)  
    

def module_hardware_reset(sleepTime=1):
    print ("Begin to module hardware reset!")
    b.pin_set('MRST', 0)
    time.sleep(sleepTime)
    b.pin_set('MRST', 1)
    
    
def module_hardware_tx_disable(sleepTime=2):
    print ("Begin to module tx disable and enable!")
    b.pin_set('TXD', 1)
    time.sleep(sleepTime)
    b.pin_set('TXD', 0)

def module_hardware_tx_disable2(sleepTime=2):
    print ("Begin to module2 tx disable and enable!")
    b2.pin_set('TXD', 1)
    time.sleep(sleepTime)
    b2.pin_set('TXD', 0)
    

def check_MDIO_Ready_ForWrite():
    sflag = False
    begval = time.time()
    for i in range(90):
        val= get_reg_bitval(0xB050, 15)
        if val==1:
            print ("MDIO_Ready_ForWrite ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b.mdio_read(0xb050))
        print ("not meet requirement")  
    timeval= finval-begval         
    print ("MDIO_Ready_ForWrite:",timeval )
    return  timeval


def check_register_9008(begval):
    sflag = False
    for i in range(45):
        ABC= get_reg_bitval(0x9008, 4)
        APC= get_reg_bitval(0x9008, 5)

        if ABC == 1 and APC == 1:
            print ("APC And ABC are ready ")
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b.mdio_read(0x9008))
        print ("not meet requirement")  
    enb9008= finval-begval         
    print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  enb9008


def check_register_ABC(begval):
    sflag = False
    for i in range(45):
        val1= b.mdio_read(0x9008)
        ret = '{:016b}'.format(val1)
        ret2 = ret[::-1]
        val = (int(ret2[4]))

        if val== 1:
            print ("ABC are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b.mdio_read(0x9008))
        print ("not meet requirement")  
    ABC= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  ABC


def check_register_ABC2(begval):
    sflag = False
    for i in range(45):
        val1= b2.mdio_read(0x9008)
        ret = '{:016b}'.format(val1)
        ret2 = ret[::-1]
        val = (int(ret2[4]))

        if val== 1:
            print ("ABC are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b2.mdio_read(0x9008))
        print ("not meet requirement")  
    ABC= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  ABC


def check_register_APC(begval):
    sflag = False
    for i in range(45):
        val1= b.mdio_read(0x9008)
        ret = '{:016b}'.format(val1)
        ret2 = ret[::-1]
        val = (int(ret2[5]))
        if val==1:
            print ("APC  are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b.mdio_read(0x9008))
        print ("not meet requirement")  
    APC= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  APC

def check_register_APC2(begval):
    sflag = False
    for i in range(45):
        val1= b2.mdio_read(0x9008)
        ret = '{:016b}'.format(val1)
        ret2 = ret[::-1]
        val = (int(ret2[5]))
        if val==1:
            print ("APC  are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print (b2.mdio_read(0x9008))
        print ("not meet requirement")  
    APC= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  APC


def get_laser_abc_abc_dsp_time(begtime):
    resultLaser = 0
    resultABC = 0
    resultAPC = 0
    resultDSP = 0
    timeLaser = -1
    timeABC = -1
    timeAPC = -1
    timeDSP = -1
    for i in range(180):
        val9008= b.mdio_read(0x9008)
        valDSP= b.mdio_read(0x9007)

        ret = '{:016b}'.format(val9008)
        ret2 = ret[::-1]
        valAPC = (int(ret2[5]))
        valABC = (int(ret2[4]))
        valLaser = (int(ret2[3]))
        if valLaser == 1 and resultLaser == 0:
            print ("laser  are ready ",)
            timeLaser =  time.time() - begtime
            resultLaser = 1

        if valABC == 1 and resultABC == 0:
            print ("ABC  are ready ",)
            timeABC =  time.time() - begtime
            resultABC = 1

        if valAPC == 1 and resultAPC == 0:
            print ("APC  are ready ",)
            timeAPC =  time.time() - begtime
            resultAPC = 1

        if valDSP == 255 and resultDSP == 0:
            print ("DSP  are ready ",)
            timeDSP =  time.time() - begtime
            resultDSP = 1

        if resultDSP and resultAPC and resultABC and  resultLaser == 1 :
            print ("Laser ABC APC DSP  are ready ",)
            break
        
        time.sleep(1)
                               
    print('timeLaser :',timeLaser,'timeABC',timeABC,'timeAPC',timeAPC,'timeDSP',timeDSP)
    return  [timeLaser,timeABC,timeAPC,timeDSP]


def check_register_error0():
    sflag = False
    begval= time.time()
    for i in range(90):
        val= b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN)
        if val==0:
            print ("network PRBS has no error", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print ( b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN))
        print ("not meet requirement")  
    error0time= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  error0time

def check_register_error02():
    sflag = False
    begval= time.time()
    for i in range(90):
        val= b2.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN)
        if val==0:
            print ("network PRBS has no error", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(1)                   
    if not sflag:
        print ( b2.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN))
        print ("not meet requirement")  
    error0time= finval-begval         
    #print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  error0time

def get_mod_dsp_info():
    
    # read dsp version from register not from dsp API
    ret_txt = ""
    # c = Canopus(b)
    # ret_txt += str(c.read_firmware_information())
    ret = b.mdio_read(0x900c)
    n1 = int('{:016b}'.format(ret)[0:8], 2)
    n2 = int('{:016b}'.format(ret)[8:16], 2)
    ret = b.mdio_read(0x900d)
    n3 = int('{:016b}'.format(ret)[0:8], 2)
    n4 = int('{:016b}'.format(ret)[8:16], 2)
    ret_txt = str(n1) + "." + str(n2) + "." + str(n3) + "." + str(n4)
    return ret_txt
    

def get_reg_bitval(reg, pos):
    #reg1 = int(reg, 16)
    ret = '{:016b}'.format(b.mdio_read(reg))
    ret2 = ret[::-1]
    #print(int(ret2[pos]))
    return (int(ret2[pos]))

    


def put_into_execl(name):
    CSV_FILE =name + "_" + get_module_sn() + "_" + get_module_dsp() + "_" + get_module_fw() + "_" + time.strftime("%Y%m%d%H%M%S") + ".csv"
    try:
        f = open(CSV_FILE, 'w', newline='')
    except:
        print ('File cannot be opened:', CSV_FILE)
        exit()
    writer = csv.writer(f)
    return f, writer

#获取模块SN号
def get_module_sn():
    module_sn_str = ''
    for reg in range(0x8044, 0x8044 + 16):
        ret = b.mdio_read(reg)
        module_sn_str = module_sn_str + chr(ret)
    return  module_sn_str.rstrip() 

#获取module2 模块SN号
def get_module_sn2():
    module_sn_str = ''
    for reg in range(0x8044, 0x8044 + 16):
        ret = b2.mdio_read(reg)
        module_sn_str = module_sn_str + chr(ret)
    return  module_sn_str.rstrip()

#获取模块FW版本号
def get_module_fw():
    Ver = Version(b).val
    return  hex(Ver['A_image']) 


#获取模块DSP版本号
def get_module_dsp():
    
    ret_txt = ""
    # c = Canopus(b)
    # ret_txt += str(c.read_firmware_information())
    ret = b.mdio_read(0x900c)
    n1 = int('{:016b}'.format(ret)[0:8], 2)
    n2 = int('{:016b}'.format(ret)[8:16], 2)
    ret = b.mdio_read(0x900d)
    n3 = int('{:016b}'.format(ret)[0:8], 2)
    n4 = int('{:016b}'.format(ret)[8:16], 2)
    ret_txt = str(n1) + "." + str(n2) + "." + str(n3) + "." + str(n4)
    return ret_txt

#获取模块DSP 的otnalarm,otngmpalarm,flexoalarm
def get_dsp_alarm():
    
    
    otnalarm_frameA_network = del_dict_info(ca.GetOtnAlarms(0,1))
    otnalarm_frameC_network = del_dict_info(ca.GetOtnAlarms(2,1))
    otnalarm_frameA_host = del_dict_info(ca.GetOtnAlarms(0,2))
    otnalarm_frameC_host = del_dict_info(ca.GetOtnAlarms(2,2))
    otngmpalarm_frameA = del_dict_info(ca.GetOtnGmpAlarms(0))
    otngmpalarm_frameC = del_dict_info(ca.GetOtnGmpAlarms(2))
    flex0alarm_frameA = del_dict_info(ca.GetFlexOAlarms(0))
    flex0alarm_frameA = del_dict_info(ca.GetFlexOAlarms(2))
    otnOhpalarm_frameA_Host = del_dict_info(ca.GetOtnOhpAlarms(0,0))
    otnOhpalarm_frameC_Host = del_dict_info(ca.GetOtnOhpAlarms(2,0))
    otnOhpalarm_frameA_MAP2 = del_dict_info(ca.GetOtnOhpAlarms(0,2))
    otnOhpalarm_frameC_MAP2 = del_dict_info(ca.GetOtnOhpAlarms(2,2))
    otnOhpalarm_frameA_LINE = del_dict_info(ca.GetOtnOhpAlarms(0,3))
    otnOhpalarm_frameC_LINE = del_dict_info(ca.GetOtnOhpAlarms(2,3))
    

    return [[otnalarm_frameA_network,otnalarm_frameC_network,otnalarm_frameA_host,otnalarm_frameC_host],[otngmpalarm_frameA,otngmpalarm_frameC],[flex0alarm_frameA,flex0alarm_frameA],\
        [otnOhpalarm_frameA_Host,otnOhpalarm_frameC_Host,otnOhpalarm_frameA_MAP2,otnOhpalarm_frameC_MAP2,otnOhpalarm_frameA_LINE,otnOhpalarm_frameC_LINE]]
    


    
      

#删除字典中的info等非必要参数。如果字典的值为1，需要加上一个fail
def del_dict_info(dictval):
    del dictval['Status']
    del dictval['Info']
    del dictval['Length']
    for key in dictval:
        if dictval[key] == 1:
            dictval[key] = '1Fail'


    return dictval


def read_DSP_from_mdio(addr):
    minaddr = addr & 0xffff
    maxaddr = (addr >> 16 ) & 0xffff
    b.mdio_write(0xBD00,maxaddr)
    b.mdio_write(0xBD01,minaddr)
    time.sleep(0.1)
    b.mdio_write(0x902F,0x0004)
    time.sleep(0.1)
    vala = b.mdio_read(0xBD02)
    valb = b.mdio_read(0xBD03)
    return vala * 2**16 + valb





    return dictval

#这个函数是用来在切波后反复读取寄存器相关数据，来用来覆盖ZTE瞬时误码的问题
def read_zte_mdio_register(allregister):
    
    
    for k  in allregister:
        b.mdio_read(int(k,16))


def get_dsp_fw_version_from_upgradefile(upgradefile):
    #MERGE_20d3f_o_dsp.bin
    #MERGE_20d3f_w_dsp_14_9_0.bin
    #MERGE_1020d16_o_dsp.bin
    #MERGE_1020d16_w_dsp_17_4_1.bin
    #0.14.9.0
    #0x20d3d
    templist = upgradefile.split(".bin")[0]
    alist = templist.split("_")
    FWversion = "0x"+str(alist[1])
    if alist[2] == 'o':
        DSPversion = 'none'
    else:
        DSPversion = str(alist[4]) + "." + str(alist[5]) + "." + str(alist[6]) + "." + str(alist[7]) 

    return [FWversion,DSPversion]


def dsp_erase(img):
    print("dsp_erase", img)

    if img == "A":
        src_addr = Flash.DSP_FW_START_ADDR
        flash.erase_sector_x(src_addr, 0x100) 
        print('erase A...')
        return "Erase image: A, OK!"
    else:
        src_addr = Flash.DSP_FW_START_ADDR_2ND         
        flash.erase_sector_x(src_addr, 0x100) 
        print('erase B...')
        return "Erase image: B, OK!"
    
    
        






if __name__ == '__main__':
    b = Broker()
    b.port = "COM3"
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
    upgrade = Upgrade(b)

    #这里写入第二个串口的设置，方便控制两个模块进行操作
    b2 = Broker()
    b2.port = "COM10"
    dsp2 = Canopus(b2)    
    ca2 = CanopusApi(dsp2)    
    abc2 = ABC(b2)
    itla2 = ITLA(b2)        
    ltc2 = LTC(b2)   
    cdm2 = CDM(b2)
    ddm2 = DDM(b2)    
    apc2 = APC(b2)    
    log2 = Log(b2)    
    config2 = Config(b2)
    cfg2 = Configuration(b2)
    
    # cfg.load()
    # if cfg.config['Common']['crc32_common'] == 0xffffffff:
    #     print('use old config table')        
    #     cfg = ConfigurationOld(b)
    #     cfg.load()
    # else:
    #     print('use new config table')
    unittest.main()