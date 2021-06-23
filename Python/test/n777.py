import sys
sys.path.append('..')

# from pyinst import *
# import pyvisa as visa
# import serial.tools.list_ports
# import LSR.LSRcontrol

import unittest
import random
import secrets
import time
import struct
import logging
import ctypes
import csv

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
# b.open()
dsp = Canopus(b)
ltc=LTC(b)   
cfg = ConfigurationOld(b)

# rm=visa.ResourceManager()
# ps= ModelE3631A('GPIB0::5::INSTR', 1)
# pm= ModelAQ2200_215('GPIB0::20::INSTR',4)
# wm = ModelAQ6150('GPIB0::7::INSTR')
# tec = ModelTC3625('COM22')
# n7752A =ModelN7752A('GPIB0::20::INSTR',6,60)

    
def test_tx_disable():
    if random.random() < 0.5:
        print('Hardware TX_DIS')
        b.pin_set('TXD', 1)
        time.sleep(1)
        b.pin_set('TXD', 0)
    else:
        print('Software TX_DIS')
        b.mdio_write_bit(0x010,13,1)
        time.sleep(0.1)
        b.mdio_write_bit(0x010,13,0)


def test_low_power():
    b.pin_set('LPW', 1)
    time.sleep(2)
    b.pin_set('LPW', 0)    
    
def test_reset():
    b.pin_set('MRST', 0)
    time.sleep(0.1)
    b.pin_set('MRST', 1)

    
def set_output_power():    
    val= random.randint(0xfb4f,0xfc7c)
    print ((val-65535)/100)
    b.mdio_write(0xb410, val)
    check_register_9008()


def test_switch_wavelength():
    print ("Target output power: ", ctypes.c_short(b.mdio_read(0xb410)).value/100)
    val= random.randint(40961, 41800)
    # print (val)
    val= int(hex(val), 16)
    # begval= time.time()
    b.mdio_write(0xb400, val)
    chanid= b.mdio_read(0xb400)
    chanid= chanid&0x7ff
    print ("Test channel id is : %d" %chanid)
    # enable9008= check_register_9008(begval)
    # print (sptime)
    # return sptime

def test_sw_and_setting_output():
    pwval= random.randint(0xfb4f,0xfc7c)
    print ("target output power is", (pwval-65536)/100)
    b.mdio_write(0xb410, pwval)
    wval= random.randint(40961, 41800)
    wval= int(hex(wval), 16)
    b.mdio_write(0xb400, wval)
    chanid= b.mdio_read(0xb400)
    chanid= chanid&0x7ff
    print ("Test channel id is : %d" %chanid)
    
def check_register_9008():
    sflag = False
    begval= time.time()
    for i in range(400):
        val= b.mdio_read(0x9008)
        if val==56:
            print ("APC And ABC are ready ", val)
            finval= time.time()
            sflag = True
            break
        else:
            finval= time.time()                              
    if not sflag:
        print ("not meet requirement")  
    enb9008= finval-begval         
    print ("ABC+APC+LaserTuning stability:",enb9008 )
    return  enb9008

    
if __name__ == '__main__':
    # for i in range(10):
        # print("Begin to test output power after enter ready")
        # print ("test %d times"%i)
        # test_reset()
        # while 1:
            # if b.mdio_read(0xB016) == 32:
                # break
        # for i in range(50):
            # # print ('PM', n74A.get_power_value())
            # print ('DDM',(ctypes.c_short(b.mdio_read(0xb4a0)).value/100))
    for i in range(30000):
        print("Begin to test tx disable")
        print ("test %d times"%i)
        test_tx_disable()
        while 1:
            if b.mdio_read(0xB016) == 32:
                break
        for i in range(50):
            # print ('PM', n74A.get_power_value())
            print ('DDM',(ctypes.c_short(b.mdio_read(0xb4a0)).value/100)) 
    # for i in range(3):
        # print("Begin to test setting output power")
        # print ("test %d times"%i)
        # set_output_power()
        # while 1:
            # if b.mdio_read(0x9008) == 56:
                # break
        # for i in range(50):
            # # print ('PM', n74A.get_power_value())
            # print ('DDM',(ctypes.c_short(b.mdio_read(0xb4a0)).value/100))            
    # for i in range(5):
        # print("Begin to test switch wavelength")
        # print ("test %d times"%i)
        # test_switch_wavelength()
        # while 1:
            # if b.mdio_read(0x9008) == 56:
                # break
        # for i in range(50):
            # # print ('PM', n74A.get_power_value())
            # print ('DDM',(ctypes.c_short(b.mdio_read(0xb4a0)).value/100)) 
    # for i in range(50):
        # print ("test %d times"%i)
        # test_sw_and_setting_output()
        # while 1:
            # if b.mdio_read(0x9008) == 56:
                    # break
        # for i in range(50):
            # # print ('PM', n74A.get_power_value())
            # print ('DDM',(ctypes.c_short(b.mdio_read(0xb4a0)).value/100))         