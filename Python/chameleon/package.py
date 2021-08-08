'''
main_bin = 'C:\\Users\\xianqing.shao62\\workspace_qsfp\\qdd-2a\\Firmware\\Segger\\Output\\Main Release\\Exe\\ZircoNeo-m.bin'
mainBin2Face = 'C:\\Users\\xianqing.shao62\\workspace_cfp\\gen2\\A-CFP2\\Release\\qdd_dimg.bin'
package.package_mainfile(main_bin, mainBin2Face)
'''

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

    MAX_MAIN_CODE_SIZE = 0x78000 # 60*8k=480k=0x78000
    MAX_MAIN_BLOCK_SIZE = 0x80000 #aducm410 fLash block size 512k
    MAX_MAIN_CODE_ADDR = MAX_MAIN_CODE_SIZE + MAX_MAIN_BLOCK_SIZE # 0xf8000, the old is 0x3d800

    MAX_MAIN_KEY1_ADDR = 0x0007FFC0
    MAX_MAIN_KEY2_ADDR = 0x0007FFC8
    # MAIN_TRIAL_RUN_FIRST_FLAG_ADDR = 0x1F000
    #MAIN_K1B1 = 0x00000001
    #MAIN_K2B1 = 0xFFFFFFFF

    # UPGRADE_BLOCK_SIZE = 128
    #
    # UPGRADE_COMMAND_STATUS_IDLE = 0
    # UPGRADE_COMMAND_STATUS_COMPLETED = 1
    # UPGRADE_COMMAND_STATUS_IN_PROGRESS = 2
    # UPGRADE_COMMAND_STATUS_FAILED = 3
    #
    # UPGRADE_FAILURE_REASON_NO_ERROR = 0
    # UPGRADE_FAILURE_REASON_CRC_IMAGE_ERROR = 1
    # UPGRADE_FAILURE_REASON_LENGTH_IMAGE_ERROR = 2
    # UPGRADE_FAILURE_REASON_FLASH_WRITE_ERROR = 3
    # UPGRADE_FAILURE_REASON_BAD_IMAGE_ERROR = 4
            
    FW_BIN_TAIL_LEN = 0x10    

    def __init__(self):
        pass
    # main_dimg.bin
    # block_A: Length = 512k
    # origin_bin(modify signature=0xff)
    # padding 0xff till MAX_MAIN_BLOCK_SIZE(except KEY1/2,Kernel_timeout)
    # block_B: copy from A (except KEY1/KEY2,Kernel_timeout), Length = 512k
    # block_A+B : Length = 1024k
    def package_mainfile(self, mainfilepath,packaged_file):
        if not os.path.exists(mainfilepath):
            print(mainfilepath,'does not exists!')
            return "main file does not exists"
        name_mainfile = mainfilepath.split('.')
        if (name_mainfile[len(name_mainfile) - 1] != 'bin'):
            return "main file type error!"
        with open(mainfilepath, 'rb') as mainfile:
            # origin bin
            bin = mainfile.read()
            length = len(bin)
            print("file size={:#x},the limit is {:#x}\n".format(length, self.MAX_MAIN_CODE_SIZE))
            if length > self.MAX_MAIN_CODE_SIZE:
                print('mainfile code size is too large, file size ={},limit is{}\n'.format(length,self.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            # modify signature
            bin_master_tmp = bytearray()
            bin_master_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
            bin_master_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
            bin_master_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
            flash0_data = bin_master_tmp
            length = len(flash0_data)
            # # padding till MAX_MAIN_CODE_SIZE(0x78000)
            # while length < self.MAX_MAIN_CODE_SIZE:
            #     flash0_data.append(0xff)
            #     length = length + 1
            # print('mainfile code length after append :',hex(len(flash0_data)))
            # padding till MAX_MAIN_KEY1_ADDR(0x7FFC0)
            while length < self.MAX_MAIN_KEY1_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            MAIN_K1B0 = b'\x04' + b'\x00'*3 + b'\x00'*4 #MAIN_K1B0 = 0x00000004
            flash0_data.extend(MAIN_K1B0) 
            MAIN_K2B0 = b'\x00'*4 + b'\x00'*4 #MAIN_K2B0 = 0x00000000
            flash0_data.extend(MAIN_K2B0)
            flash0_data.extend(b'\xff'*8)
            MAIN_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #MAIN_KERNEL_TIMEOUT = 0x000000c8
            flash0_data.extend(MAIN_KERNEL_TIMEOUT)
            length = len(flash0_data)
            print('mainfile block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE(0x80000)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            print('mainfile block length after append 0xff = ',hex(length))
            # BLOCK_B, COPY A_bin except KEY1/2
            # till MAX_MAIN_KEY1_ADDR
            flash0_data.extend(flash0_data[0:self.MAX_MAIN_KEY1_ADDR])
            print('copy mainfile block A to block B the length before key after append = ',hex(len(flash0_data)))
            # modify key
            MAIN_K1B1 = b'\x05' + b'\x00'*3 + b'\x00'*4 #MAIN_K1B1 = 0x00000005
            flash0_data.extend(MAIN_K1B1) 
            MAIN_K2B1 = b'\x00'*4 +  b'\x00'*4#MAIN_K2B1 = 0x00000000
            flash0_data.extend(MAIN_K2B1)
            flash0_data.extend(b'\xff'*8)
            MAIN_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #MAIN_KERNEL_TIMEOUT = 0x000000c8
            flash0_data.extend(MAIN_KERNEL_TIMEOUT)
            length = len(flash0_data)
            print('mainfile block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE*2
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            # length = len(flash0_data)
            print('the whole length of {} after copy = {:#x}'.format(os.path.basename(packaged_file),len(flash0_data)))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("{} package done".format(os.path.basename(packaged_file)))
        return "Success!"
    # abc_dimg.bin
    # block_A: Length = 512k
    # origin_bin[:len/256 * 256]
    # last_block(256): bin[len - len%256 :] + padding 0 + tail(0x10:padding_0+version+CRC)(Tail located at end of last valid data block(256bytes))
    # padding 0xff till MAX_MAIN_BLOCK_SIZE(except KEY1/2)
    # block_B: copy from A except KEY1/KEY2, Length = 512k

    # def package_abcfile(self, abcfilepath,packaged_file):
    #     if not os.path.exists(abcfilepath):
    #         print(abcfilepath,'does not exists!')
    #         return "abc file does not exists"
    #     name_abcfile = abcfilepath.split('.')
    #     if (name_abcfile[len(name_abcfile) - 1] != 'bin'):
    #         return "abc file type error!"
    #     with open(abcfilepath, 'rb') as abcfile:
    #         bin = abcfile.read()
    #         length = len(bin)
    #         bytes = bin[0 : length]
    #         # padding to 256*N ()
    #         flash0_data = bytearray(bytes)
    #         rest = (length + self.FW_BIN_TAIL_LEN) % Flash.NPSBF_BLOCK_SIZE
    #         if rest > 0: #padding to 256*N
    #             for i in range(0,Flash.NPSBF_BLOCK_SIZE - rest):
    #                 flash0_data.append(0)
    #                 length = length + 1
    #         print('slave length after append',hex(length))
    #         # add tail
    #         crc_slavefile = CRC32(DEFAULT_CRC32_INIT_VALUE,flash0_data,length)
    #         print('slave CRC32',hex(crc_slavefile))
    #         tail = b'\x00'*8 + flash0_data[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4] + struct.pack('<I',crc_slavefile)
    #         flash0_data.extend(tail)
    #         length = len(flash0_data)
    #         print('ABC file code length after append CRC tail',hex(length))
    #         # append 0xff till KEY1/2
    #         while length < self.MAX_MAIN_KEY1_ADDR:
    #             flash0_data.append(0xFF)
    #             length = length + 1
    #         # flash0_data_crc = bytearray()
    #         # flash0_data_crc[:] = flash0_data
    #         ABC_K1B0 = b'\x04' + b'\x00'*3 + b'\x00'*4 #ABC_K1B0 = 0x00000004
    #         flash0_data.extend(ABC_K1B0) 
    #         ABC_K2B0 = b'\x00'*4 + b'\x00'*4#ABC_K2B0 = 0x00000000
    #         flash0_data.extend(ABC_K2B0)
    #         flash0_data.extend(b'\xff'*8)
    #         SLAVE_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #SLAVE_KERNEL_TIMEOUT = 0x000000c8
    #         flash0_data.extend(SLAVE_KERNEL_TIMEOUT)
    #         length = len(flash0_data)
    #         print('ABC file block length after append key',hex(length))
    #         # append 0xff till MAX_MAIN_BLOCK_SIZE(0x80000,512k)
    #         while length < self.MAX_MAIN_BLOCK_SIZE:
    #             flash0_data.append(0xFF)
    #             length = length + 1 
    #         length = len(flash0_data)
    #         print('ABC file block length after append 0',hex(length))
    #         # BLOCK_B, COPY A_bin except KEY1/2
    #         flash0_data.extend(flash0_data[0:self.MAX_MAIN_KEY1_ADDR])
    #         length = len(flash0_data)
    #         print('copy ABC file block A to block B the length before key after append',hex(length))
    #         # add key1/2
    #         ABC_K1B1 = b'\x03' + b'\x00'*3 + b'\x00'*4 #ABC_K1B1 = 0x00000003
    #         flash0_data.extend(ABC_K1B1) 
    #         ABC_K2B1 = b'\x00'*4 + b'\x00'*4#ABC_K2B1 = 0x00000000
    #         flash0_data.extend(ABC_K2B1)
    #         flash0_data.extend(b'\xff'*8)
    #         SLAVE_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #SLAVE_KERNEL_TIMEOUT = 0x000000c8
    #         flash0_data.extend(SLAVE_KERNEL_TIMEOUT)
    #         length = len(flash0_data)
    #         print('ABC file block length after append key',hex(length))
    #         # append 0xff till 2*MAX_MAIN_BLOCK_SIZE(0x80000*2,512k*2)
    #         while length < (self.MAX_MAIN_BLOCK_SIZE*2):
    #             flash0_data.append(0xFF)
    #             length = length + 1 
    #         length = len(flash0_data)
    #         print('the whole length after copy',hex(length))
    #     with open(packaged_file, 'wb') as packagedfile:
    #         packagedfile.write(flash0_data)
    #     print("package done")
    #     return "Success!"

    # abc_dimg.bin
    # block_A: Length = 512k
    # origin_bin(modify signature=0xff)
    # padding 0xff till MAX_MAIN_BLOCK_SIZE(except KEY1/2,Kernel_timeout)
    # block_B: copy from A (except KEY1/KEY2,Kernel_timeout), Length = 512k
    # block_A+B : Length = 1024k
    def package_abcfile(self, abcfilepath,packaged_file):
        if not os.path.exists(abcfilepath):
            print(abcfilepath,'does not exists!')
            return "abc file does not exists"
        name_abcfile = abcfilepath.split('.')
        if (name_abcfile[len(name_abcfile) - 1] != 'bin'):
            return "abc file type error!"
        with open(abcfilepath, 'rb') as abcfile:
            # orgin bin
            bin = abcfile.read()
            length = len(bin)
            print("file size={:#x},the limit is {:#x}\n".format(length, self.MAX_MAIN_CODE_SIZE))
            if length > self.MAX_MAIN_CODE_SIZE:
                print('abcfile code size is too large, file size ={},limit is{}\n'.format(length,self.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            bin_slave_tmp = bytearray()
            bin_slave_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
            bin_slave_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
            bin_slave_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
            flash0_data = bin_slave_tmp
            length = len(flash0_data)
            # no need tail in double-img.bin
            # padding 0xff till KEY1/2
            # padding till MAX_MAIN_KEY1_ADDR(0x7FFC0)
            while length < self.MAX_MAIN_KEY1_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            # modify key1/key2/timeout
            ABC_K1B0 = b'\x04' + b'\x00'*3 + b'\x00'*4 #ABC_K1B0 = 0x00000004
            flash0_data.extend(ABC_K1B0) 
            ABC_K2B0 = b'\x00'*4 + b'\x00'*4#ABC_K2B0 = 0x00000000
            flash0_data.extend(ABC_K2B0)
            flash0_data.extend(b'\xff'*8)
            SLAVE_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #SLAVE_KERNEL_TIMEOUT = 0x000000c8
            flash0_data.extend(SLAVE_KERNEL_TIMEOUT)
            length = len(flash0_data)
            print('ABC file block length after append key=',hex(length))
            # append 0xff till MAX_MAIN_BLOCK_SIZE(0x80000,512k)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            print('ABC file block length after padding 0xff =',hex(len(flash0_data)))
            # BLOCK_B, COPY A_bin except KEY1/2
            flash0_data.extend(flash0_data[0:self.MAX_MAIN_KEY1_ADDR])
            print('copy ABC file block A to block B the length before key after append=',hex(len(flash0_data)))
            # add key1/2
            ABC_K1B1 = b'\x03' + b'\x00'*3 + b'\x00'*4 #ABC_K1B1 = 0x00000003
            flash0_data.extend(ABC_K1B1) 
            ABC_K2B1 = b'\x00'*4 + b'\x00'*4#ABC_K2B1 = 0x00000000
            flash0_data.extend(ABC_K2B1)
            flash0_data.extend(b'\xff'*8)
            SLAVE_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #SLAVE_KERNEL_TIMEOUT = 0x000000c8
            flash0_data.extend(SLAVE_KERNEL_TIMEOUT)
            print('ABC file block length after append key = ',hex(len(flash0_data)))
            # # padding till MAX_MAIN_BLOCK_SIZE*2
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            # length = len(flash0_data)
            print('the whole length of {} after copy = {:#x}'.format(os.path.basename(packaged_file),len(flash0_data)))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("{} package done".format(os.path.basename(packaged_file)))
        return "Success!"