'''
usage:
python upgrade-fw.py -h
python upgrade-fw.py -m chameleon-merged-fw-v247.bin
python upgrade-fw.py -r 20d34 -p COM3
python upgrade-fw.py -r 0x01020101 -p COM13

python upgrade-fw.py -b ../../Release/20d14/chameleon-merged-fw-20d14.bin -p COM3
python upgrade-fw.py -b ../../Release/20d14/MERGE_20d14_o_dsp.bin -p COM3
python upgrade-fw.py -b ../../Release/0x01020101/MERGE_0x01020101_o_dsp.bin -p COM13
python upgrade-fw.py -b ../../Release/0x01020102/MERGE_0x01020102_o_dsp.bin -p COM13
python upgrade-fw.py --copy -p COM3
python upgrade-fw.py --nvr NVR-chameleon.xlsx -p COM3
python upgrade-fw.py -nvr ../../Release/NVR/A1219610055-NVR-template.xlsx -p COM13
python upgrade-fw.py --cfg config-template-dual-33.xlsx -p COM3
python upgrade-fw.py --cfg ../../Release/CFG/module-config-template.xlsx -p COM13
python upgrade-fw.py --newcfg ../../Release/CFG/aCFP2_DCO_ConfigTab_v1_common.xlsx -p COM3
python upgrade-fw.py --oldconfig config-template-single-16qam-33.xlsx -p COM3
python upgrade-fw.py --oldconfig config-template-single-qpsk-33.xlsx -p COM3
python upgrade-fw.py --clearcfg -p COM3
python upgrade-fw.py --clearnvr -p COM3
python upgrade-fw.py --eraseimageb -p COM3
python upgrade-fw.py --exportcfg ../tmp/demo.xlsx -p COM3
python upgrade-fw.py --exportnewcfg ../tmp/demo.xlsx -p COM3
python upgrade-fw.py --activatex -p COM3
python upgrade-fw.py --activate -p COM3

# ZTE
python upgrade-fw.py -r 20d3c -p COM3
python npsbf.py -m ../../Release/20d3c/chameleon-main-20d3c.bin -s ../../Release/20d3c/chameleon-slave-20d3c.bin -b ../../Release/20d3c/MERGE_20d3c_o_dsp.bin -w -v
python npsbf.py -m ../../Release/20d3c/chameleon-main-20d3c.bin -s ../../Release/20d3c/chameleon-slave-20d3c.bin -d ../../Release/flash_image_normal_v0_14_9_0_N.bin -dr 0x000e0900 -b ../../Release/20d3c/MERGE_20d3c_w_dsp_14_9_0.bin -w -v
python npsbf.py -m ../../Release/20d3c/chameleon-main-20d3c.bin -s ../../Release/20d3c/chameleon-slave-20d3c.bin -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/20d3c/MERGE_20d3c_w_dsp_17_4_1.bin -w -v
python npsbf.py -m ../../Release/20d3c/chameleon-main-20d3c.bin -s ../../Release/20d3c/chameleon-slave-20d3c.bin -d ../../Release/flash_image_normal_v0_18_2_0.bin -dr 0x00120200 -b ../../Release/20d3c/MERGE_20d3c_w_dsp_18_2_0.bin -w -v

python upgrade-fw.py -b ../../Release/20d3c/MERGE_20d3c_o_dsp.bin -p COM3
python upgrade-fw.py -b ../../Release/20d3c/MERGE_20d3c_w_dsp_14_9_0.bin -p COM3
python upgrade-fw.py -b ../../Release/20d3c/chameleon-merged-fw-20d3c.bin --oldformat 1 -p COM3

# FH
python upgrade-fw.py -r 1020d1e -p COM3
python npsbf.py -m ../../Release/1020d1e/chameleon-main-1020d1e.bin -s ../../Release/1020d1e/chameleon-slave-1020d1e.bin -b ../../Release/1020d1e/MERGE_1020d1e_o_dsp.bin -w -v
python npsbf.py -m ../../Release/1020d1e/chameleon-main-1020d1e.bin -s ../../Release/1020d1e/chameleon-slave-1020d1e.bin -d ../../Release/flash_image_normal_v0_14_9_0_N.bin -dr 0x000e0900 -b ../../Release/1020d1e/MERGE_1020d1e_w_dsp_14_9_0.bin -w -v
python npsbf.py -m ../../Release/1020d1e/chameleon-main-1020d1e.bin -s ../../Release/1020d1e/chameleon-slave-1020d1e.bin -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/1020d1e/MERGE_1020d1e_w_dsp_17_4_1.bin -w -v
python npsbf.py -m ../../Release/1020d1e/chameleon-main-1020d1e.bin -s ../../Release/1020d1e/chameleon-slave-1020d1e.bin -d ../../Release/flash_image_normal_v0_18_2_0.bin -dr 0x00120200 -b ../../Release/1020d1e/MERGE_1020d1e_w_dsp_18_2_0.bin -w -v

python upgrade-fw.py -b ../../Release/1020d1e/MERGE_1020d1e_o_dsp.bin -p COM3
python upgrade-fw.py -b ../../Release/1020d1e/MERGE_1020d1e_w_dsp_14_9_0.bin -p COM3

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
from chameleon.upgrade import Upgrade
from chameleon.package import Package
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.version import Version
from chameleon.common import dumpHex
import pandas as pd
import shutil
    
def get_trial_run_code_addr(filename):
    f = open(filename, 'r')
    target = '.text.Trial_Run'
    addr = '0xDEADDEAD'
    i = 0
    while True:
        line = f.readline()
        if line == '':
            break
        if line.strip() == target:
            next_line = f.readline()
            addr = next_line.strip().split(' ')[0]
            break     
    f.close()
    return addr

def get_reset_code_addr(filename):
    f = open(filename, 'r')
    target = 'Reset_Handler'
    addr = '0xDEADDEAD'
    i = 0
    while True:
        line = f.readline()
        if line == '':
            break
        if target in line.strip():
            # next_line = f.readline()
            addr = line.strip().split(' ')[0]
            break
    f.close()
    return addr

def get_ctors_load_end_addr(filename):
    f = open(filename, 'r')
    target = '__ctors_load_end__'
    addr = '0xDEADDEAD'
    i = 0
    while True:
        line = f.readline()
        if line == '':
            break
        if target in line.strip():
            # next_line = f.readline()
            # print(next_line.strip().split(' '))
            addr = line.strip().split(' ')[0]
            break
    f.close()
    return addr

# def get_signature_addr(filename):
#     f = open(filename, 'r')
#     target = '.signature'
#     target2 = '__signature_end__'
#     addr_start = '0xDEADDEAD'
#     addr_end = '0xDEADDEAD'
#     i = 0
#     while True:
#         line = f.readline()
#         if line == '':
#             break
#         if target in line.strip():
#             next_line = f.readline()
#             # print(next_line.strip().split(' '))
#             addr_start = next_line.strip().split(' ')[0]
#             next_line = f.readline()
#             next_line = f.readline()
#             addr_end = next_line.strip().split(' ')[0]
#             break
#     f.close()
#     return (addr_start,addr_end)

def package(mainfilepath, abcfilepath, merged_file):
    # print('release version:', hex(ver))                     
    if not os.path.exists(mainfilepath):
        print(mainfilepath, 'does not exists!')
        return "main file does not exists!"

    if not os.path.exists(abcfilepath):
        print(abcfilepath, 'does not exists!')            
        return "abc file does not exists!"
    
    a = mainfilepath.split('.')
    b = abcfilepath.split('.')
    if (a[len(a)-1] != 'bin') or (b[len(b)-1] != 'bin'):
        return " Input File type error!"
        
    data = bytearray()
    with open(mainfilepath, 'rb') as f1:
        packageLength = Flash.MAX_MAIN_CODE_SIZE
        bin1 = f1.read()   
        len1 = len(bin1)
        print("file size={}, the limit is {} ({})\n".format(len1, packageLength, hex(packageLength)))
        
        if len1 > (packageLength - Upgrade.FW_BIN_TAIL_LEN):
            print('code is too large, file size={}, limit is{}\n'.format(len1, packageLength))
            sys.exit(0)
            # len1 = packageLength - FW_BIN_TAIL_LEN
        
        bytes1 = bin1[0 : len1]        
        data1 = bytearray(bytes1)
        while len1 < (packageLength - Upgrade.FW_BIN_TAIL_LEN):  #while len1 < (packageLength - 8):
            data1.append(0)      #TODO: append 0X00 or 0xff?
            len1 = len1 + 1
        print('main len after pad', hex(len1))
        crcAccum1 = CRC32(DEFAULT_CRC32_INIT_VALUE, data1, len1) # crc exclude tail
        print('main CRC32', hex(crcAccum1), hex(len(data1)))            

        tail = b'\x00'*8 + bin1[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4] + struct.pack('<I', crcAccum1)
        # dumpHex('tail=', tail)
        data1.extend(tail)
        data.extend(data1)
        
    with open(abcfilepath, 'rb') as f2:
        bin2 = f2.read()   
        len2 = len(bin2)
        
        bytes2 = bin2[0 : len2]
        data2 = bytearray(bytes2)       
        rest = (len2 + Upgrade.FW_BIN_TAIL_LEN) % 0x100
        if rest > 0:
            for i in range(0, 0x100 - rest):
                    data2.append(0)
                    len2 += 1

        print('slave len after pad', hex(len2))            
        crcAccum = CRC32(DEFAULT_CRC32_INIT_VALUE, data2, len2)
        print('slave CRC32', hex(crcAccum))
        
        tail = b'\x00'*8 + bin2[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4] + struct.pack('<I', crcAccum)
        data2.extend(tail)
        data.extend(data2)

    with open(merged_file, 'wb') as f0:
        f0.write(data)
        
    print("merge done!")
    return "Success!"
            
if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Master MCU Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM3',
                        help='COM Port name of host EVB')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = False,
                        help='module firmware Binary filename.')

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
    parser.add_argument('-newcfg',
                        '--newcfg',
                        action='store',
                        default = False,
                        help='download New Config table')
    parser.add_argument('-nvr',
                        '--nvr',
                        action='store',
                        default = False,
                        help='download NVR table')
    # parser.add_argument('-oldcfg',
    #                     '--oldconfig',
    #                     action='store',
    #                     default = False,
    #                     help='download the old config table')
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
    parser.add_argument('--clearimagestate',
                        action='store_true',
                        default = False,
                        help='clear image state')    
    parser.add_argument('--keyinfo',
                        action='store_true',
                        default = False,
                        help='display current image key')    
    parser.add_argument('--clearcfg',
                        action='store_true',
                        default = False,
                        help='Clear new config talbe')
    parser.add_argument('--clearnewcfg',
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
    parser.add_argument('--exportnewcfg',
                        action='store',
                        default = False,
                        help='Export new config talbe to PC')
    arguments = parser.parse_args()

    epoch = time.time()
    if arguments.merge:
        print(arguments.merge)
        master_file = '../../Firmware/Segger/Output/Main Release/Exe/A_Cfp2-m.bin'
        slave_file = '../../Firmware/Segger/Output/ABC Release/Exe/A_Cfp2-s.bin'
        status = package(master_file, slave_file, arguments.merge)    
        if status != 'Success!':
            print('merge failed:', status)
            sys.exit(0)
        print('merged Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.release:
        version = int(arguments.release, 16)    
        print('version=', hex(version), 'tag=', arguments.tag)                          
        if arguments.tag:
            dir_name = mainMap = '../../Release/' + '-'.join([arguments.release, arguments.tag])
        else:
            dir_name = mainMap = '../../Release/' + arguments.release
                            
        # main_bin = '../../Release/main_read.bin'
        main_bin = '../../Firmware/Segger/Output/Main Release/Exe/A_Cfp2-m.bin'
        main_map = '../../Firmware/Segger/Output/Main Release/Exe/A_Cfp2-m.map'
        # main_hex = '../../Firmware/CrossWorks/build for Main Release/CFP2DCO.hex'
        slave_bin = '../../Firmware/Segger/Output/ABC Release/Exe/A_Cfp2-s.bin'
        slave_map = '../../Firmware/Segger/Output/ABC Release/Exe/A_Cfp2-s.map'
        # slave_hex = '../../Firmware/CrossWorks/build for ABC Release/CFP2DCO.hex'
        mergeBin = dir_name + '/chameleon-merged-fw-' + arguments.release + '.bin'
        mainBin = dir_name + '/chameleon-main-' + arguments.release + '.bin'
        mainMap = dir_name + '/chameleon-main-' + arguments.release + '.map'
        # mainHex = dir_name + '/chameleon-main-' + arguments.release + '.hex'
        slaveBin = dir_name + '/chameleon-slave-' + arguments.release + '.bin'
        slaveMap = dir_name + '/chameleon-slave-' + arguments.release + '.map'
        # slaveHex = dir_name + '/chameleon-slave-' + arguments.release + '.hex'
        mainBin2Face = dir_name + '/chameleon-main-dimg-' + arguments.release + '.bin'
        slaveBin2Face = dir_name + '/chameleon-slave-dimg-' + arguments.release + '.bin'
        
        # trial_run_addr = get_trial_run_code_addr(main_map)
        # if (trial_run_addr != '0x000000000000280c'):  #280c 2814
        #     print('invalid main_trial_run_addr=', trial_run_addr)
        #     sys.exit(0)
        #
        # trial_run_addr = get_trial_run_code_addr(slave_map)
        # if (trial_run_addr != '0x000000000000245c'):  # 245c 2464
        #     print('invalid slave trial_run_addr=', trial_run_addr)
        #     sys.exit(0)

        reset_addr = get_reset_code_addr(main_map)
        if (reset_addr != '0x00000000000001ec'):
            print('invalid main_reset_addr=', reset_addr)
            sys.exit(0)

        reset_addr = get_reset_code_addr(slave_map)
        if (reset_addr != '0x00000000000001ec'):
            print('invalid slave_reset_addr=', reset_addr)
            sys.exit(0)

        # ctors_end_addr = get_ctors_load_end_addr(main_map)
        # print("ctors_end_addr= {}".format(ctors_end_addr))

        # signature_start_addr,signature_end_addr = get_signature_addr(main_map)
        # # print("signature_addr= {}:{}".format(signature_start_addr,signature_end_addr))
        # if (signature_start_addr !=Flash.SIGNATURE_ADDR_STR) or signature_end_addr!='0x0000000000002000':
        #     print('invalid signature_addr = {}:{}'.format(signature_start_addr,signature_end_addr))
        #     sys.exit(0)

        if not os.path.exists(dir_name):
            os.makedirs(dir_name)
        
        for filename in [mergeBin, mainBin, mainMap, slaveBin, slaveMap,]:
            if os.path.exists(filename):
                os.remove(filename)        
        
        status = package(main_bin, slave_bin, mergeBin)  
        if status != 'Success!':
            print('merge failed:', status)
            sys.exit(0)

        package = Package()
        status = package.package_mainfile(main_bin, mainBin2Face)
        if status != 'Success!':
            print('package main 2 images failed:', status)
            sys.exit(0)
        status = package.package_abcfile(slave_bin, slaveBin2Face)
        if status != 'Success!':
            print('package slave 2 images failed:', status)
            sys.exit(0)

        shutil.copy(main_bin, mainBin) 
        shutil.copy(main_map, mainMap) 
        shutil.copy(slave_bin, slaveBin) 
        shutil.copy(slave_map, slaveMap) 

        # cmd = 'python npsbf.py -m ../../Release/{}/chameleon-main-{}.bin -s ../../Release/{}/chameleon-slave-{}.bin -b ../../Release/{}/MERGE_{}_o_dsp.bin -w -v'.format(arguments.release, arguments.release, arguments.release, arguments.release, arguments.release, arguments.release)
        # os.system(cmd)
        # cmd = 'python npsbf.py -m ../../Release/{}/chameleon-main-{}.bin -s ../../Release/{}/chameleon-slave-{}.bin -d ../../Release/flash_image_normal_v0_14_9_0_N.bin -dr 0x000e0900 -b ../../Release/{}/MERGE_{}_w_dsp_14_9_0.bin -w -v'.format(arguments.release, arguments.release, arguments.release, arguments.release, arguments.release, arguments.release)
        # os.system(cmd)
        # cmd = 'python npsbf.py -m ../../Release/{}/chameleon-main-{}.bin -s ../../Release/{}/chameleon-slave-{}.bin -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/{}/MERGE_{}_w_dsp_17_4_1.bin -w -v'.format(arguments.release, arguments.release, arguments.release, arguments.release, arguments.release, arguments.release)
        # os.system(cmd)
        # cmd = 'python npsbf.py -m ../../Release/{}/chameleon-main-{}.bin -s ../../Release/{}/chameleon-slave-{}.bin -d ../../Release/flash_image_normal_v0_18_2_0.bin -dr 0x00120200 -b ../../Release/{}/MERGE_{}_w_dsp_18_2_0.bin -w -v'.format(arguments.release, arguments.release, arguments.release, arguments.release, arguments.release, arguments.release)
        # os.system(cmd)
        cmd = 'python npsbf.py -m {} -s {} -b {} -w -v'.format(mainBin, slaveBin, os.path.join(dir_name,"MERGE_{}_o_dsp.bin".format(arguments.release)))
        # print(cmd)
        os.system(cmd)
        cmd = 'python npsbf.py -m {} -s {} -d ../../Release/dsp_bin/canopus/canopus_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b {} -w -v'.format(mainBin, slaveBin, os.path.join(dir_name,"MERGE_{}_w_dsp_17_4_1.bin".format(arguments.release)))
        os.system(cmd)
        cmd = 'python npsbf.py -m {} -s {} -d ../../Release/dsp_bin/canopus/canopus_image_normal_v1_5_0_0_N.bin -dr 0x01050000 -b {} -w -v'.format(mainBin, slaveBin, os.path.join(dir_name,"MERGE_{}_w_dsp_1_5_0_0.bin".format(arguments.release)))
        os.system(cmd)
        cmd = 'python npsbf.py -m {} -s {} -d ../../Release/dsp_bin/canopus/canopus_image_normal_v1_6_0_0_N.bin -dr 0x01060000 -b {} -w -v'.format(mainBin, slaveBin, os.path.join(dir_name,"MERGE_{}_w_dsp_1_6_0_0.bin".format(arguments.release)))
        os.system(cmd)

        print('release time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)
        
    broker = Broker()
    broker.port = arguments.port
    flash = Flash(broker)        
    imc = IMC(broker)
    upgrade = Upgrade(broker)
        
    if arguments.copy:
        status = upgrade.copy()
        if status != 'Success!':
            print('copy failed:', status)
        else:
            print('copy OK')  
            print('copy Time: {:.3f} s'.format(time.time() - epoch))                                   
        sys.exit(0)        

    if arguments.copyx:
        upgrade.copyx()
        print('copyx Time: {:.3f} s'.format(time.time() - epoch))                     
        sys.exit(0)        

    if arguments.run: # try run another image
        status = upgrade.run()
        if status != 'Success!':
            print("run failed!")
        else:
            print("run Success!")                                            
        sys.exit(0)        

    if arguments.activate:        
        upgrade.activate() 
        sys.exit(0)        

    if arguments.activatex:
        upgrade.activatex()         
        sys.exit(0)        
        
    if arguments.binary:
        print(arguments.binary)
        run_ver = Version(broker)        
        crc_info = upgrade.get_file_crc_info(arguments.binary)        
        print('running FW version = {}, target version = {}'.format(hex(run_ver.val['A_image']), hex(crc_info['version'])))
        if crc_info['is_new_format'] == 0:
            print("invalid format.")
            sys.exit(0)
        ustate = upgrade.get_ustate_inmcuflash()
        print("Curent State: {}".format(ustate))
        if ("SA4" == ustate or "SB4" == ustate):
            print("upgrade start from SA4/SB4 is forbidden, set the BM-Pin state to low and reboot")

        status = upgrade.start()
        if status != True: # failed or timeout
            print('start failed:', status)
            sys.exit(0)
        print('start Success')

        status = upgrade.download(arguments.binary)    
        if status != 'Success!':
            print('download failed:', status)
            sys.exit(0)
        print('download Success!')
        # broker.mdio_write_bit(0x9016, 6, 0) # disable old format
        
        status = upgrade.complete()
        if status != 'Success!':
            # if (run_ver.val['A_image'] == 0x20601 or run_ver.val['A_image'] == 0x20602 or run_ver.val['A_image'] == 0x20600 or run_ver.val['A_image'] == 0x206fe or run_ver.val['A_image'] == 0x206ff or run_ver.val['A_image'] == 0x20502) and crc_info['version'] >= 0x20700:
            #     upgrade.activatex()  # the crc calculated by fw <v270 can not equals v270, so force to upgrade it
            # elif (run_ver.val['A_image'] < 0x207ff) and crc_info['version'] >= 0x207ff:
            #     upgrade.activatex()
            # elif (run_ver.val['A_image'] >= 0x207ff) and crc_info['version'] < 0x207ff:
            #     upgrade.activatex()
            # else:
            print('complete failed:', status)
            sys.exit(0)
        print('complete Success!')

        if arguments.force:
            print('force....')
            k1b0, = struct.unpack('<I', flash.mem_read(Flash.K1B0_ADDR,2))
            k2b0, = struct.unpack('<I', flash.mem_read(Flash.K2B0_ADDR,2))
            k1b1 = k1b0 + 1
            flash.mem_write(Flash.K1B1_ADDR, struct.pack('<I', k1b1) + b'\x00'*8)
            flash.mem_write(Flash.K2B1_ADDR, struct.pack('<I', 0)*2)

            k1b0, = struct.unpack('<I', imc.mem_read(Flash.K1B0_ADDR,2))
            k2b0, = struct.unpack('<I', imc.mem_read(Flash.K2B0_ADDR,2))
            k1b1 = k1b0 + 1
            imc.mem_write(Flash.K1B1_ADDR, struct.pack('<I', k1b1) + b'\x00'*8)
            imc.mem_write(Flash.K2B1_ADDR, struct.pack('<I', 0)*2)
            print('Force commit successfully without trial run.')
        else:                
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
                        
        print('Upgrade done, time: {:.3f} s'.format(time.time() - epoch))        
        sys.exit(0)

    # if arguments.oldconfig:
    #     from openpyxl import load_workbook     
    #     print('------- clear dual config table -------')      
    #     flash.erase_sector_16k(Flash.CFG_START_ADDR_COMMON)           
    #     print('-------download old config table-------')
    #     print(arguments.oldconfig)        
    #     filename = arguments.oldconfig        
    #     wb = load_workbook(filename, data_only=True)
    #     # DSP sheet Start
    #     sheet_name = wb['DSP']
    #     dspSrcDatas = []
    #     for i in sheet_name['E']:
    #         if(None != i.value):
    #             dspSrcDatas.append(i.value)

    #     dspByteCounts = []
    #     for i in sheet_name['C']:
    #         if(None != i.value):
    #             dspByteCounts.append(i.value)

    #     if len(dspSrcDatas) != len(dspByteCounts):
    #         print("DSP byte length error!\r\n")
    #         sys.exit(1)

    #     dspDataStream = []
    #     i = 0
    #     length = len(dspSrcDatas)
    #     while i < length:
    #         data = int(dspSrcDatas[i])
    #         if data < 0:
    #             data = 256**dspByteCounts[i] + data  # completment buma

    #         byteNum = 0
    #         while byteNum < dspByteCounts[i]:
    #             dspDataStream.append((data >> (byteNum*8))
    #                                  & 0xFF)  # little endian
    #             byteNum += 1
    #         i += 1
    #     print("dspDataStream: ", dspDataStream, )
    #     print("dspDataStream len = ", len(dspDataStream))
    #     i = 0
    #     total = 0
    #     while i < length:
    #         total += dspByteCounts[i]
    #         i += 1
    #     #print("total len")
    #     #print(total)
    #     # DSP sheet End

    #     # DAC Sheet Start
    #     sheet_name = wb['DAC']
    #     dacArr = []
    #     target_sheetRow = sheet_name['E']
    #     for i in target_sheetRow:
    #         if (None != i.value) and ('Translate Val' != i.value):
    #             dacArr.append(int(i.value))
    #     dacStream = []
    #     length = len(dacArr)
    #     j = 0
    #     while j < length:
    #         dacStream.append(dacArr[j] & 0xFF)  # little endian
    #         dacStream.append((dacArr[j] >> 8) & 0xFF)
    #         j += 1
    #     print("dacStream", dacStream)
    #     print("dacStream len=", len(dacStream))

    #     # DDM Sheet Start----------------------------------------------------------
    #     pdata = pd.read_excel(filename, sheet_name="DDM", usecols=[1, 3])
    #     pdata = pdata.dropna(how='any')
    #     ddmStream = []
    #     for index, row in pdata.iterrows():
    #         # print('bytes=', row[0], 'value=', row[1])
    #         bytes_count = int(row[0])
    #         value = int(row[1])
    #         if value < 0:
    #             value = 256**bytes_count + value  # completment buma

    #         byteNum = 0
    #         while byteNum < bytes_count:
    #             ddmStream.append((value >> (byteNum*8))
    #                              & 0xFF)  # little endian
    #             byteNum += 1

    #     print("ddmStream: ", ddmStream)
    #     print("ddmStream len = ", len(ddmStream))
    #     # DDM Sheet end-------------------------------------------------------------
        
    #     #begin download
    #     CFG_TABLE_START_ADDR = 0x300000
    #     PAGE_SIZE = 256
    #     stream = dspDataStream + dacStream + ddmStream
    #     totalLen = len(stream)
    #     flash = Flash(broker)
    #     i = 0
    #     while i < 4:
    #         flash.erase_sector(
    #             int(CFG_TABLE_START_ADDR / flash.SECTOR_SIZE) + i)
    #         i += 1

    #     addr = CFG_TABLE_START_ADDR
    #     i = 0
    #     while totalLen >= PAGE_SIZE:
    #         sendStream = stream[i*PAGE_SIZE:(i+1)*PAGE_SIZE]
    #         print("sendStream\r\n")
    #         print(sendStream)
    #         flash.program(addr, sendStream)
    #         i += 1
    #         totalLen -= PAGE_SIZE
    #         addr += PAGE_SIZE
    #         print("totalLen left %d\r\n" % totalLen)

    #     if totalLen > 0:
    #         sendStream = stream[i*PAGE_SIZE:(i*PAGE_SIZE + totalLen)]
    #         print("sendStream\r\n")
    #         print(sendStream)
    #         flash.program(addr, sendStream)
    #         print("final send %d\r\n" % totalLen)

    #     print("write download flag to flash")
    #     flash.cfg_table_crccal_flgaset()

    #     print("Download config table completely.\r\n")
    #     print('Programming Time: {:.3f} s'.format(time.time() - epoch))
    #     sys.exit(0)
        
    if arguments.cfg:        
        from chameleon.common import downloadConfigFile        
        print('------- download config table -------')        
        print(arguments.cfg)
        downloadConfigFile(flash, arguments.cfg)  
        print('Download config table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.newcfg:
        from chameleon.common import downloadNewConfigFile
        print('------- download config table -------')
        print(arguments.newcfg)
        downloadNewConfigFile(flash, arguments.newcfg)
        print('Download config table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.nvr:
        from chameleon.common import downloadNVRFile        
        print('------- download nvr table -------')
        print(arguments.nvr)
        downloadNVRFile(flash, arguments.nvr)  
        print('Download NVR table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearnvr:        
        from chameleon.common import eraseModuleNVR        
        print('------- clear Module NVR table -------')    
        eraseModuleNVR(flash)  
        print('Clear  Module NVR table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.eraseimageb:        
        # print('------- mass erase image B -------')    
        # flash.mem_mass_erase_bank_b() 
        # imc.mem_mass_erase_bank_b() 
        print('------- page erase image B -------')    
        flash.mem_page_erase_bank_b() 
        imc.mem_page_erase_bank_b() 
        print('Erase image B: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearcfg:        
        from chameleon.common import downloadConfigFile        
        print('------- clear config table -------')      
        # flash.erase_sector_16k(Flash.CFG_START_ADDR_COMMON)
        # flash.erase_sector_16k(Flash.CFG_START_ADDR_200G_QPSK)
        # flash.erase_sector_16k(Flash.CFG_START_ADDR_16QAM_PS)
        flash.erase_sector_4k(Flash.CFG_START_ADDR_COMMON)        
        for row in Flash.availModes:
            flash.erase_sector_4k(row[1])        
            print('clear', row[0], hex(row[1]), 'OK')            
        print('Clear config table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.exportcfg:     
        print(arguments.exportcfg)
        cfg = Configuration(broker)
        cfg.export(arguments.exportcfg)
        print('export config table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.exportnewcfg:
        from chameleon.configuration_new import ConfigurationNew
        print(arguments.exportnewcfg)
        cfg = ConfigurationNew(broker)
        cfg.export(arguments.exportnewcfg)
        print('export config table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.keyinfo:
        k1b0, = struct.unpack('<I', flash.mem_read(0x1dfe0,2))
        k2b0, = struct.unpack('<I', flash.mem_read(0x1dfe8,2))
        k1b1, = struct.unpack('<I', flash.mem_read(0x3dfe0,2))
        k2b1, = struct.unpack('<I', flash.mem_read(0x3dfe8,2))
        print("running image, key1=", hex(k1b0), "key2=", hex(k2b0)) # if key2 == 0xffffffff means key1 is trial run, if key2==0 means key1 is normal
        print("another image, key1=", hex(k1b1), "key2=", hex(k2b1))
        sys.exit(0)
        
    if arguments.clearkey2:  # if always fail to start download, try to clear current image key2 (it maybe be 0xffffffff)
        # clear main key2
        key1, = struct.unpack('<I', flash.mem_read(0x1dfe0,2))        
        flash.mem_erase(0x1dfe0)
        flash.mem_write(0x1dfe0, struct.pack('<I', key1) + b'\x00'*12)

        # clear slave key2        
        key1, = struct.unpack('<I', imc.mem_read(0x1dfe0,2))
        imc.mem_erase(0x1dfe0)
        imc.mem_write(0x1dfe0, struct.pack('<I', key1) + b'\x00'*12)
        
        print("Clear current image key2 OK")
        sys.exit(0)

    if arguments.clearimagestate:
        print(flash.read(Flash.MSA_UPGRADE_FLAGS_ADDR, 0x10))
        flash.erase_sector(Flash.MSA_UPGRADE_FLAGS_ADDR // Flash.SECTOR_SIZE) # 0x309
        print(flash.read(Flash.MSA_UPGRADE_FLAGS_ADDR, 0x10))
        print("Clear image state OK")
        sys.exit(0)
