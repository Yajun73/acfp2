import sys
import time
import struct
import os

from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout
from .crc32 import CRC32
from .flash import Flash
from .crc32 import DEFAULT_CRC32_INIT_VALUE
from .version import Version
from .common import dumpHex
from .flash import Flash
from .imc import IMC
from .crc32 import CRC32_old
from .crc32 import DEFAULT_CRC32_INIT_VALUE_OLD

class Package:

    MAX_MAIN_CODE_SIZE = 0x1d800 #118k, the old is 0x1cc00: 115k
    MAX_MAIN_BLOCK_SIZE = 0x20000 #aducm320 fLash block size 128k
    MAX_MAIN_CODE_ADDR = MAX_MAIN_CODE_SIZE + MAX_MAIN_BLOCK_SIZE # 0x3d800, the old is 0x3cc00
    MAX_MAIN_KEY1_ADDR = 0x1DFE0
    MAX_MAIN_KEY2_ADDR = 0x1DFE8
    MAIN_TRIAL_RUN_FIRST_FLAG_ADDR = 0x1F000
    #MAIN_K1B1 = 0x00000001
    #MAIN_K2B1 = 0xFFFFFFFF

    UPGRADE_BLOCK_SIZE = 128
       
    UPGRADE_COMMAND_STATUS_IDLE = 0
    UPGRADE_COMMAND_STATUS_COMPLETED = 1
    UPGRADE_COMMAND_STATUS_IN_PROGRESS = 2
    UPGRADE_COMMAND_STATUS_FAILED = 3
          
    UPGRADE_FAILURE_REASON_NO_ERROR = 0
    UPGRADE_FAILURE_REASON_CRC_IMAGE_ERROR = 1
    UPGRADE_FAILURE_REASON_LENGTH_IMAGE_ERROR = 2
    UPGRADE_FAILURE_REASON_FLASH_WRITE_ERROR = 3
    UPGRADE_FAILURE_REASON_BAD_IMAGE_ERROR = 4
            
    FW_BIN_TAIL_LEN = 0x10    

    def __init__(self):
        pass

    def package_mainfile(self, mainfilepath,packaged_file):
        if not os.path.exists(mainfilepath):
            print(mainfilepath,'does not exists!')
            return "main file does not exists"
        name_mainfile = mainfilepath.split('.')
        if (name_mainfile[len(name_mainfile) - 1] != 'bin'):
            return "main file type error!"
        with open(mainfilepath, 'rb') as mainfile:
            bin = mainfile.read()
            length = len(bin)
            print("file size={}({}h),the limit is {} ({}h)\n".format(length,hex(length),self.MAX_MAIN_CODE_SIZE,hex(self.MAX_MAIN_CODE_SIZE)))
            if length > (self.MAX_MAIN_CODE_SIZE - self.FW_BIN_TAIL_LEN):
                print('mainfile code size is too large, file size ={},limit is{}\n'.format(length,self.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            bytes = bin[0 : length]
            flash0_data = bytearray(bytes)
            while length < (self.MAX_MAIN_CODE_SIZE - self.FW_BIN_TAIL_LEN):
                flash0_data.append(0)
                length = length + 1
            print('mainfile code length after append 0',hex(length))
            crc_mainfile = CRC32(DEFAULT_CRC32_INIT_VALUE,flash0_data,length)
            print('mainfile CRC32',hex(crc_mainfile),hex(len(flash0_data)))
            tail = b'\x00'*8 + bin[0x11c:0x120] + struct.pack('<I', crc_mainfile) #
            flash0_data.extend(tail)
            length = len(flash0_data)
            print('mainfie code length after append CRC tail',hex(length))
            while length < self.MAX_MAIN_KEY1_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            MAIN_K1B0 = b'\x04' + b'\x00'*3 + b'\x00'*4 #MAIN_K1B0 = 0x00000004
            flash0_data.extend(MAIN_K1B0) 
            MAIN_K2B0 = b'\x00'*4 + b'\x00'*4 #MAIN_K2B0 = 0x00000000
            flash0_data.extend(MAIN_K2B0)
            length = len(flash0_data)
            print('mainfile block length after append key',hex(length))
            #while length < (self.MAIN_TRIAL_RUN_FIRST_FLAG_ADDR):
            #    flash0_data.append(0xFF)
            #    length = length + 1
            #FLAG = b'\x5A'*4 + b'\x00'*4 #FLAG = 0x5A5A5A5A
            #flash0_data.extend(FLAG)
            #length = len(flash0_data)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            print('mainfile block length after append 0',hex(length))
            flash0_data.extend(flash0_data[0:self.MAX_MAIN_KEY1_ADDR])
            length = len(flash0_data)
            print('copy mainfile block A to block B the length before key after append',hex(length))
            MAIN_K1B1 = b'\x03' + b'\x00'*3 + b'\x00'*4 #MAIN_K1B1 = 0x00000003
            flash0_data.extend(MAIN_K1B1) 
            MAIN_K2B1 = b'\x00'*4 +  b'\x00'*4#MAIN_K2B1 = 0x00000000
            flash0_data.extend(MAIN_K2B1)
            length = len(flash0_data)
            print('mainfile block length after append key',hex(length))
            #while length < (self.MAIN_TRIAL_RUN_FIRST_FLAG_ADDR):
            #    flash0_data.append(0xFF)
            #    length = length + 1
            #FLAG = b'\x5A'*4 + b'\x00'*4 #FLAG = 0x5A5A5A5A
            #flash0_data.extend(FLAG)
            #length = len(flash0_data)
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            print('the whole length after copy',hex(length))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("package done")
        return "Success!"
    
    def package_abcfile(self, abcfilepath,packaged_file):
        if not os.path.exists(abcfilepath):
            print(abcfilepath,'does not exists!')
            return "abc file does not exists"
        name_abcfile = abcfilepath.split('.')
        if (name_abcfile[len(name_abcfile) - 1] != 'bin'):
            return "abc file type error!"
        with open(abcfilepath, 'rb') as abcfile:
            bin = abcfile.read()
            length = len(bin)
            bytes = bin[0 : length]
            flash0_data = bytearray(bytes)
            rest = (length + self.FW_BIN_TAIL_LEN) % 0x100
            if rest > 0:
                for i in range(0,0x100 - rest):
                    flash0_data.append(0)
                    length = length + 1
            print('slave length after append',hex(length))
            crc_mainfile = CRC32(DEFAULT_CRC32_INIT_VALUE,flash0_data,length)
            print('slave CRC32',hex(crc_mainfile))
            tail = b'\x00'*8 + flash0_data[0x11c:0x120] + struct.pack('<I',crc_mainfile)
            flash0_data.extend(tail)
            length = len(flash0_data)
            print('ABC file code length after append CRC tail',hex(length))
            while length < self.MAX_MAIN_KEY1_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data_crc = bytearray()          
            flash0_data_crc[:] = flash0_data
            ABC_K1B0 = b'\x04' + b'\x00'*3 + b'\x00'*4 #ABC_K1B0 = 0x00000004
            flash0_data.extend(ABC_K1B0) 
            ABC_K2B0 = b'\x00'*4 + b'\x00'*4#ABC_K2B0 = 0x00000000
            flash0_data.extend(ABC_K2B0)
            length = len(flash0_data)
            print('ABC file block length after append key',hex(length))
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            print('ACB file block length after append 0',hex(length))
            flash0_data.extend(flash0_data[0:self.MAX_MAIN_KEY1_ADDR])
            length = len(flash0_data)
            print('copy ABC file block A to block B the length before key after append',hex(length))
            ABC_K1B1 = b'\x03' + b'\x00'*3 + b'\x00'*4 #ABC_K1B1 = 0x00000003
            flash0_data.extend(ABC_K1B1) 
            ABC_K2B1 = b'\x00'*4 + b'\x00'*4#ABC_K2B1 = 0x00000000
            flash0_data.extend(ABC_K2B1)
            length = len(flash0_data)
            print('ABC file block length after append key',hex(length))
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            print('the whole length after copy',hex(length))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("package done")
        return "Success!"