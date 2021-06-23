'''
usage:
python upgrade-fw.py -h
python upgrade-fw.py -main chameleon-main-packaged-fw-v247.bin
python upgrade-fw.py -abc chameleon-abc-packaged-fw-v247.bin
'''
import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time
import configparser
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.imc import IMC
from chameleon.upgrade import Upgrade
from chameleon.package import Package
from chameleon.crc32 import CRC32
from chameleon.version import Version
from chameleon.common import dumpHex
import pandas as pd
import shutil

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Main and ABC MCU Firmware Package Utility')
    parser.add_argument('-main',
                        '--packagemain',
                        action='store',
                        default = False,
                        help='preprocess, package raw bin files into flash whole block bin file, for example, chameleon-main-packaged-fw-v247.bin')
    parser.add_argument('-abc',
                        '--packageABC',
                        action='store',
                        default = False,
                        help='preprocess, package raw bin files into flash whole block bin file, for example, chameleon-abc-packaged-fw-v247.bin')
    arguments = parser.parse_args()
    broker = Broker()
    flash = Flash(broker)        
    imc = IMC(broker)
    package = Package()
    epoch = time.time()

    if arguments.packagemain:
        print(arguments.packagemain)
        main_file = '../raw_bin/Main_CFP2DCO.bin'
        status = package.package_mainfile(main_file, arguments.packagemain)
        if status != 'Success!':
            print('package main file failed:', status)
            sys.exit(0)
        print('package Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.packageABC:
        print(arguments.packageABC)
        ABC_file = '../raw_bin/ABC_CFP2DCO.bin'
        status = package.package_abcfile(ABC_file, arguments.packageABC)
        if status != 'Success!':
            print('package ABC file failed:', status)
            sys.exit(0)
        print('package Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)