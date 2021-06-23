import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct

from chameleon.configuration import Configuration
from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC
from chameleon.cdm import CDM
from chameleon.ltc import LTC

PORTAL = 'COM25'
b = Broker()
b.port = PORTAL
dsp = Canopus(b)
ltc=LTC(b)   

class cfpTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass   

    def setUp(self):
        print("This is test case setup log!")
        check_module_ready()        
        
    def tearDown(self):
        pass
                       
    def est_hardware_reset(self):
        for i in range(2):
            module_hardware_reset()
            time.sleep(5)
            check_module_ready("Hardware_reset")

    def test_hardware_lopwr(self):
        for i in range(2):
            module_low_power()
            check_module_ready("hardware_lopwr")

    def est_software_reset(self):
        for i in range(500):
            b.mdio_write(0xb010, 0x8000)
            check_module_ready("soft_reset")

    def est_software_low_power(self):
        for i in range(10):
            b.mdio_write(0xb010, 0x4000)
            print("After lower power ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.01)
            b.mdio_write(0xb010, 0)
            check_module_ready("soft_low_power")
            
    def est_software_tx_off(self):
        for i in range(5):
            b.mdio_write(0xb010, 0x2000)
            print("After tx off ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.1)
            b.mdio_write(0xb010, 0)
            check_module_ready("tx_off")

    def estbugtxPower(self):
        orival= b.mdio_read(0xb410)
        # secval = b.mdio_write(0xb410,0xfc17)
        b.mdio_write(0xb410,0xfc17)
        for i in range(10):
            secval= b.mdio_read(0xb4a0)
            begval= time.time()
            print (begval)
            if int(secval) == 64535:
                runtime= time.time()
                print (runtime)
                print (int(runtime-begval))
                break
            else:
                runtime= time.time()
                print (runtime)
                print (int(runtime-begval))
 

    def estServiceSwitch(self):
        for i in range(20):
            b.pin_set('LPW', 1)
            time.sleep(1)
            b.mdio_write(0x900B, 0xf00)
            b.pin_set('LPW', 0)
            check_module_ready()
            check_dsp_status()
            zr_ber()
            b.pin_set('LPW', 1)
            time.sleep(1)
            b.mdio_write(0x900B, 0x400)
            b.pin_set('LPW', 0)
            check_module_ready()
            check_dsp_status()
            ber()
        
    @classmethod
    def tearDownClass(cls):
        pass
        
       
###  Function list

def check_module_ready(op="power_cycle"):
    begval= time.time()
    sflag= False
    for ii in range(600) :
        if b.mdio_read(0xB016) == 0x20:
            sflag= True
            endval= time.time()
            print ("Module enter Ready")
            break              
        else:
            time.sleep(1)
            print('Power-On Waiting Times:', ii)
            print('current status:', b.mdio_read(0xB016))
            
    if not sflag:
        raise ValueError("can't enter ready")
    else:
        runval= int(endval -begval)
        print ("The timing from %s to module ready is: "%op, runval)
    
def check_dsp_status():
    aflag= False
    for z in range(600):
        val=dsp.get_ism_status()
        if val==255:
            print('Dsp be locked:', val)
            aflag= True
            break
        else:        
            print ("waiting for dsp lock...",z)
            time.sleep(1)
        z+=1   
    if aflag:
        #pass
        test_ber(b, dsp)
    else:
        print ("dsp can't be locked and ignore test ber")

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
    
    
def module_tx_disable(sleepTime=2):
    print ("Begin to module tx disable and enable!")
    b.pin_set('TXD', 1)
    time.sleep(sleepTime)
    b.pin_set('TXD', 0)
    

def module_low_power(sleepTime=2):
    print ("Begin to module low power assert and deassert!")
    b.pin_set('LPW', 1)
    time.sleep(sleepTime)
    b.pin_set('LPW', 0)


def switchWM():
    check_dsp_status()
    print(b.mdio_read(0xb400))
    print ("Begin to switch wavelength")
    val= random.randint(41429, 41729) 
    val= int(hex(val), 16)
    b.mdio_write(0xb400, val)
    print(b.mdio_read(0xb400))
    time.sleep(15)
    check_dsp_status()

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

def ber():
    print ("Begin to test ber")
    b.mdio_write(0x906A, 0)
    dsp.SetHostIngressLanePolarity(0x62)
    time.sleep(3)
    dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
    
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
    dsp.TriggerMonitors()
    time.sleep(5)
    dsp.TriggerMonitors()
    for i in range(21):
        cha_egr = dsp.get_error_correction_statistics(0, 2)
        chc_egr = dsp.get_error_correction_statistics(2, 2)
        cha_ingr = dsp.get_error_correction_statistics(0, 1)
        chc_ingr = dsp.get_error_correction_statistics(2, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)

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
        log_file.flush()
        print(i)
        i+=1

def zr_ber():
    print ("Begin to test 400zr ber: ")
    dsp.SetPcsTestPatternGeneratorConfig(4,1,1,1)
    dsp.SetPcsTestPatternCheckerConfig(4,2,1,1)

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
    

if __name__ == '__main__':
    unittest.main()    
                