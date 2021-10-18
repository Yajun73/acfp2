import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct
import logging
import ctypes
import csv

# from pyinst import *
import pyvisa as visa
from chameleon.configuration import Configuration
from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC
from chameleon.cdm import CDM
from chameleon.ltc import LTC
from chameleon.configurationOld import ConfigurationOld

PORTAL = 'COM25'
b = Broker()
b.port = PORTAL
dsp = Canopus(b)
ltc=LTC(b)   
cfg = ConfigurationOld(b)
cfg.load()
# rm=visa.ResourceManager()
# n74A =ModelN7744A('USB0::0x0957::0x3718::MY48102247::INSTR',1,60)
# print (n74A.get_power_value())

# MY_PATH = "C:/CFP2-DCO-Neptune-GUI/Chameleon-Debug-Python-20200327/Python/test/log/"

# log_file0 = open("Chameleon-log.csv", 'a+')
# log_file0.write("Time, ID, Out_power \n")
# 
# log_file1 = open("Chameleon-log-reset.csv", 'a+')
# log_file1.write("Time, ReadyTime, stableTime, Gap \n")
# 
# log_file2 = open("Chameleon-log-tx-off.csv", 'a+')
# log_file2.write("Time, ReadyTime, stableTime, Gap \n")
# 
# log_file3 = open("Chameleon-log-Ready_Time_wavelength_switch.csv", 'a+')
# log_file3.write("Time, id, stableTime \n")
             
# # 1、创建一个logger 
# logger = logging.getLogger() 
# logger.setLevel(logging.DEBUG) 

# # 2、创建一个handler，用于写入日志文件 
# fh = logging.FileHandler('test.log') 
# fh.setLevel(logging.DEBUG) 

# # 再创建一个handler，用于输出到控制台 
# ch = logging.StreamHandler() 
# ch.setLevel(logging.DEBUG) 

# # 3、定义handler的输出格式（formatter）
# formatter = logging.Formatter('%(asctime)s - %(name)s - %(levelname)s - %(message)s') 

# # 4、给handler添加formatter
# fh.setFormatter(formatter) 
# ch.setFormatter(formatter) 

# # 5、给logger添加handler 
# logger.addHandler(fh) 
# logger.addHandler(ch) 



class cfp2Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass   

    def setUp(self):
        print("This is test case setup log!")
        # check_module_ready()
              
    def tearDown(self):
        pass
        
    def est_3hardware_reset(self):
        ls= put_into_execl("_Hardware_reset")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(30):
            print ("hardware reset %d times test"%i)
            module_hardware_reset()
            time.sleep(1)
            relTime= check2_module_ready("Hardware_reset")
            dspTime= check_dsp_status()
            ber()
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()                        

    def est_4hardware_low_power(self):
        ls= put_into_execl("_Hardware_Low_Power")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(10):
            print ("hardware low power %d times test"%i)        
            module_hardware_low_power()
            relTime= check2_module_ready("Hardware_low_power")
            dspTime= check_dsp_status()
            ber()
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()      

    def est_5hardware_Tx_disable(self):
        ls= put_into_execl("_Hardware_tx_disable")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(3):
            print ("hardware TX disable and enable %d times test"%i)        
            module_hardware_tx_disable()
            relTime= check2_module_ready("Hardware_tx_disable")
            dspTime= check_dsp_status()
            ber()
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()

    def est_1module_power_cycle(self):
        ls= put_into_execl("_Power_cycle")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(30):
            print ("Power cycle %d times test"%i)
            power_cycle()
            relTime= check2_module_ready()
            dspTime= check_dsp_status()
            ber()   
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()             

    def est_6software_reset(self):
        ls= put_into_execl("_Software_Reset")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))    
        for i in range(30):
            print ("Software reset %d times test"%i)
            b.mdio_write(0xb010, 0x8000)
            time.sleep(1)
            relTime= check2_module_ready("soft_reset")
            dspTime= check_dsp_status()
            ber()
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()   

    def est_7software_low_power(self):
        ls= put_into_execl("_Software_Low_Power")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(30):
            print ("Software Low power %d times test"%i)
            b.mdio_write(0xb010, 0x4000)
            print("After lower power ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.1)
            b.mdio_write(0xb010, 0)
            relTime= check2_module_ready("soft_low_power")
            dspTime= check_dsp_status()
            ber()           
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()   

    def est_2software_tx_off(self):
        ls= put_into_execl("_Software_Tx_OFF")
        ls[1].writerow(("ID", "Ready_Time", "DSP_LOCKING_Time"))
        for i in range(3):
            print ("Software Tx off %d times test"%i)
            b.mdio_write(0xb010, 0x2000)
            time.sleep(0.1)
            print("After tx off ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.1)
            b.mdio_write(0xb010, 0)
            relTime= check_module_ready("tx_off")            
            dspTime= check_dsp_status()
            ber()   
            ls[1].writerow((i, relTime, dspTime))
        ls[0].close()   

    def test_05sw_channel(self):
        switchWM()
        # specialswitchWM()
        # print ("111")
        # ber()
        
    # fixed
    def est_13configure_output_power(self):
        ls= put_into_execl("_Set_Ouput_Power")
        ls[1].writerow(("ID", "En_9008_Timing", "Outpower_stability_time"))
        for i in range(20):
            print("Test times:" , i)
            inival= (b.mdio_read(0xb4a0)-65535)/100
            print ("current output power val: ", inival)
            # val2= random.choice([0xfa87, 0xfa23, 0xfb4f, 0xfc17])
            frelist=[0xfc17, 0xfbb3, 0xfb4f, 0xfaeb, 0xfa87, 0xfa23]
            for val2 in frelist:
                print ("configure output power val: ", (val2-65535)/100)
                b.mdio_write(0xb410, val2)
                begval= time.time()
                enable9008= check_register_9008(begval)
                outpower= check_output_stability(val2)
                ls[1].writerow((i, enable9008, outpower))
            # val= apc_ready_timing()
            # ls[1].writerow((i, enable9008, val))
        ls[0].close()

    def est_12sw_channel_time(self):
        ls= put_into_execl("Switch_wv_time")
        ls[1].writerow(("ID", "En_9008_Timing", "Outpower_stability_time"))
        val2= b.mdio_read(0xb410)
        firstval= (b.mdio_read(0xb410)-65535)/100
        print ("first output power value is: ", firstval)
        for i in range(20):
            sflag = False
            val= b.mdio_read(0xb400)
            chanid= val&0x7ff
            print("Current channel id is : %d" %chanid)
            print("Begin to switch wavelength")
            val= random.randint(40961, 41922)
            print (val)
            val= int(hex(val), 16)
            begval= time.time()
            b.mdio_write(0xb400, val)
            chanid= b.mdio_read(0xb400)
            chanid= chanid&0x7ff
            print ("Test channel id is : %d" %chanid)
            enable9008= check_register_9008(begval)
            time.sleep(1)
            outpower= check_output_stability(val2)
            ls[1].writerow((i, enable9008, outpower))
            # val= apc_ready_timing()
            # ls[1].writerow((i, enable9008, val))
            check_dsp_status()
            # ber()
        ls[0].close()

    def est_9output_power_after_ready(self):
        # via ddm verified ,the output power stability need to 2s sometimes
        # via a/d value check output power about 100-300ms
        ls= put_into_execl("_outpower_after_ready")
        ls[1].writerow(("ID", "Ready_time", "En_9008_Timing", "Outpower_stability_time"))
        firstval= b.mdio_read(0xb410)
        for i in range(20):         
            module_hardware_reset()        
            readyTime= check_module_ready("Hardware_reset")
            begval= time.time()
            enable9008= check_register_9008(begval)
            outpower= check_output_stability(firstval)
            ls[1].writerow((i, readyTime, enable9008, outpower))
            # val= apc_ready_timing()
            # ls[1].writerow((i, readyTime, enable9008, val))
        ls[0].close()

    def est_8output_stability_tx_disable(self):
        ls= put_into_execl("_outpower_after_tx_disabe")
        ls[1].writerow(("ID", "Ready_time", "En_9008_Timing", "Outpower_stability_time"))
        firstval= b.mdio_read(0xb410)
        for i in range(20):
            b.pin_set('TXD', 1)
            time.sleep(2)
            b.pin_set('TXD', 0)
            readyTime= check_module_ready("tx-disable_enable")
            begval= time.time()
            enable9008= check_register_9008(begval)
            outpower= check_output_stability(firstval)
            # outpower= check_real_output_ts(firstval)
            ls[1].writerow((i, readyTime, enable9008, outpower))
            # val= apc_ready_timing()
            # ls[1].writerow((i, readyTime, enable9008, val))
        ls[0].close()

   
    def est_10short_time_output_power_stability(self):
        for i in range(20):
            realVals=[]
            ls= put_into_execl("_shortTime_output_power_stability")
            ls[1].writerow(("ID", "Out_Optical_Power"))
            for i in range(180):
                realval= (b.mdio_read(0xb4a0)-65535)/100
                ls[1].writerow((i,realval))
                realVals.append(realval)
                time.sleep(1)
            print (realVals)
            cmp = max(realVals)-min(realVals) 
            print ("short time 3min output power range stablity is +-", cmp)
            if cmp > 0.3:
                print ("#####error#####")
                print ("short time 3min output power isn't stable")
                #raise ValueError("short time 3min output power isn't stable")
        ls[0].close()

      
    def est_switch_B(self):
        # collect data for shaoyun
        b.pin_set('LPW', 1)
        time.sleep(5)
        b.mdio_write(0x900b, 0x505)
        # b.mdio_write(0x9006, 0x0001)
        # b.mdio_write(0x9005, 0x0001)
        b.mdio_write(0x9000, 0x1)
        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)     
        check_module_ready()
        check_dsp_status()
        str= dsp.GetTransceiverMode()
        print ("16qam-ps with OTU4:", str)
        print ("switch next one")
        b.pin_set('LPW', 1)
        time.sleep(5)
        b.mdio_write(0x900b, 0x505)
        # b.mdio_write(0x9006, 0x0001)
        # b.mdio_write(0x9005, 0x0001)
        b.mdio_write(0x9000, 0x2)
        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)     
        check_module_ready()
        check_dsp_status()
        str= dsp.GetTransceiverMode()
        print ("16qam-ps with OTUC2:", str)
        print ("switch next one")
        b.pin_set('LPW', 1)
        time.sleep(5)
        b.mdio_write(0x900b, 0x405)
        # b.mdio_write(0x9006, 0x0001)
        # b.mdio_write(0x9005, 0x0001)
        b.mdio_write(0x9000, 0x2)
        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)     
        check_module_ready()
        check_dsp_status()
        str= dsp.GetTransceiverMode()
        print ("QPSK with OTUC2:", str)
        print ("switch next one")
        b.pin_set('LPW', 1)
        time.sleep(5)
        b.mdio_write(0x900b, 0x405)
        # b.mdio_write(0x9006, 0x0001)
        # b.mdio_write(0x9005, 0x0001)
        b.mdio_write(0x9000, 0x1)
        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)     
        check_module_ready()
        check_dsp_status()
        str= dsp.GetTransceiverMode()
        print ("QPSK with OTU4:", str)
        # ber(0,1)  
       
    def est_switch_C(self):
        b.pin_set('LPW', 1)
        time.sleep(5)
        b.mdio_write(0x900b, 0x500)
        b.mdio_write(0x9006, 0x0203)
        b.mdio_write(0x9005, 0x0006)
        b.mdio_write(0x9000, 0x0002) 
        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)     
        check_module_ready()
        check_dsp_status()
        ber(2,3)


    def est_sw_issue(self):
        val= random.randint(40961, 41922)
        print (val)
        b.mdio_write(0xb400, val)
        for i in range(100):
            b.mdio_read(0x9008)
        val= random.randint(40961, 41922)
        print (val)
        b.mdio_write(0xb400, val)
        for i in range(100):
            b.mdio_read(0x9008)
        val= random.randint(40961, 41922)
        print (val)
        b.mdio_write(0xb400, val)
        for i in range(100):
            b.mdio_read(0x9008)
    
    def est_mdio_write_read(self):
        val=0.001
        for i in range(500):
            b.pin_set('MRST', 0)
            time.sleep(1)
            b.pin_set('MRST', 1)            
            print("test times: ", i)
            b.mdio_write(0x900b, 0x405)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x900b), 0x405)
            b.mdio_write(0x900b, 0x505)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x900b), 0x505)
            b.mdio_write(0x9006, 0x0203)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9006), 0x203)
            b.mdio_write(0x9006, 0x102)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9006), 0x102)
            b.mdio_write(0x9000, 0x2)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9000), 0x2)
            time.sleep(val)
            b.mdio_write(0x9000, 0x1)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9000), 0x1)
            b.mdio_write(0x9005, 0x6)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9005), 0x6)
            b.mdio_write(0x9005, 0x4)
            time.sleep(val)
            for j in range(10):
                self.assertEqual(b.mdio_read(0x9005), 0x4) 
                # b.pin_set('LPW', 0)

        
        # self.assertEqual(b.mdio_read(0x900b), 0x505)
        # self.assertEqual(b.mdio_read(0x9006), 0x203)
        # self.assertEqual(b.mdio_read(0x9005), 0x4)
        # self.assertEqual(b.mdio_read(0x9000), 0x1)
    @classmethod
    def tearDownClass(cls):
        pass


# if __name__ == '__main__':
    # unittest.main()  
    
# if __name__ == "__main__":
    # suite= unittest.TestSuite()
    # suite.addTest(cfp2Test("test_sw_channel"))
    
    # runner= unittest.TextTestRunner()
    # runner.run(suite)
    
###  Function list
def check_module_ready(op="power_cycle"):
    begval= time.time()
    sflag= False
    for ii in range(190000) :
        if b.mdio_read(0xB016) == 0x20:
            sflag= True
            endval= time.time()
            print ("Module enter Ready")
            break              
        else:
            pass
            # time.sleep(0.001)
            # print('Power-On Waiting Times:', ii)
            # print('current status:', b.mdio_read(0xB016))      
    if not sflag:
        raise ValueError("can't enter ready in 190s")
    else:
        runval= float(endval -begval)
        print ("The timing from %s to module ready is: "%op, runval)
    return  runval

def check2_module_ready(op="power_cycle"):
    begval= time.time()
    time.sleep(2)
    sflag= False
    for ii in range(190000) :
        if b.mdio_read(0xB016) == 0x20:
            sflag= True
            endval= time.time()
            print ("Module enter Ready")
            break              
        else:
            pass     
    if not sflag:
        raise ValueError("can't enter ready in 190s")
    else:
        runval= float(endval -begval)
        print ("The timing from %s to module ready is: "%op, runval)
    return  runval

def check_dsp_status():
    aflag= False
    begval= time.time()
    for z in range(600):
        val=b.mdio_read(0x9007)
        if val==255:
            print('Dsp be locked:', val)
            aflag= True
            endval= time.time()
            break
        else:        
            pass
        z+=1   
    if aflag:
        runval= float(endval -begval)
    else:
        print ("dsp can't be locked and ignore test ber")
    return  runval


def check_module_low_power():
    sflag= False
    for ii in range(10) :
        if b.mdio_read(0xB016) == 0x1:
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
    

def module_hardware_low_power(sleepTime=2):
    print("Begin to module low power assert and deassert!")
    b.pin_set('LPW', 1)
    time.sleep(sleepTime)
    b.pin_set('LPW', 0)


def switchWM():
    # b.mdio_write_bit(0x9016, 10, 1) #disable PM
    # b.mdio_write_bit(0x9016, 12, 1) #disable Polling    
    # This function for verify all wavelenth and check traffic 
    #check_dsp_status()
    firstval= b.mdio_read(0xb4a0)
    print ("target output power:", (firstval-65535)/100)
    val= b.mdio_read(0xb400)
    chanid= val&0x7ff
    print("Current channel id is : %d" %chanid)
    print("Begin to switch wavelength") 
    # val= random.randint(40961, 41922)
    #  for i in range(40961, 41121):tested 160 items
    for i in range(40961, 41922): #a001 -> 
        val= int(hex(i), 16)
        b.mdio_write(0xb400, val)
        echo= time.time()
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Test channel id is : %d" %chanid)         
        begval= time.time()
        check_register_9008(begval)
        check_output_stability(firstval)
        #check_dsp_status()
        # ber()

def specialswitchWM():
    #This function for verify special wavelength switch to abc/apc/tuning stable time
    check_dsp_status()
    for i in range(3):
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Current channel id is : %d" %chanid)
        print ("Begin to switch wavelength")
        # val= random.choice([41493, 41653])
        val= random.randint(40961, 41922)
        print (val)
        val= int(hex(val), 16)
        # nowait can retrieve real time
        b.mdio_write_nowait(0xb400, val)
        echo= time.time()
        val= b.mdio_read(0xb400)
        chanid= val&0x7ff
        print("Test channel id is : %d" %chanid)
        sflag = False
        for i in range(1200):
            val= b.mdio_read(0x9008)
            print (val)
            if val==56:
                print ("APC And ABC are ready")
                print ("Spent time", time.time()-echo)
                print (b.mdio_read(0xb400))
                sflag = True
                break
            else:
                time.sleep(0.1)
                print ("wait for one second", i)
                print (b.mdio_read(0xb400))                
        # check_dsp_status()
        # ber()
        
        
def testvoa_off_on():
    n7752A =ModelN7752A('GPIB0::20::INSTR',1)
    # print (n7752A.get_frequency())
    # print (n7752A.is_enabled())
    print ("begin to off/on voa and check ber")
    n7752A.enable(False)
    time.sleep(5)
    n7752A.enable(True)
    time.sleep(5)
    check_dsp_status()


def check_output_stability_with_short_time_verify(val, flag=True,wt=300):
    sflag = False
    ls= []
    begval= time.time()
    if flag:
        confval= (val-65535)/100
    else:
        confval= val/100
    print ("####config val: ", confval)
    # check outpower stability after module state come back ready 
    for i in range(wt):
        realval= (b.mdio_read(0xb4a0)-65535)/100
        if (confval-0.3)<(realval)<(confval+0.3):
            print ("haha", realval)
            finval= time.time()
            sflag = True
            break
        else:    
            time.sleep(0.01)
            print ((b.mdio_read(0xb4a0)-65535)/100)
    if not sflag:
        raise ValueError("not meet requirement")
    spt= finval-begval  
    print ("spend time for output stable:", spt)
    # check short time 3 min output power stability     
    if sflag:
        for i in range(180):
            realval= (b.mdio_read(0xb4a0)-65535)/100
            ls.append(realval)
            record_log(log_file0, i, realval)
            time.sleep(1)
    print (ls)
    cmp = max(ls)-min(ls) 
    print ("short time 3min output power range stablity is +-", cmp)
    if cmp > 0.3:
        print ("#####error#####")
        print ("short time 3min output power isn't stable")
        #raise ValueError("short time 3min output power isn't stable")
    return  spt,cmp 
  

def check_output_stability(val, flag=True,wt=300):
    sflag = False
    ls= []
    begval= time.time()
    if flag:
        confval= (val-65535)/100
    else:
        confval= val/100
    print ("####config val: ", confval)
    # check outpower stability after module state come back ready 
    for i in range(wt):
        realval= (b.mdio_read(0xb410)-65535)/100
        if (confval-0.3)<(realval)<(confval+0.3):
            print ("haha", realval)
            finval= time.time()
            sflag = True
            break
        else:    
            # time.sleep(0.01)
            print ((b.mdio_read(0xb410)-65535)/100)
    if not sflag:
        finval= time.time()
        print("output power can't stability in 3s and not meet requirement")
    spt= finval-begval  
    print ("spend time for output stable:", spt)
    return  spt


def check_output_power_stability_3min():
    for i in range(180):
        realval= (b.mdio_read(0xb410)-65535)/100
        ls.append(realval)
        record_log(log_file0, i, realval)
        time.sleep(1)
    print (ls)
    cmp = max(ls)-min(ls) 
    print ("short time 3min output power range stablity is +-", cmp)
    if cmp > 0.3:
        print ("#####error#####")
        print ("short time 3min output power isn't stable")
        #raise ValueError("short time 3min output power isn't stable")
    return 
       
def check_register_9008(begval):
    sflag = False
    epoch = time.time()
    epoch1 = time.time()
    
    for i in range(40000):
        val= b.mdio_read(0x9008)
        if val==56:
            print ("APC And ABC are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()            
            time.sleep(0.001)  
            
        if time.time() - epoch > 2:
            print("waiting 9008...")
            epoch = time.time()
        if time.time() - epoch1 > 60:
            print("9008 timeout...")
            sys.exit(1)
                             
    if not sflag:
        print (b.mdio_read(0x9008))
        print ("not meet requirement")  
        
    enb9008= finval-begval         
    print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  enb9008



# def check_real_output_ts(objval):
    # echo=time.time()
    # print ("#####")
    # print (n74A.get_power_value())
    # for i in range(1,100):
        # realval= n74A.get_power_value()
        # if (objval-0.3)<(realval)<(objval+0.3):
            # sptime= time.time()-echo
            # break
        # else:
            # print (realval)
            # time.sleep(0.001)
    # return  sptime     

            
def ber(chanA=0,chanB=2):
    # Give interface for verify traffic via DSP
    b.mdio_write(0x906a, 0)
    dsp.SetHostIngressLanePolarity(0x62)
    time.sleep(1)
    dsp.ResetTransceiver(2)
    dsp.SetOtuClientTestPatternGeneratorConfig(chanA,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(chanB,1,7,0,1)

    dsp.SetOtuClientTestPatternCheckerConfig(chanA,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(chanB,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(chanA,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(chanB,2,7,1)
    
    time.sleep(3)
    log_file = open("Chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, CHA BITs_Egress, CHA ERRORs_Egress, "\
                "CHC BITs_Egress, CHC ERRORs_Egress, "\
                "CHA Post_Egress, CHC Post_Egress, "\
                 "CHA BITs_Ingress, CHA ERRORs_Ingress, "\
                 "CHC BITs_Ingress, CHC ERRORs_Ingress, "\
                 "CHA Post_Ingress, CHC Post_Ingress, "\
                 "CHA PRBS_BITs_Egress, CHA PRBS_ERRORs_Egress, "\
                 "CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress, "\
                 "CHA PRBS_BITs_Ingress, CHA PRBS_ERRORs_Ingress, "\
                 "CHC PRBS_BITs_Ingress, CHC PRBS_ERRORs_Ingress\n")
    #log_file.write('Time, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')

    i = 0
    
    for i in range(6):
        dsp.TriggerMonitors()
        time.sleep(5)
        dsp.TriggerMonitors()
        cha_egr = dsp.get_error_correction_statistics(chanA, 2)
        chc_egr = dsp.get_error_correction_statistics(chanB, 2)
        cha_ingr = dsp.get_error_correction_statistics(chanA, 1)
        chc_ingr = dsp.get_error_correction_statistics(chanB, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanA,2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanB,2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanA,1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(chanB,1)

        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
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
            chc_ingr_prbs['accum_prbs_error_count']
            ))
        dsp.TriggerMonitors()
        print(i)
        i+=1
        
    dsp.SetOtuClientTestPatternGeneratorConfig(chanA,1,7,0,0)
    dsp.SetOtuClientTestPatternGeneratorConfig(chanB,1,7,0,0)

    dsp.SetOtuClientTestPatternCheckerConfig(chanA,1,7,0)
    dsp.SetOtuClientTestPatternCheckerConfig(chanB,1,7,0)
    dsp.SetOtuClientTestPatternCheckerConfig(chanA,2,7,0)
    dsp.SetOtuClientTestPatternCheckerConfig(chanB,2,7,0) 

def zr_ber():
    #This function for 400zr traffic verification 
    print ("Begin to test 400zr ber: ")
    # host side
    dsp.SetPcsTestPatternGeneratorConfig(4,1,1,1)
    dsp.SetPcsTestPatternCheckerConfig(4,2,1,1)
    # line side
    dsp.SetCoreCfecTestPatternGeneratorConfig(6,1)
    dsp.SetCoreCfecTestPatternCheckerConfig(6,1)


    log_file = open("chameleon-400zr-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, Bit_count, Error_count, "\
            "Resync_count, Accum_fas_bit_count, "\
            "accum_fas_error_count\n")
    i = 0
    for i in range (21):
        dsp.TriggerMonitors()
        rsp = dsp.get_PcsTestPatternCheckerStatistics(4,2)
        lineside = dsp.get_CoreCfecTestPatternCheckerCounters() 
        FAW= dsp.get_FawErrorStatistics()
        log_file.write('{},{},{},{},{},{}\n'.format(
        time.strftime("%Y%m%d%H%M%S"),
        lineside['bit_count'],
        lineside['error_count'],
        lineside['resync_count'],
        FAW['accum_fas_bit_count'],
        FAW['accum_fas_error_count']))
        print(i, lineside['bit_count'], lineside['error_count'], lineside['resync_count'], FAW['accum_fas_bit_count'], FAW['accum_fas_error_count'], FAW['accum_fas_error_count'] / FAW['accum_fas_bit_count'] )
        i += 1
        # time.sleep(1)
    
def apc_ready_timing():
    txK = cfg.config['txK'] / 10000000
    txB = cfg.config['txB'] / 10000000
    txpwr_pin = Ain(b, 'MPD_DC_ADC')    
    # self.from_lopwr_to_ready()                
    target = ctypes.c_int16(b.mdio_read(0xb410)).value
    print('target', target)
    # while b.mdio_read(0xB016) != 0x20:
        # time.sleep(0.01)
    epoch = time.time()    
    while(True):
        # real = ctypes.c_int16(b.mdio_read(0xb4a0)).value  # too slow
        real = (txK * txpwr_pin.dval + txB) * 100 
        print (real)
        diff = abs(real - target)
        if diff <= 30:
            val= time.time() - epoch
            print('real={}, diff={}, time={:.3f}s'.format(real, diff, val))
            break            
        pass
    return  val
    
def set_cd_range():
    min_cd = (b.mdio_read(0x9017) << 16) | b.mdio_read(0x9018)
    print(ctypes.c_int32(min_cd).value)
    min =  -15000
    b.mdio_write(0x9017, (min >> 16) & 0xffff)        
    b.mdio_write(0x9018, min & 0xffff)
    rsp = dsp.get_LineIngressFleCdRange()
    print(rsp)

    max_cd = (b.mdio_read(0x9019) << 16) | b.mdio_read(0x901A)
    print(ctypes.c_int32(max_cd).value)
    max = 15000
    b.mdio_write(0x9019, (max >> 16) & 0xffff)        
    b.mdio_write(0x901A, max & 0xffff)
    time.sleep(3)
    rsp = dsp.get_LineIngressFleCdRange()
    print(rsp)


def put_into_execl(name):
    CSV_FILE = "csvout" + name + ".csv"
    try:
        f = open(CSV_FILE, 'w', newline='')
    except:
        print ('File cannot be opened:', CSV_FILE)
        exit()
    writer = csv.writer(f)
    return f, writer

 