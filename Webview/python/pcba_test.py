import sys
sys.path.append(r'..\..')

from Python.chameleon.broker import Broker
import configparser
import serial
import time
import random
import host
import os

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def btn_test():
    # time.sleep(2)
    # pcba_testcases = [
    #     'MCU_PRG_CNTL1',
    #     'MCU_PRG_CNTL2',
    #     'MCU_PRG_CNTL3',
    #     'MCU_TX_DIS',
    #     'MCU_MOD_LOPWR',
    #     'MOD_RSTn',
    #     'PRG_ALRM3',
    #     'PRG_ALRM2',
    #     'PRG_ALRM1',
    #     'RX_LOS',
    #     'MOD_ABS',
    #     'GLB_ALRMn',
    #     'CASE_THM_ADC',
    #     'PCB_THM_ADC',
    #     'MDIO'
    # ]
    
    # pcba_testcases_dict = {}
    # for a in pcba_testcases:
    #     if a == 'MCU_PRG_CNTL1':
    #         val = host.get_gpio_by_pin_name(a)
    #         print(a)
    #         print(val)
    #         pcba_testcases_dict.update({a: 1})
    #     else:
    #         val = random.randint(0,1)
    #         pcba_testcases_dict.update({a: val})

    # print(str(pcba_testcases_dict))
    # return(pcba_testcases_dict)
    os.system('python test_pcbagpio.py')

    # report_txt = ''
    with open('UnittestTextReport.txt') as f:
        lines = f.readlines()
        print(lines)

    return(lines)



