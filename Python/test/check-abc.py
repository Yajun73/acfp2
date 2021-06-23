import sys
sys.path.append('..')

import time
import struct
import secrets
import os
import ctypes

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.itla import ITLA
from chameleon.cdm import CDM
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.flash import Flash
 
def wait_dsp_locked(dsp, s):
    start = time.time()
    # while b.mdio_read(0x9007) != 0xff:
    while dsp.get_ism_status() != 0xff:
        time.sleep(1)
        print('wait dsp locked...')
        if time.time() - start > s:
            return False
    return True

def wait_abc_locked(s):
    start = time.time()
    while abc.stage_get_all() != 0x3f:
        time.sleep(1)
        print('wait abc locked...')
        if time.time() - start > s:
            return False
    return True

if __name__ == '__main__':
    import configparser
    cf = configparser.ConfigParser()
    if os.path.exists("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini") 
        SER_PORT  =  cf.get("device", "port")
    elif os.path.exists("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini") 
        SER_PORT  =  cf.get("device", "port")
    elif os.path.exists("../Webview/python/settings.ini"):
        cf.read("../Webview/python/settings.ini")
        SER_PORT  =  cf.get("device", "port")
    else:
        SER_PORT  =  'COM25'

    b = Broker()
    b.port = SER_PORT
    abc = ABC(b)
    dsp = Canopus(b)

    i = 0
    unlock_time = 0
    for i in range(2):
        target = -800
        print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value,'target=', target)

        b.mdio_write(0xb410, target)
        if not wait_dsp_locked(dsp, 2 * 60):
            print('error: can not lock -800, retry')
            continue

        target = -5000
        # while target <= -2000:
        #     print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value,'target=', target)
        #     b.mdio_write(0xb410, target)
        #     if wait_dsp_locked(dsp, 2 * 60):
        #         break
        #     print('can not lock, retry')
        #     target += 100

        # if wait_dsp_locked(dsp, 2 * 60):
        #     print('dsp locked, check abc')
        # else:
        #     print('dsp not locked...')
        #     continue
        b.mdio_write(0xb410, target)

        if wait_abc_locked(2 * 60):
            print('abc locked')
            continue

        print('abc not locked')
        unlock_time += 1

    print('unlock times=', unlock_time)