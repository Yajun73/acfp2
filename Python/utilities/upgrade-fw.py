'''
usage:
python upgrade-fw.py -h
python upgrade-fw.py -m chameleon-merged-fw-v247.bin
python upgrade-fw.py -r 01010101 -p COM13

python upgrade-fw.py -b ../../Release/01010904/Release-FW_01010904.bin -p COM3
python upgrade-fw.py -b ../../Release/01010108/Release-FW_01010108.bin -p COM3
python upgrade-fw.py -b ../../Release/01020200/Release-FW_01020200.bin -p COM30
python upgrade-fw.py -b ../../Release/01010300/Release-FW_01010300-DSP_010E0200.bin -p COM3

python upgrade-fw.py -b ../../Release/01010108/Release-FW_01010108-ITLA_0A030E00.bin -p COM3
python upgrade-fw.py --activatex -p COM3
python upgrade-fw.py --activate -p COM3
python upgrade-fw.py --copy -p COM3

python upgrade-fw.py -nvr ../../Release/NVR/A0219620002-NVR-2021-09-28-13-50-10.xlsx -p COM3
python upgrade-fw.py --exportnvr nvr.xlsx -p COM3
python upgrade-fw.py --exportnvr ../../Release/NVR/nvr.xlsx -p COM3
python upgrade-fw.py --clearnvr -p COM3
python upgrade-fw.py -usernvr ../../Release/NVR/A0219620002-NVR-2021-09-26-13-48-21.xlsx -p COM3

python upgrade-fw.py --cfg config-template-dual-33.xlsx -p COM3
python upgrade-fw.py --cfg ../../Release/CFG/aCFP2_DCO_ConfigTab_v1_template.xlsx -p COM3
python upgrade-fw.py --cfg ../../Release/CFG/aCFP2_DCO_ConfigTab_v2_template.xlsx -p COM3
python upgrade-fw.py --cfg ../../Release/CFG/A0921700001aCFP2_ConfigTab_2021-09-23_sample.xlsx -p COM3
python upgrade-fw.py --exportcfg cfg.xlsx -p COM3
python upgrade-fw.py --exportcfg ../../Release/CFG/cfg.xlsx -p COM3
python upgrade-fw.py --clearcfg -p COM3

python upgrade-fw.py --eraseimageb -p COM3

itla.upgrade('../Release/itla_fw/ECL_nITLA_V10.03-2.ray')
itla.upgrade('../Release/itla_fw/ECL_nITLA_V10.03-14.ray')

python upgrade-fw.py --itla ../../Release/itla_fw/ECL_nITLA_V10.03-2.ray -p COM3
python upgrade-fw.py --itla ../../Release/itla_fw/ECL_nITLA_V10.03-14.ray -p COM3

python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_6_0_0_N.bin -dr 0x01060000 --dspimg A -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_13_4_0_N.bin -dr 0x010D0400 --dspimg B -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_14_2_0_N.bin -dr 0x010E0200 --dspimg A -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_16_2_0_N.bin --dspimg A -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_16_2_0_N.bin --dspimg B -p COM3

python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_6_0_0_N.bin -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_13_4_0_N.bin -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_14_2_0_N.bin -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_16_2_0_N.bin -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/flash_image_normal_v1_16_2_0_N.bin --dspimg B -p COM3
python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_S.bin --dspimg A -p COM3

python upgrade-fw.py -exportelog ../../Release/EventLog --elognum 10 -p COM3
python upgrade-fw.py -exportelog ../../Release/EventLog -p COM3
python upgrade-fw.py -exportelog elog --elognum 10 -p COM3
python upgrade-fw.py -exportelog elog -p COM3
python upgrade-fw.py -eraseElog -p COM3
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
    if (a[len(a) - 1] != 'bin') or (b[len(b) - 1] != 'bin'):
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

        bytes1 = bin1[0: len1]
        data1 = bytearray(bytes1)
        while len1 < (packageLength - Upgrade.FW_BIN_TAIL_LEN):  # while len1 < (packageLength - 8):
            data1.append(0)  # TODO: append 0X00 or 0xff?
            len1 = len1 + 1
        print('main len after pad', hex(len1))
        crcAccum1 = CRC32(DEFAULT_CRC32_INIT_VALUE, data1, len1)  # crc exclude tail
        print('main CRC32', hex(crcAccum1), hex(len(data1)))

        tail = b'\x00' * 8 + bin1[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR + 4] + struct.pack('<I', crcAccum1)
        # dumpHex('tail=', tail)
        data1.extend(tail)
        data.extend(data1)

    with open(abcfilepath, 'rb') as f2:
        bin2 = f2.read()
        len2 = len(bin2)

        bytes2 = bin2[0: len2]
        data2 = bytearray(bytes2)
        rest = (len2 + Upgrade.FW_BIN_TAIL_LEN) % 0x100
        if rest > 0:
            for i in range(0, 0x100 - rest):
                data2.append(0)
                len2 += 1

        print('slave len after pad', hex(len2))
        crcAccum = CRC32(DEFAULT_CRC32_INIT_VALUE, data2, len2)
        print('slave CRC32', hex(crcAccum))

        tail = b'\x00' * 8 + bin2[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR + 4] + struct.pack('<I', crcAccum)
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
                        default=False,
                        help='module firmware Binary filename.')

    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default=False,
                        help='Download the Binary.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default=False,
                        help='Verify CRC after download.')
    parser.add_argument('--activate',
                        action='store_true',
                        default=False,
                        help='activate another image.')
    parser.add_argument('--activatex',
                        action='store_true',
                        default=False,
                        help='force activate another image.')
    parser.add_argument('-c',
                        '--copy',
                        action='store_true',
                        default=False,
                        help='Copy image from active to inactive.')
    parser.add_argument('--copyx',
                        action='store_true',
                        default=False,
                        help='force to copy image from active to inactive.')
    parser.add_argument('--run',
                        action='store_true',
                        default=False,
                        help='try run another image.')
    parser.add_argument('-m',
                        '--merge',
                        action='store',
                        default=False,
                        help='preprocess, merge two bin files into one merged file, for example, merged-fw-v0.2.5.2.bin')
    parser.add_argument('-cfg',
                        '--cfg',
                        action='store',
                        default=False,
                        help='download Config table')
    parser.add_argument('--clearcfg',
                        action='store_true',
                        default=False,
                        help='Clear new config talbe')
    parser.add_argument('--exportcfg',
                        action='store',
                        default=False,
                        help='Export new config talbe to PC')

    parser.add_argument('-modulenvr',
                        '--modulenvr',
                        action='store',
                        default=False,
                        help='download modulenvr table')
    parser.add_argument('--clearmodulenvr',
                        action='store_true',
                        default=False,
                        help='Clear modulenvr talbe')
    parser.add_argument('-usernvr',
                        '--usernvr',
                        action='store',
                        default=False,
                        help='download usernvr table')
    parser.add_argument('--clearusernvr',
                        action='store_true',
                        default=False,
                        help='Clear usernvr talbe')
    parser.add_argument('-nvr',
                        '--nvr',
                        action='store',
                        default=False,
                        help='download NVR table')
    parser.add_argument('-clearnvr',
                        '--clearnvr',
                        action='store_true',
                        default=False,
                        help='Clear NVR talbe')
    parser.add_argument('-exportnvr',
                        '--exportnvr',
                        action='store',
                        default=False,
                        help='Export new nvr talbe to PC')
    parser.add_argument('-exportelog',
                        '--exportelog',
                        action='store',
                        default=False,
                        help='Export event log to PC')
    parser.add_argument('-elognum',
                        '--elognum',
                        type=int,
                        action='store',
                        default=-1,
                        help='num of event log')   
    parser.add_argument('-eraseElog',
                        '--eraseElog',
                        action='store_true',
                        default=False,
                        help='Erase event log')
    parser.add_argument('-r',
                        '--release',
                        action='store',
                        default=False,
                        help='generate all Release files under the release directory')
    parser.add_argument('-a',
                        '--agile',
                        action='store',
                        default=False,
                        help='generate all Agile Release files under the release directory')
    parser.add_argument('--tag',
                        action='store',
                        default='',
                        help='tag of release')
    parser.add_argument('--force',
                        action='store_true',
                        default=False,
                        help='Force to upgrade without trial run')

    parser.add_argument('--clearimagestate',
                        action='store_true',
                        default=False,
                        help='clear image state')

    parser.add_argument('--keyinfo',
                        action='store_true',
                        default=False,
                        help='display current image key')
    parser.add_argument('--eraseimageb',
                        action='store_true',
                        default=False,
                        help='Erase Image B')
    parser.add_argument('-itla',
                        '--itla',
                        action='store',
                        default=False,
                        help='download ITLA Firmware')
    parser.add_argument('-dsp',
                        '--dsp',
                        action='store',
                        default=False,
                        help='download DSP Firmware')
    parser.add_argument('-dr',
                        '--dsprevision',
                        action='store',
                        default='0x1',
                        help='DSP firmware binary revision.')
    parser.add_argument('-di',
                        '--dspimg',
                        action='store',
                        default='A',
                        help='DSP store target image.')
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
            dir_name = '../../Release/' + '-'.join([arguments.release, arguments.tag])
        else:
            dir_name = '../../Release/' + arguments.release

        main_bin = '../../Firmware/Segger/Output/Main Release/Exe/A_Cfp2-m.bin'
        main_map = '../../Firmware/Segger/Output/Main Release/Exe/A_Cfp2-m.map'
        slave_bin = '../../Firmware/Segger/Output/ABC Release/Exe/A_Cfp2-s.bin'
        slave_map = '../../Firmware/Segger/Output/ABC Release/Exe/A_Cfp2-s.map'
        # mergeBin = dir_name + '/chameleon-merged-fw-' + arguments.release + '.bin'
        mainBin = dir_name + '/chameleon-main-' + arguments.release + '.bin'
        mainMap = dir_name + '/chameleon-main-' + arguments.release + '.map'

        slaveBin = dir_name + '/chameleon-slave-' + arguments.release + '.bin'
        slaveMap = dir_name + '/chameleon-slave-' + arguments.release + '.map'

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
            sys.exit(1)

        reset_addr = get_reset_code_addr(slave_map)
        if (reset_addr != '0x00000000000001ec'):
            print('invalid slave_reset_addr=', reset_addr)
            sys.exit(1)

        # ctors_end_addr = get_ctors_load_end_addr(main_map)
        # print("ctors_end_addr= {}".format(ctors_end_addr))

        # signature_start_addr,signature_end_addr = get_signature_addr(main_map)
        # # print("signature_addr= {}:{}".format(signature_start_addr,signature_end_addr))
        # if (signature_start_addr !=Flash.SIGNATURE_ADDR_STR) or signature_end_addr!='0x0000000000002000':
        #     print('invalid signature_addr = {}:{}'.format(signature_start_addr,signature_end_addr))
        #     sys.exit(0)

        if not os.path.exists(dir_name):
            os.makedirs(dir_name)
        else:
            shutil.rmtree(dir_name, True)
            # os.makedirs(dir_name)

        # for filename in [mainBin, mainMap, slaveBin, slaveMap, mainBin2Face, slaveBin2Face]:
        #     if os.path.exists(filename):
        #         os.remove(filename)

                # status = package(main_bin, slave_bin, mergeBin)
        # if status != 'Success!':
        #     print('merge failed:', status)
        #     sys.exit(0)

        package = Package()
        status = package.package_dimg(main_bin, mainBin2Face)
        if status != 'Success!':
            print('package main 2 images failed:', status)
            sys.exit(0)
        status = package.package_dimg(slave_bin, slaveBin2Face)
        if status != 'Success!':
            print('package slave 2 images failed:', status)
            sys.exit(0)

        shutil.copy(main_bin, mainBin)
        shutil.copy(main_map, mainMap)
        shutil.copy(slave_bin, slaveBin)
        shutil.copy(slave_map, slaveMap)
        dsp_bin2ver_dict = {'None': 'None',     # without dsp
                            # '../../Release/dsp_bin/canopus/canopus_image_normal_v1_5_0_0_N.bin': '0x01050000',
                            # '../../Release/dsp_bin/canopus/canopus_image_normal_v1_6_0_0_N.bin': '0x01060000',
                        # '../../Release/dsp_bin/canopus/canopus_image_normal_v1_13_4_0_N.bin': '0x010D0400',
                        # '../../Release/dsp_bin/canopus/canopus_image_normal_v1_14_2_0_N.bin': '0x010E0200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_16_2_0_N.bin': '0x01100200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_18_1_0_N.bin': '0x01120100',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_N.bin': '0x01150200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_S.bin': '0x01150200', # FW version bug
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_22_2_0_N.bin': '0x01160200', # iADC bug
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_22_2_0_S.bin': '0x01160200', # iADC bug
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_24_2_0_N.bin': '0x01180200', # iADC bug
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_25_2_0_N.bin': '0x01190200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_25_2_0_S.bin': '0x01190200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_28_0_1_N.bin': '0x011C0001',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_28_0_1_S.bin': '0x011C0001',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_30_0_0_N.bin': '0x011E0000',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_30_0_0_S.bin': '0x011E0000',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_31_0_0_N.bin': '0x011F0000',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_31_0_0_S.bin': '0x011F0000',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_33_2_0_N.bin': '0x01210200',
                        # '../../Release/dsp_bin/canopus/flash_image_normal_v1_33_2_0_S.bin': '0x01210200',
                        '../../Release/dsp_bin/canopus/flash_image_normal_v1_34_1_2_N.bin': '0x01220102',
                        '../../Release/dsp_bin/canopus/flash_image_normal_v1_34_1_2_S.bin': '0x01220102',
                        '../../Release/dsp_bin/canopus/flash_image_normal_v1_35_1_1_N.bin': '0x01230101',
                        '../../Release/dsp_bin/canopus/flash_image_normal_v1_35_1_1_S.bin': '0x01230101',
                            }

        itla_bin2ver_dict = {'None': 'None',    # without itla
                         # '../../Release/itla_fw/ECL_nITLA_V10.03-02.ray': '0x0A030200',
                         '../../Release/itla_fw/ECL_nITLA_V10.03-14.ray': '0x0A030E00',
                         '../../Release/itla_fw/ECL_nITLA_V10.03-21.ray': '0x0A031500',}

        bin_prefix_list = ["Release.bin","Release_C.bin"]
        for bin_prefix in bin_prefix_list:
            for dsp_bin in dsp_bin2ver_dict.keys():
                for itla_bin in itla_bin2ver_dict.keys():
                    if dsp_bin =='None' and itla_bin == 'None':
                        cmd = 'python npsbf.py -m {} -s {} -b {} -w -v'.format(mainBin, slaveBin, os.path.join(dir_name, bin_prefix))
                        os.system(cmd)
                    if dsp_bin !='None' and itla_bin == 'None':
                        cmd = 'python npsbf.py -m {} -s {} -d {} -dr {} -b {} -w -v'.format(mainBin, slaveBin,
                                                                                            dsp_bin,
                                                                                            dsp_bin2ver_dict[dsp_bin],
                                                                                            os.path.join(
                                                                                                dir_name,
                                                                                                bin_prefix))
                        os.system(cmd)
                    if dsp_bin =='None' and itla_bin != 'None':
                        cmd = 'python npsbf.py -m {} -s {} --itla {} --itlaver {} -b {} -w -v'.format(mainBin, slaveBin,
                                                                                                      itla_bin,
                                                                                                      itla_bin2ver_dict[itla_bin],
                                                                                                      os.path.join(
                                                                                                          dir_name,
                                                                                                          bin_prefix))
                        os.system(cmd)
                    if dsp_bin !='None' and itla_bin != 'None':
                        cmd = 'python npsbf.py -m {} -s {} -d {} -dr {} --itla {} --itlaver {} -b {} -w -v'.format(mainBin,
                                                                                                                   slaveBin,
                                                                                                                   dsp_bin,
                                                                                                                   dsp_bin2ver_dict[dsp_bin],
                                                                                                                   itla_bin,
                                                                                                                   itla_bin2ver_dict[itla_bin],
                                                                                                                   os.path.join(
                                                                                                                       dir_name,
                                                                                                                       bin_prefix))
                        os.system(cmd)

        if arguments.agile:
            agile_dsp_bin2ver_dict = {
                                'None': 'None',  # without dsp
                                '../../Release/dsp_bin/canopus/flash_image_normal_v1_34_1_2_N.bin': '0x01220102',
                                '../../Release/dsp_bin/canopus/flash_image_normal_v1_34_1_2_S.bin': '0x01220102',
                                # '../../Release/dsp_bin/canopus/flash_image_normal_v1_35_1_1_N.bin': '0x01230101',
                                # '../../Release/dsp_bin/canopus/flash_image_normal_v1_35_1_1_S.bin': '0x01230101',
                                }
            # TODO   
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

    if arguments.run:  # try run another image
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
        print('running FW version = {}, target version = {}'.format(hex(run_ver.active_fw_version()),
                                                                    hex(crc_info['version'])))
        if crc_info['is_new_format'] == 0:
            print("invalid format.")
            sys.exit(0)
        ustate = upgrade.get_ustate_inmcuflash()
        print("Curent State: {}".format(ustate))
        if ("SA4" == ustate or "SB4" == ustate):
            print("upgrade start from SA4/SB4 is forbidden, set the BM-Pin state to low and reboot")

        status = upgrade.start()
        # if status != True: # failed or timeout
        if status != 'Success!':
            print('start failed:', status)
            sys.exit(0)
        print('start Success')

        status = upgrade.download(arguments.binary)
        if status != 'Success!':
            print('download failed:', status)
            sys.exit(0)
        print('download Success!')
        # broker.mdio_write_bit(0xd801, 6, 0) # disable old format

        status = upgrade.complete()
        if status != 'Success!':
            print('complete failed:', status)
            sys.exit(0)
        print('complete Success!')

        if arguments.force:
            print('force....')
            upgrade.activatex()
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

            status = upgrade.run()  # run another image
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

    if arguments.cfg:
        from chameleon.common import downloadConfigFile

        print('------- download config table -------')
        print(arguments.cfg)
        downloadConfigFile(flash, arguments.cfg)
        print('Download config table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearcfg:
        print('------- clear config table -------')
        flash.cfg_new_table_crccal_flg_clear()
        flash.erase_sector_4k(Flash.CFG_ADDR_COMMON)
        for row in Flash.availModes:
            flash.erase_sector_4k(row[1])
            print('clear', row[0], hex(row[1]), 'OK')
        print('Clear config table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.exportcfg:
        from chameleon.configuration import Configuration

        print(arguments.exportcfg)
        cfg = Configuration(broker)
        cfg.export(arguments.exportcfg)
        print('export config table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.modulenvr:
        from chameleon.common import downloadNVRFile

        print('------- download nvr table -------')
        print(arguments.nvr)
        downloadNVRFile(flash, arguments.nvr)
        print('Download NVR table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearmodulenvr:
        from chameleon.common import eraseModuleNVR

        print('------- clear Module NVR table -------')
        eraseModuleNVR(flash)
        print('Clear  Module NVR table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.usernvr:
        from chameleon.common import downloadUserNVRFile

        print('------- download usernvr table -------')
        print(arguments.usernvr)
        downloadUserNVRFile(flash, arguments.usernvr)
        print('Download User-NVR table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearusernvr:
        from chameleon.common import eraseUserNVR

        print('------- clear Module NVR table -------')
        eraseUserNVR(flash)
        print('Clear  Module NVR table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.nvr:
        from chameleon.common import downloadAllNVRFile

        print('------- download All(Module+User) table -------')
        print(arguments.nvr)
        downloadAllNVRFile(flash, arguments.nvr)
        print('Download All(Module+User) NVR table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.clearnvr:
        from chameleon.common import eraseAllNVR

        print('------- clear All(Module+User) NVR table -------')
        eraseAllNVR(flash)
        print('Clear All(Module+User) NVR table: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.exportnvr:
        from chameleon.nvr import NVR

        print('------- export nvr table -------')
        print(arguments.exportnvr)
        nvr = NVR(broker)
        nvr.export(arguments.exportnvr)
        print('Download NVR table completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.exportelog:
        from chameleon.eventlog import EventLog

        print('------- export Event Log -------')
        print(arguments.exportelog)
        if arguments.exportelog == "elog":
            log_dir = None
        else:
            log_dir = arguments.exportelog
        elog = EventLog(broker)
        from chameleon.version import Version
        ver= Version(broker)
        curr_ver = ver.active_fw_version()
        if -1 == arguments.elognum:
            if curr_ver >= 0x01010B00:
                elog.exportAll_new(log_dir=log_dir)
            else:
                elog.exportAll(log_dir=log_dir)
        else:
            if curr_ver >= 0x01010B00:
                elog.export_new(latest_num=arguments.elognum, log_dir=log_dir)
            else:
                elog.export(latest_num=arguments.elognum, log_dir=log_dir)
        print('Download Event Log completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)
    
    if arguments.eraseElog:
        from chameleon.eventlog import EventLog

        print('------- Erase Event Log -------')
        elog = EventLog(broker)
        elog.eraseAll()
        print('Erase Event Log completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.eraseimageb:
        print('------- mass erase image B -------')
        flash.mem_mass_erase_bank_b()
        imc.mem_mass_erase_bank_b()
        # print('------- page erase image B -------')
        # flash.mem_page_erase_bank_b()
        # imc.mem_page_erase_bank_b()
        print('Erase image B: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.keyinfo:
        keys = upgrade.get_keys_info()
        print(keys)
        # k1b0, = struct.unpack('<I', flash.mem_read(Flash.K1B0_ADDR,2))
        # k2b0, = struct.unpack('<I', flash.mem_read(Flash.K2B0_ADDR,2))
        # k1b1, = struct.unpack('<I', flash.mem_read(Flash.K1B1_ADDR,2))
        # k2b1, = struct.unpack('<I', flash.mem_read(Flash.K2B1_ADDR,2))
        # print("running image, key1=", hex(k1b0), "key2=", hex(k2b0)) # if key2 == 0xffffffff means key1 is trial run, if key2==0 means key1 is normal
        # print("another image, key1=", hex(k1b1), "key2=", hex(k2b1))
        sys.exit(0)

    if arguments.clearimagestate:
        print(flash.read(Flash.MSA_UPGRADE_FLAGS_ADDR, 0x10))
        flash.erase_sector(Flash.MSA_UPGRADE_FLAGS_ADDR // Flash.SECTOR_SIZE)  # 0x309
        print(flash.read(Flash.MSA_UPGRADE_FLAGS_ADDR, 0x10))
        print("Clear image state OK")
        sys.exit(0)

    if arguments.itla:
        from chameleon.itla import ITLA

        print('------- download ITLA Firmware -------')
        print(arguments.itla)
        itla = ITLA(broker)
        itla.upgrade(arguments.itla)
        print('Download itla fw completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.dsp:
        print('------- download DSP Firmware -------')
        if "0x1" == str(arguments.dsprevision):
            if "image_normal_v" in arguments.dsp.lower() and ("_n.bin" in arguments.dsp.lower() or "_s.bin" in arguments.dsp.lower()):
                idx_start = arguments.dsp.lower().find("image_normal_v")
                idx_start +=len("image_normal_v")
                idx_end = arguments.dsp.lower().find("_n.bin") if "_n.bin" in arguments.dsp.lower() else arguments.dsp.lower().find("_s.bin")
                ver_str = arguments.dsp.lower()[idx_start:idx_end]
                v = ver_str.split('_')
                ver = ''
                for i in v:
                    v_tmp = '{:02X}'.format(int(i))
                    ver = ver + v_tmp
                dsp_version = '0x' + ver
                # print(dsp_version)
                arguments.dsprevision = dsp_version
            else:
                print("invalid dsp fw bin, format should be xxx_image_normal_vx_x_x_x_N.bin or xxx_image_normal_vx_x_x_x_S.bin")
                sys.exit(1)
        print("dsp:{}, version:{}, target:{}".format(arguments.dsp, arguments.dsprevision, arguments.dspimg))
        # sys.exit(0)

        cmd = "python dsp_move.py -d2 {} -dr {} --image {} -v -p {}".format(arguments.dsp,
                                                                            arguments.dsprevision,
                                                                            arguments.dspimg,
                                                                            arguments.port)
        # print(cmd)
        os.system(cmd)
        '''
        # Step1: merge dsp bin in local directory
        cmd = "python dsp_move.py --merge {} -dr {} -p {}".format(arguments.dsp, arguments.dsprevision, arguments.port)
        os.system(cmd)
        # Step2: move merged dsp_bin to host
        cmd = "python dsp_move.py --tohost -p {}".format(arguments.port)
        os.system(cmd)
        # Step3: move host img to flash(s25fl014) in module
        cmd = "python dsp_move.py -d -v --image {} -p {}".format(arguments.dspimg, arguments.port)
        os.system(cmd)
        print('Download DSP fw completely Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)
        
        '''
