'''
usage:
python npsbf.py -h
python npsbf.py -m <master file> -s <slave file> -d <dsp file> -b <merged file> -w # to build merged binary file
python npsbf.py -m <master file> -s <slave file> -d <dsp file> -b <merged file> -v # to verification
python npsbf.py -b <merged file> # to check merged binary file info.

python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -b ../../Release/20a05/MERGE_20a05_o_dsp.bin -w -v 
python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -d ../../Release/flash_image_normal_v0_11_2_0_N.bin -dr 0x000b0300 -b ../../Release/20a05/MERGE_20a05_w_dsp.bin -w -v
python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -d ../../Release/dsp_test.bin -dr 0x000b0300 -b ../../Release/20a05/MERGE_20a05_w_dsp_test.bin -w -v
'''
import sys

sys.path.append("..")
import os
import argparse
import struct
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE
from chameleon.flash import Flash

COMPONENT_IDX_MAIN = 0
COMPONENT_IDX_SLAVE = 1
COMPONENT_IDX_DSP = 4
COMPONENT_IDX_ITLA = 5
COMPONENT_IDX_CONFIG = 6
COMPONENT_IDX_NVR = 7
COMPONENT_IDX_MAX = 8
COMPONENT_IDX_DSP_ENCRYPT_FLAG = 15

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='NeoPhotonics Standard Binary File Utility')
    parser.add_argument('-m',
                        '--master',
                        action='store',
                        default=False,
                        help='module firmware master MCU binary filename.')
    parser.add_argument('-s',
                        '--slave',
                        action='store',
                        default=False,
                        help='module firmware slave MCU binary filename.')
    parser.add_argument('-d',
                        '--dsp',
                        action='store',
                        default=False,
                        help='DSP firmware binary filename.')
    parser.add_argument('-dr',
                        '--dsprevision',
                        action='store',
                        default=False,
                        help='DSP firmware binary revision.')
    parser.add_argument('-it',
                        '--itla',
                        action='store',
                        default=False,
                        help='ITLA firmware binary filename.')
    parser.add_argument('-itr',
                        '--itlaver',
                        action='store',
                        default=False,
                        help='ITLA firmware binary revision.')
    parser.add_argument('--cfg',
                        action='store',
                        default=False,
                        help='CONFIG binary filename.')
    parser.add_argument('--cfgver',
                        action='store',
                        default=False,
                        help='CONFIG binary revision.')
    parser.add_argument('--nvr',
                        action='store',
                        default=False,
                        help='NVR binary filename.')
    parser.add_argument('--nvrver',
                        action='store',
                        default=False,
                        help='NVR binary revision.')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default=False,
                        help='merged binary file.')
    parser.add_argument('--sn', action='store', default=False, help='module SN.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default=False,
                        help='Verify merged binary file with component binary files.')
    parser.add_argument('-w',
                        '--write',
                        action='store_true',
                        default=False,
                        help='Write merged binary file.')
    arguments = parser.parse_args()

    bin_master_version = None
    bin_slave_version = None

    bin_master = None
    bin_slave = None
    bin_dsp = None
    bin_itla = None
    bin_cfg = None
    bin_nvr = None
    oha_flag = False
    encryption_flag = False

    npsbf_header = bytearray()
    npsbf_header.extend(b'\x00' * Flash.NPSBF_BLOCK_SIZE)
    npsbf_header[0:4] = struct.pack('<I', Flash.NPSBF_MAGIC_WORD)
    npsbf_header[4:6] = struct.pack('<H', 0x0002)  # npsbf verison
    npsbf_valid_flags = 0

    if arguments.master:
        if os.path.exists(arguments.master):
            with open(arguments.master, 'rb') as fm:
                npsbf_valid_flags |= 1 << COMPONENT_IDX_MAIN
                bin = fm.read()
                bin_master_tmp = bytearray()
                # move to Firmware
                # bin_master_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
                # bin_master_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
                # bin_master_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
                bin_master_tmp.extend(bin)
                bin_master = bin_master_tmp
                bin_master_version = bin_master[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR + 4]
                # print("main revision = ",hex(struct.unpack('<I', bin_master_version)[0]))
                npsbf_header[8 + 12 * COMPONENT_IDX_MAIN:12 + 12 * COMPONENT_IDX_MAIN] = bin_master_version
                bin_len = len(bin_master)
                # print("main len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_MAIN:16 + 12 * COMPONENT_IDX_MAIN] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin_master, bin_len)
                # print("main crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_MAIN:20 + 12 * COMPONENT_IDX_MAIN] = struct.pack('<I', bin_crc32)
        else:
            print("Master binary file ", arguments.master, " doesn't exist.")
            sys.exit(0)

    if arguments.slave:
        if os.path.exists(arguments.slave):
            with open(arguments.slave, 'rb') as fs:
                npsbf_valid_flags |= 1 << COMPONENT_IDX_SLAVE
                bin = fs.read()
                bin_slave_tmp = bytearray()
                # move to Firmware
                # bin_slave_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
                # bin_slave_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
                # bin_slave_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
                bin_slave_tmp.extend(bin)
                byte_left = (len(bin) + Flash.SLAVE_FW_BIN_TAIL_LEN) % Flash.NPSBF_BLOCK_SIZE  # 0x10: tail_len
                if byte_left:
                    bin_slave_tmp.extend(b'\xff' * (Flash.NPSBF_BLOCK_SIZE - byte_left))  # padding 0xff ,old is 0
                bin_slave = bin_slave_tmp
                bin_slave_version = bin[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR + 4]
                # print("slave revision = ",hex(struct.unpack('<I', bin_slave_version)[0]))
                npsbf_header[8 + 12 * COMPONENT_IDX_SLAVE:12 + 12 * COMPONENT_IDX_SLAVE] = bin_slave_version
                if bin_slave_version != bin_master_version:
                    raise Exception("MAIN SLAVE bin revision inconsistent!")
                bin_len = len(bin_slave)  # bin_len without tail
                # print("slave len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_SLAVE:16 + 12 * COMPONENT_IDX_SLAVE] = struct.pack('<I',
                                                                                                        bin_len)  # bin_len without tail
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin_slave, bin_len)  # CRC without tail
                # print("slave crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_SLAVE:20 + 12 * COMPONENT_IDX_SLAVE] = struct.pack('<I', bin_crc32)
                # different with main_bin, slave_bin has tail(16 bytes)
                bin_slave.extend(b'\x00' * 0x8)
                bin_slave.extend(bin[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR + 4])
                bin_slave.extend(struct.pack('<I', bin_crc32))
        else:
            print("Slave binary file ", arguments.slave, " doesn't exist.")
            sys.exit(0)

    if arguments.dsp:
        if os.path.exists(arguments.dsp):
            if not arguments.dsprevision:
                print("please provide DSP firmware revision.")
                sys.exit(0)
            # check if it's encryption bin
            dsp_bin_name = arguments.dsp.lower()

            if "image_normal_v" in dsp_bin_name and ("_n.bin" in dsp_bin_name or "_s.bin" in dsp_bin_name):
                encryption_flag = "_s.bin" in dsp_bin_name
            with open(arguments.dsp, 'rb') as fs:
                npsbf_valid_flags |= 1 << COMPONENT_IDX_DSP
                npsbf_valid_flags |= encryption_flag << COMPONENT_IDX_DSP_ENCRYPT_FLAG  # added in npsbf revision:0x0002
                bin = fs.read()
                bin_dsp = bin
                npsbf_header[8 + 12 * COMPONENT_IDX_DSP:12 + 12 * COMPONENT_IDX_DSP] = struct.pack('<I', int(
                    arguments.dsprevision, 16))
                # print("dsp revision = ", hex(int(arguments.dsprevision, 16)))
                bin_len = len(bin)
                if bin_len > 0x183000:
                    oha_flag = True
                # print("dsp len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_DSP:16 + 12 * COMPONENT_IDX_DSP] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                # print("dsp crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_DSP:20 + 12 * COMPONENT_IDX_DSP] = struct.pack('<I', bin_crc32)
        else:
            print("DSP binary file ", arguments.dsp, " doesn't exist.")
            sys.exit(0)

    if arguments.itla:
        if os.path.exists(arguments.itla):
            if not arguments.itlaver:
                print("please provide ITLA firmware revision.")
                sys.exit(0)
            with open(arguments.itla, 'rb') as fs:
                npsbf_valid_flags |= 1 << COMPONENT_IDX_ITLA
                bin = fs.read()
                bin_itla = bytearray()
                bin_itla.extend(bin)
                # byte_left = len(bin) % 256
                # if byte_left:
                #     bin_tmp.extend(b'\xff' * (256 - byte_left))
                byte_left = len(bin) % 2  # pad to double-byte
                if byte_left:
                    bin_itla.extend(b'\xff')
                itlaver = int(arguments.itlaver, 16)
                # print("ITLA revision = ", hex(itlaver))
                npsbf_header[8 + 12 * COMPONENT_IDX_ITLA:12 + 12 * COMPONENT_IDX_ITLA] = struct.pack('<I', itlaver)

                bin_len = len(bin)  # len without pad, itla don't need pad?
                # print("ITLA len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_ITLA:16 + 12 * COMPONENT_IDX_ITLA] = struct.pack('<I', bin_len)

                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                # print("ITLA crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_ITLA:20 + 12 * COMPONENT_IDX_ITLA] = struct.pack('<I', bin_crc32)
        else:
            print("ITLA binary file ", arguments.itla, " doesn't exist.")
            sys.exit(0)

    if arguments.cfg:
        if os.path.exists(arguments.cfg):
            if not arguments.cfgver:
                print("please provide cfg version.")
                sys.exit(0)
            with open(arguments.cfg, 'rb') as fs:

                npsbf_valid_flags |= 1 << COMPONENT_IDX_CONFIG
                bin = fs.read()
                bin_cfg = bytearray()
                bin_cfg.extend(bin)
                cfgver = int(arguments.cfgver, 16)
                # print("Config revision = ", hex(cfgver))
                npsbf_header[8 + 12 * COMPONENT_IDX_CONFIG:12 + 12 * COMPONENT_IDX_CONFIG] = struct.pack('<I', cfgver)

                bin_len = len(bin)
                # print("ITLA len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_CONFIG:16 + 12 * COMPONENT_IDX_CONFIG] = struct.pack('<I', bin_len)

                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                # print("ITLA crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_CONFIG:20 + 12 * COMPONENT_IDX_CONFIG] = struct.pack('<I',
                                                                                                          bin_crc32)
        else:
            print("CONFIG binary file ", arguments.cfg, " doesn't exist.")
            sys.exit(0)

    if arguments.nvr:
        if os.path.exists(arguments.nvr):
            if not arguments.nvrver:
                print("please provide NVR revision.")
                sys.exit(0)
            with open(arguments.nvr, 'rb') as fs:
                npsbf_valid_flags |= 1 << COMPONENT_IDX_NVR
                bin = fs.read()
                bin_nvr = bytearray()
                bin_nvr.extend(bin)

                nvrver = int(arguments.nvrver, 16)
                # print("NVR revision = ", hex(nvrver))
                npsbf_header[8 + 12 * COMPONENT_IDX_NVR:12 + 12 * COMPONENT_IDX_NVR] = struct.pack('<I', nvrver)

                bin_len = len(bin)
                # print("NVR len = ", hex(bin_len))
                npsbf_header[12 + 12 * COMPONENT_IDX_NVR:16 + 12 * COMPONENT_IDX_NVR] = struct.pack('<I', bin_len)

                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                # print("NVR crc32 = ", hex(bin_crc32))
                npsbf_header[16 + 12 * COMPONENT_IDX_NVR:20 + 12 * COMPONENT_IDX_NVR] = struct.pack('<I', bin_crc32)
        else:
            print("NVR binary file ", arguments.nvr, " doesn't exist.")
            sys.exit(0)

    npsbf_header[6:8] = struct.pack('<H', npsbf_valid_flags)

    if arguments.binary:
        filename = arguments.binary
        if bin_master:
            if 'FW_' not in filename.upper():  # MERGE-FW_1.2.3.29-DSP_0.17.4.1-CFG_A1020600233.bin
                prefix, extension = os.path.splitext(filename)
                if "Release.bin" in filename:
                    filename = prefix + '-FW_' + "{:#010X}".format(struct.unpack('<I', bin_master_version)[0])[2:] + extension
                else: #for custom ,only major.minor.build
                    filename = prefix + '-FW_' + '0'+"{:#010X}".format(struct.unpack('<I', bin_master_version)[0])[
                                                 3:8] + extension
        if bin_dsp:
            if 'DSP_' not in filename.upper():  # MERGE-FW_1.2.3.29-DSP_0.17.4.1-CFG_A1020600233.bin
                prefix, extension = os.path.splitext(filename)
                dsp_prefix = '-DSP_'
                if oha_flag:
                    dsp_prefix += 'wo_'
                if encryption_flag:
                    dsp_prefix += 'we_'
                filename = prefix + dsp_prefix + "{:#010X}".format(int(arguments.dsprevision, 16))[2:] + extension

        if bin_itla:
            if 'ITLA_' not in filename.upper():  # MERGE-FW_1.2.3.29-DSP_0.17.4.1-CFG_A1020600233.bin
                prefix, extension = os.path.splitext(filename)
                filename = prefix + '-ITLA_' + "{:#010X}".format(int(arguments.itlaver, 16))[2:] + extension
        if bin_cfg:
            if 'CFG_' not in filename.upper():  # MERGE-FW_1.2.3.29-DSP_0.17.4.1-CFG_A1020600233.bin
                prefix, extension = os.path.splitext(filename)
                filename = prefix + '-CFG_' + arguments.sn + extension
        if bin_nvr:
            if 'NVR_' not in filename.upper():  # MERGE-FW_1.2.3.29-DSP_0.17.4.1-CFG_A1020600233.bin
                prefix, extension = os.path.splitext(filename)
                filename = prefix + '-NVR_' + arguments.sn + extension
        filename = os.path.normpath(filename)

        if arguments.write:
            with open(filename, 'wb') as f:
                if bin_master:
                    npsbf_header.extend(bin_master)
                    if len(bin_master) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(b'\xff' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_master) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_slave:
                    npsbf_header.extend(bin_slave)
                    if len(bin_slave) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(b'\xff' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_slave) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_dsp:
                    npsbf_header.extend(bin_dsp)
                    if len(bin_dsp) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(
                            b'\x00' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_dsp) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_itla:
                    npsbf_header.extend(bin_itla)
                    if len(bin_itla) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(
                            b'\xff' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_itla) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_cfg:
                    npsbf_header.extend(bin_cfg)
                    if len(bin_cfg) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(
                            b'\xff' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_cfg) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_nvr:
                    npsbf_header.extend(bin_nvr)
                    if len(bin_nvr) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(
                            b'\xff' * (Flash.NPSBF_BLOCK_SIZE - (len(bin_nvr) % Flash.NPSBF_BLOCK_SIZE)))
                print("Release: {} , Completed, Len = {:#x}".format(filename, len(npsbf_header)))
                # print(npsbf_header[0:Flash.NPSBF_BLOCK_SIZE])
                f.write(npsbf_header)

        if arguments.verify:
            bin_dict = {
                COMPONENT_IDX_MAIN: bin_master,
                COMPONENT_IDX_SLAVE: bin_slave,
                COMPONENT_IDX_DSP: bin_dsp,
                COMPONENT_IDX_ITLA: bin_itla,
                COMPONENT_IDX_CONFIG: bin_cfg,
                COMPONENT_IDX_NVR: bin_nvr,
            }
            bin_name = {
                COMPONENT_IDX_MAIN: "bin_master",
                COMPONENT_IDX_SLAVE: "bin_slave",
                COMPONENT_IDX_DSP: "bin_dsp",
                COMPONENT_IDX_ITLA: "bin_itla",
                COMPONENT_IDX_CONFIG: "bin_cfg",
                COMPONENT_IDX_NVR: "bin_nvr",
            }
            with open(filename, 'rb') as f:
                bin = f.read()
                # check header
                if not bin[0:Flash.NPSBF_BLOCK_SIZE] == npsbf_header[0:Flash.NPSBF_BLOCK_SIZE]:
                    print('FAIL: Header verification FAILED.')
                    sys.exit(1)
                component_valid_flags = struct.unpack('<H', npsbf_header[6:8])[0]
                # print(hex(component_valid_flags))
                offset = 0
                for idx in range(COMPONENT_IDX_MAX):
                    if component_valid_flags & (1 << idx):
                        bin_len = struct.unpack('<I', bin[12 + 12 * idx:16 + 12 * idx])[0]
                        if idx == COMPONENT_IDX_SLAVE:
                            bin_len += 16  # SLAVE-bin has TAIL
                        bin_crc32 = struct.unpack('<I', bin[16 + 12 * idx:20 + 12 * idx])[0]

                        if idx not in bin_dict.keys() or None == bin_dict[idx]:
                            print('FAIL: invalid component_valid_flags with {}'.format(bin_name[idx]))
                            sys.exit(1)
                        if not bin[Flash.NPSBF_HEADER_SIZE + offset:Flash.NPSBF_HEADER_SIZE+offset+bin_len]==bin_dict[idx]:
                            print('FAIL: {} image verification FAILED.'.format(bin_name[idx]))
                            sys.exit(1)
                        offset += (bin_len + Flash.NPSBF_BLOCK_SIZE - 1) // Flash.NPSBF_BLOCK_SIZE * Flash.NPSBF_BLOCK_SIZE
            print("Succeed: image verification pass")