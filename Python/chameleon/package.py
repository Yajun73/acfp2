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
from .upgrade import Upgrade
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
        k1b0=4
        k2b0=0
        k1b1=3
        k2b1=0
        with open(mainfilepath, 'rb') as mainfile:
            # origin bin
            bin = mainfile.read()
            length = len(bin)
            # print("file size={:#x},the limit is {:#x}".format(length, self.MAX_MAIN_CODE_SIZE))
            if length > self.MAX_MAIN_CODE_SIZE:
                print('mainfile code size is too large, file size ={},limit is{}\n'.format(length,self.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            # modify signature,move to Firmware
            bin_master_tmp = bytearray()
            # bin_master_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
            # bin_master_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
            # bin_master_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
            bin_master_tmp.extend(bin)
            flash0_data = bin_master_tmp

            # padding till ACTIVE_IMAGE_USTATE_ADDRESS, then set image ustate
            length = len(flash0_data)
            while length < Flash.ACTIVE_IMAGE_USTATE_ADDRESS:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data.extend(struct.pack('<Q', Upgrade.USTATE_LIST.index('SA3'))) # 0x0007A000
            # padding till ACTIVE_VALID_FLAG_ADDR, then set valid flag, for run_flag, commit_flag are not necessary
            length = len(flash0_data)
            while length < Flash.ACTIVE_VALID_FLAG_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data.extend(struct.pack('<Q', Flash.STA_VALID_VALUE)) # 0x7C020
            # padding till Flash.K1B0_ADDR(0x7FFC0)
            length = len(flash0_data)
            while length < Flash.K1B0_ADDR:  # 0x0007FFC0
                flash0_data.append(0xFF)
                length = length + 1

            flash0_data.extend(struct.pack('<Q', k1b0)) # K1B0, 0x0007FFC0
            flash0_data.extend(struct.pack('<Q', k2b0))  # K2B0, 0x0007FFC8
            flash0_data.extend(b'\xff'*8)  # 0x0007FFD0
            flash0_data.extend(struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))  # Block 1 KERNEL_TIMEOUT, 0x0007FFD8
            # print('mainfile block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE(0x80000)
            length = len(flash0_data)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            length = len(flash0_data)
            # print('mainfile block length after append 0xff = ',hex(length))

            # BLOCK_B, COPY A_bin except KEY1/2
            # till Flash.K1B0_ADDR, to keep valid_flag and image_state the same
            flash0_data.extend(flash0_data[0:Flash.K1B0_ADDR])
            # print('copy mainfile block A to block B the length before key after append = ',hex(len(flash0_data)))
            # modify key
            flash0_data.extend(struct.pack('<Q', k1b1))  # K1B1, 0x000FFFC0
            flash0_data.extend(struct.pack('<Q', k2b1))  # K2B1, 0x000FFFC8
            flash0_data.extend(b'\xff'*8)  # 0x000FFFD0
            flash0_data.extend(struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))  # Block 0 KERNEL_TIMEOUT, 0x000FFFD8
            # print('mainfile block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE*2
            length = len(flash0_data)
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            # length = len(flash0_data)
            # print('the whole length of {} after copy = {:#x}'.format(os.path.basename(packaged_file),len(flash0_data)))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("Succeed: {} package done, Image A(K1={}, K2={}),Image B(K1={}, K2={}), len={}".format(
                                                                os.path.normpath(packaged_file),
                                                                k1b0,
                                                                k2b0,
                                                                k1b1,
                                                                k2b1,
                                                                len(flash0_data),
                                                                ))
        return "Success!"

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
            # print("file size={:#x},the limit is {:#x}\n".format(length, self.MAX_MAIN_CODE_SIZE))
            if length > self.MAX_MAIN_CODE_SIZE:
                print('abcfile code size is too large, file size ={},limit is{}\n'.format(length,self.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            bin_slave_tmp = bytearray()
            # modify signature, move to Firmware
            # bin_slave_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
            # bin_slave_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
            # bin_slave_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
            bin_slave_tmp.extend(bin)
            flash0_data = bin_slave_tmp
            length = len(flash0_data)
            # padding till ACTIVE_VALID_FLAG_ADDR, then set valid flag
            while length < Flash.ACTIVE_VALID_FLAG_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data.extend(struct.pack('<q', Flash.STA_VALID_VALUE))
            length = len(flash0_data)
            # padding till Flash.K1B0_ADDR(0x7FFC0)
            while length < Flash.K1B0_ADDR:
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
            # print('ABC file block length after append key=',hex(length))
            # append 0xff till MAX_MAIN_BLOCK_SIZE(0x80000,512k)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1 
            # print('ABC file block length after padding 0xff =',hex(len(flash0_data)))
            # BLOCK_B, COPY A_bin except KEY1/2
            flash0_data.extend(flash0_data[0:Flash.K1B0_ADDR])
            # print('copy ABC file block A to block B the length before key after append=',hex(len(flash0_data)))
            # add key1/2
            ABC_K1B1 = b'\x03' + b'\x00'*3 + b'\x00'*4 #ABC_K1B1 = 0x00000003
            flash0_data.extend(ABC_K1B1) 
            ABC_K2B1 = b'\x00'*4 + b'\x00'*4#ABC_K2B1 = 0x00000000
            flash0_data.extend(ABC_K2B1)
            flash0_data.extend(b'\xff'*8)
            SLAVE_KERNEL_TIMEOUT = b'\xC8' + b'\x00'*3 + b'\x00'*4   #SLAVE_KERNEL_TIMEOUT = 0x000000c8
            flash0_data.extend(SLAVE_KERNEL_TIMEOUT)
            length = len(flash0_data)
            # print('ABC file block length after append key = ',hex(len(flash0_data)))
            # # padding till MAX_MAIN_BLOCK_SIZE*2
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1 
            # length = len(flash0_data)
            # print('the whole length of {} after copy = {:#x}'.format(os.path.basename(packaged_file),len(flash0_data)))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        # print("{} package done".format(os.path.basename(packaged_file)))
        print("Succeed: {} package done, Image A(K1={}, K2={}),Image B(K1={}, K2={}), len={}".format(
            os.path.normpath(packaged_file),
            struct.unpack('<q', ABC_K1B0)[0],
            struct.unpack('<q', ABC_K2B0)[0],
            struct.unpack('<q', ABC_K1B1)[0],
            struct.unpack('<q', ABC_K2B1)[0],
            len(flash0_data),
        ))
        return "Success!"

    def package_dimg(self, src_bin_filepath, packaged_file):
        if not os.path.exists(src_bin_filepath):
            return "{} does not exists".format(os.path.basename(src_bin_filepath))
        if src_bin_filepath.split('.')[-1] != 'bin':
            return "{} type error!".format(os.path.basename(src_bin_filepath))
        k1b0=4
        k2b0=0
        k1b1=3
        k2b1=0
        with open(src_bin_filepath, 'rb') as src_bin_f:
            # origin src_bin
            src_bin = src_bin_f.read()
            length = len(src_bin)
            if length > Flash.MAX_MAIN_CODE_SIZE:
                print('{} code size is too large, file size ={},limit is{}\n'.format(os.path.basename(src_bin_filepath),
                                                                                     length,
                                                                                     Flash.MAX_MAIN_CODE_SIZE))
                sys.exit(0)
            # modify signature,moved to Firmware
            bin_tmp = bytearray()
            # bin_tmp.extend(src_bin[0:Flash.SIGNATURE_START_ADDR])
            # bin_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
            # bin_tmp.extend(src_bin[Flash.SIGNATURE_END_ADDR:])
            bin_tmp.extend(src_bin)
            flash0_data = bin_tmp
            length = len(flash0_data)

            # padding till ACTIVE_IMAGE_USTATE_ADDRESS, then set image ustate
            while length < Flash.ACTIVE_IMAGE_USTATE_ADDRESS:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data.extend(struct.pack('<Q', Upgrade.USTATE_LIST.index('SA3'))) # 0x0007A000
            length = len(flash0_data)
            # padding till ACTIVE_VALID_FLAG_ADDR, then set valid flag, for run_flag, commit_flag are not necessary
            while length < Flash.ACTIVE_VALID_FLAG_ADDR:
                flash0_data.append(0xFF)
                length = length + 1
            flash0_data.extend(struct.pack('<Q', Flash.STA_VALID_VALUE)) # 0x7C020
            length = len(flash0_data)
            # padding till Flash.K1B0_ADDR(0x7FFC0)
            while length < Flash.K1B0_ADDR:  # 0x0007FFC0
                flash0_data.append(0xFF)
                length = length + 1

            flash0_data.extend(struct.pack('<Q', k1b0)) # K1B0, 0x0007FFC0
            flash0_data.extend(struct.pack('<Q', k2b0))  # K2B0, 0x0007FFC8
            flash0_data.extend(b'\xff'*8)  # 0x0007FFD0
            flash0_data.extend(struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))  # Block 1 KERNEL_TIMEOUT, 0x0007FFD8
            length = len(flash0_data)
            # print('src_bin_f block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE(0x80000)
            while length < self.MAX_MAIN_BLOCK_SIZE:
                flash0_data.append(0xFF)
                length = length + 1
            length = len(flash0_data)
            # print('src_bin_f block length after append 0xff = ',hex(length))

            # BLOCK_B, COPY A_bin except KEY1/2
            # till Flash.K1B0_ADDR, to keep valid_flag and image_state the same
            flash0_data.extend(flash0_data[0:Flash.K1B0_ADDR])
            # print('copy src_bin_f block A to block B the length before key after append = ',hex(len(flash0_data)))
            # modify key
            flash0_data.extend(struct.pack('<Q', k1b1))  # K1B1, 0x000FFFC0
            flash0_data.extend(struct.pack('<Q', k2b1))  # K2B1, 0x000FFFC8
            flash0_data.extend(b'\xff'*8)  # 0x000FFFD0
            flash0_data.extend(struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))  # Block 0 KERNEL_TIMEOUT, 0x000FFFD8

            length = len(flash0_data)
            # print('src_bin_f block length after append key = ',hex(length))
            # padding till MAX_MAIN_BLOCK_SIZE*2
            while length < (self.MAX_MAIN_BLOCK_SIZE*2):
                flash0_data.append(0xFF)
                length = length + 1
            # length = len(flash0_data)
            # print('the whole length of {} after copy = {:#x}'.format(os.path.basename(packaged_file),len(flash0_data)))
        with open(packaged_file, 'wb') as packagedfile:
            packagedfile.write(flash0_data)
        print("Succeed: {} package done, Image A(K1={}, K2={}),Image B(K1={}, K2={}), len={}".format(
                                                                os.path.normpath(packaged_file),
                                                                k1b0,
                                                                k2b0,
                                                                k1b1,
                                                                k2b1,
                                                                len(flash0_data),
                                                                ))
        return "Success!"
