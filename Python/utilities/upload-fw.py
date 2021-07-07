'''
usage:
b.mdio_write(0x90ef, 0) # set n_cycle = 1
python upload-fw.py -b fcr_cycle_1.bin --type 0x67 --size 0x80 -p COM3
python upload-fw.py --show fcr_cycle_1.bin --type 0x67 -p COM3

b.mdio_write(0x90ef, 4) # set n_cycle = 5
python upload-fw.py -b fcr_cycle_5.bin --type 0x67 -p COM3
python upload-fw.py --show fcr_cycle_5.bin --type 0x67 -p COM3

b.mdio_write(0x90ef, 0)
python upload-fw.py -b adc_cycle_1.bin --type 0x17 -p COM3
python upload-fw.py --show adc_cycle_1.bin --type 0x17 -p COM3

b.mdio_write(0x90ef, 4)
python upload-fw.py -b adc_cycle_5.bin --type 0x17 -p COM3
python upload-fw.py --show adc_cycle_5.bin --type 0x17 -p COM3

python upload-fw.py -b SN_33_config.bin --type 0x1 -p COM3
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
from chameleon.upload import Upload
from chameleon.crc32 import CRC32
from chameleon.common import dumpHex
from chameleon.canopus import Canopus
from chameleon.canopus_enum import *
from chameleon.canopus_api_old import CanopusApi
from chameleon.star import FcrDu, AdcDu        

import shutil
    
if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Master MCU Firmware upload Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM19',
                        help='COM Port name of host EVB')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = False,
                        help='upload data filename.')
    parser.add_argument('--type',
                        action='store',
                        default = 0x67,
                        help='upload type.')  
    parser.add_argument('--size',
                        action ='store',
                        default = 0x80,
                        help='max upload block size')     
    parser.add_argument('--show',
                        action='store',
                        default = False,
                        help='input data filename.')
    
    arguments = parser.parse_args()
    broker = Broker()
    broker.port = arguments.port
    flash = Flash(broker)        
    upload = Upload(broker)
    dsp = Canopus(broker)
    ca = CanopusApi(dsp)

    epoch = time.time()
    if arguments.binary:
        if not arguments.size:
            raise ValueError("invalid size")

        if not arguments.type:
            raise ValueError("invalid type")
        
        if isinstance(arguments.size, str):
            upload_block_size = int(arguments.size, 16)    
        else:
            upload_block_size = arguments.size
             
        if isinstance(arguments.type, str):            
            upload_type = int(arguments.type, 16) # 0x67 -> constellation    
        else: 
            upload_type = arguments.type
        
        print("file=", arguments.binary, "type=", hex(upload_type), 'size=', hex(upload_block_size))

        status = upload.start(upload_block_size, upload_type)
        if status != 'Success!':
            print('start failed:', status)
            sys.exit(0)
        print('start Success')
                                        
        status = upload.upload(arguments.binary)    
        if status != 'Success!':
            print('upload failed:', status)
            sys.exit(0)
        print('upload Success!')
        
    if arguments.show:
        if not arguments.type:
            raise ValueError("invalid type")
        
        if isinstance(arguments.type, str):            
            type = int(arguments.type, 16)
        else: 
            type = arguments.type

        upload_type = type & 0xf        
        if upload_type == Upload.UPLOAD_TYPE_CONSTELLATION:
            signal_source = type >> 4 & 0xf
        if signal_source == 6:
            obj = FcrDu(ca)
        elif signal_source == 1:
            obj = AdcDu(ca)
        else:
            print('invalid signal_source', signal_source)
            sys.exit(0)

        obj.get_data_from_file(arguments.show)
        obj.show()
        # else:
        #     print('invalid upload type', upload_type)

    print('done, time: {:.3f} s'.format(time.time() - epoch))

