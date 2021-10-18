'''
usage:
python upgrade-fw.py -h
python upgrade-fw.py -m chameleon-merged-fw-v247.bin
python upgrade-fw.py -r 20d31 -p COM3
python upgrade-fw.py -r 20d31 --tag lijun -p COM3

python upgrade-fw.py -b ../../Release/20d14/chameleon-merged-fw-20d14.bin -p COM3
python upgrade-fw.py -b ../../Release/20d14/MERGE_20d14_o_dsp.bin -p COM3
python upgrade-fw.py --copy -p COM3
python upgrade-fw.py --nvr NVR-chameleon.xlsx -p COM3
python upgrade-fw.py --cfg config-template-dual-33.xlsx -p COM3
python upgrade-fw.py --oldconfig config-template-single-16qam-33.xlsx -p COM3
python upgrade-fw.py --oldconfig config-template-single-qpsk-33.xlsx -p COM3
python upgrade-fw.py --clearcfg -p COM3
python upgrade-fw.py --clearnvr -p COM3
python upgrade-fw.py --eraseimageb -p COM3
python upgrade-fw.py --exportcfg ../tmp/demo.xlsx -p COM3
python upgrade-fw.py --activatex -p COM3
python upgrade-fw.py --activate -p COM3

# new
python upgrade-fw.py -r 20d31 -p COM3
python npsbf.py -m ../../Release/20d31/chameleon-main-20d31.bin -s ../../Release/20d31/chameleon-slave-20d31.bin -b ../../Release/20d31/MERGE_20d31_o_dsp.bin -w -v
python npsbf.py -m ../../Release/20d31/chameleon-main-20d31.bin -s ../../Release/20d31/chameleon-slave-20d31.bin -d ../../Release/flash_image_normal_v0_14_9_0_N.bin -dr 0x000e0900 -b ../../Release/20d31/MERGE_20d31_w_dsp_14_9_0.bin -w -v

python upgrade-fw.py -b ../../Release/20d31/chameleon-merged-fw-20d31.bin -p COM3
python upgrade-fw.py -b ../../Release/20d31/chameleon-merged-fw-20d31.bin --oldformat 1 -p COM3
python upgrade-fw.py -b ../../Release/20d31/MERGE_20d31_o_dsp.bin -p COM3
python upgrade-fw.py -b ../../Release/20d31/MERGE_20d31_w_dsp_14_9_0.bin -p COM3

python upgrade-fw.py -b ../../Release/bad_fw_0x45000.bin -p COM3
python upgrade-fw.py -b ../../Release/bad_fw_0x50000.bin -p COM3
python upgrade-fw.py -b ../../Release/bad_fw_0x55000.bin -p COM3
python upgrade-fw.py -b ../../Release/bad_fw_0x60000.bin -p COM3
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
from chameleon.configuration import Configuration
from chameleon.imc import IMC
from chameleon.upgradetest import UpgradeTest
from chameleon.package import Package
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.version import Version
from chameleon.common import dumpHex
import pandas as pd
import shutil
    
if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Master MCU Firmware UpgradeTest Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM19',
                        help='COM Port name of host EVB')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = False,
                        help='module firmware Binary filename.')
    parser.add_argument('--oldformat',
                        action='store',
                        default = False,
                        help='Use old format FW.')
    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default = False,
                        help='Download the Binary.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default = False,
                        help='Verify CRC after download.')
    parser.add_argument('--activate',
                        action='store_true',
                        default = False,
                        help='activate another image.')
    parser.add_argument('--activatex',
                        action='store_true',
                        default = False,
                        help='force activate another image.')    
    parser.add_argument('-c',
                        '--copy',
                        action='store_true',
                        default = False,
                        help='Copy image from active to inactive.')
    parser.add_argument('--copyx',
                        action='store_true',
                        default = False,
                        help='force to copy image from active to inactive.')    
    parser.add_argument('--run',
                        action='store_true',
                        default = False,
                        help='try run another image.')    
    parser.add_argument('-m',
                        '--merge',
                        action='store',
                        default = False,
                        help='preprocess, merge two bin files into one merged file, for example, merged-fw-v0.2.5.2.bin')
    parser.add_argument('-cfg',
                        '--cfg',
                        action='store',
                        default = False,
                        help='download Config table')
    parser.add_argument('-nvr',
                        '--nvr',
                        action='store',
                        default = False,
                        help='download NVR table')
    parser.add_argument('-oldcfg',
                        '--oldconfig',
                        action='store',
                        default = False,
                        help='download the old config table')
    parser.add_argument('-r',
                        '--release',
                        action='store',
                        default = False,
                        help='generate all Release files under the release directory')
    parser.add_argument('--tag',
                        action='store',
                        default = '',
                        help='tag of release')    
    parser.add_argument('--force',
                        action='store_true',
                        default = False,
                        help='Force to upgrade without trial run')
    parser.add_argument('--clearkey2',
                        action='store_true',
                        default = False,
                        help='clear current image key2')    
    parser.add_argument('--keyinfo',
                        action='store_true',
                        default = False,
                        help='display current image key')    
    parser.add_argument('--clearcfg',
                        action='store_true',
                        default = False,
                        help='Clear new config talbe')
    parser.add_argument('--clearnvr',
                        action='store_true',
                        default = False,
                        help='Clear NVR talbe')
    parser.add_argument('--eraseimageb',
                        action='store_true',
                        default = False,
                        help='Erase Image B')
    parser.add_argument('--exportcfg',
                        action='store',
                        default = False,
                        help='Export new config talbe to PC')
    arguments = parser.parse_args()

    epoch = time.time()
        
    broker = Broker()
    broker.port = arguments.port
    flash = Flash(broker)        
    imc = IMC(broker)
    upgrade = UpgradeTest(broker)
        
    if arguments.binary:
        print(arguments.binary)
        run_ver = Version(broker)        
        crc_info = upgrade.get_file_crc_info(arguments.binary)        
        print('running FW version = {}, target version = {}'.format(hex(run_ver.val['A_image']), hex(crc_info['version'])))   
        if crc_info['is_new_format'] and run_ver.val['A_image'] < 0x20b00:
           print("please old format FW to upgrade")
           sys.exit(0) 

        # broker.mdio_write_bit(0x9016, 6, 1) # enable oldformat
        # if crc_info['is_new_format'] == 0:   
        #     if not arguments.oldformat:
        #         print("old format is invalid.")
        #         sys.exit(0)
        #     else:
        #         broker.mdio_write_bit(0x9016, 6, 1) # enable oldformat
        #         print(arguments.oldformat)

        #     file_size = os.path.getsize(arguments.binary)                                      
        #     if file_size < 120000 or file_size > 240000:
        #         print("FW file size is invalid")
        #         sys.exit(0)  
            
        #     if crc_info['version'] < 0x20000:
        #         print(crc_info)
        #         print("invalid FW version")
        #         sys.exit(0)  

        # broker.mdio_write_bit(0x9016, 14, 1) #disable CRC
        status = upgrade.start()
        if status != 'Success!':
            print('start failed:', status)
            sys.exit(0)
        print('start Success')
                                        
        status = upgrade.download(arguments.binary)    
        if status != 'Success!':
            print('download failed:', status)
            sys.exit(0)
        print('download Success!')
        broker.mdio_write_bit(0x9016, 6, 0) # disable old format
        
        status = upgrade.complete()
        if status != 'Success!':
            print('complete failed:', status)
            # sys.exit(0)
        print('complete Success!')

        current_image = upgrade.ReadCurrentImage()
        if current_image == 'A':
            run_image = 'B'
        else:
            run_image = 'A'
            
        # status = upgrade.run_image(run_image)
        # if status != 'Success!':
        #     print('run_image failed:', run_image)
        #     sys.exit(0)
        # print('run_image Success!', run_image)

        status = upgrade.run() # run another image
        if status != 'Success!':
            print("run {} failed".format(run_image))
            sys.exit(0)
        print("run {} Success!".format(run_image))
        
        status = upgrade.commit(run_image)
        if status != 'Success!':
            print('commit failed:', run_image)
            sys.exit(0)
        print('commit Success!', run_image)
                        
        print('UpgradeTest done, time: {:.3f} s'.format(time.time() - epoch))        
        sys.exit(0)

