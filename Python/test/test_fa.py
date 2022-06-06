# coding=utf8
import os
import time
import sys
import matplotlib.pyplot as plt
from math import *
from collections import deque
import numpy as np
import random
import struct

sys.path.append('..')

from chameleon.broker import Broker


SER_PORT = 'COM3'

b = Broker()
b.port = SER_PORT


def get_all_regs_info():
    #get fw version
    a_fw_image = (b.mdio_read(0xd804) << 16) | b.mdio_read(0xd805)
    b_fw_image = (b.mdio_read(0xd806) << 16) | b.mdio_read(0xd807)
    running_is_B = (b.mdio_read(0xB051) >> 12 & 1) == 1
    if running_is_B:
        active_fw_image = b_fw_image
        inactive_fw_image = a_fw_image
    else:
        active_fw_image = a_fw_image
        inactive_fw_image = b_fw_image
    #get module sn
    module_sn = get_module_sn()
    test_dir = "./Test_Records/aCFP2/record_SN({})_FW({})_{}".format(
        module_sn, hex(active_fw_image), time.strftime("%Y%m%d%H%M%S"))
    print(test_dir)
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    log_file = open(os.path.join(test_dir, "log_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
    log_file.write('addr, hex_value, value\n')
    for reg in range(0x8000,0x81ff):
        val = b.mdio_read(reg)
        print("{:#x} = {:#x}".format(reg,val))
        log_file.write("{:#x}, {:#x}, {}\n".format(reg,val,val))
        log_file.flush()
    for reg in range(0xac00,0xafff):
        val = b.mdio_read(reg)
        print("{:#x} = {:#x}".format(reg,val))
        log_file.write("{:#x}, {:#x}, {}\n".format(reg,val,val))
        log_file.flush()
    for reg in range(0xb000,0xbfff):
        val = b.mdio_read(reg)
        print("{:#x} = {:#x}".format(reg,val))
        log_file.write("{:#x}, {:#x}, {}\n".format(reg,val,val))
        log_file.flush()
    for reg in range(0x9000,0x9cff):
        val = b.mdio_read(reg)
        print("{:#x} = {:#x}".format(reg,val))
        log_file.write("{:#x}, {:#x}, {}\n".format(reg,val,val))
        log_file.flush()
    for reg in range(0xd800,0xd818):
        val = b.mdio_read(reg)
        print("{:#x} = {:#x}".format(reg,val))
        log_file.write("{:#x}, {:#x}, {}\n".format(reg,val,val))
        log_file.flush()
    log_file.close()


def get_module_sn():
    module_sn_str = ''
    for reg in range(0x8044, 0x8044 + 16):
        ret = b.mdio_read(reg)
        module_sn_str = module_sn_str + chr(ret)
    return module_sn_str.rstrip()


if __name__ == '__main__':
    get_all_regs_info()
    sys.exit(0)
