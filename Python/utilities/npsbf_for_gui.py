'''
usage:
python npsbf.py -h
python npsbf.py -m <master file> -s <slave file> -d <dsp file> -b <merged file> -w # to build merged binary file
python npsbf.py -m <master file> -s <slave file> -d <dsp file> -b <merged file> -v # to verification
python npsbf.py -b <merged file> # to check merged binary file info.

python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -b ../../Release/20a05/MERGE_20a05_o_dsp.bin -w -v 
python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -d ../../Release/flash_image_normal_v0_11_2_0_N.bin -dr 0x000b0300 -b ../../Release/20a05/MERGE_20a05_w_dsp.bin -w -v
python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -d ../../Release/dsp_test.bin -dr 0x000b0300 -b ../../Release/20a05/MERGE_20a05_w_dsp_test.bin -w -v

python npsbf.py -d ../../Release/flash_image_normal_v0_14_9_0_N.bin -dr 0x000e0900 -b ../../Release/MERGE_DSP_0_14_9_0.bin -w -v
python npsbf.py -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/MERGE_DSP_0_17_4_1.bin -w -v
python npsbf.py -d ../../Release/flash_image_normal_v0_18_2_0.bin -dr 0x00120200 -b ../../Release/MERGE_DSP_0_18_2_0.bin -w -v

python npsbf.py -m ../../Release/1020ef0/chameleon-main-1020ef0.bin -b ../../Release/1020ef0/MERGE_main_1020ef0.bin -w -v
python npsbf.py -s ../../Release/1020ef0/chameleon-slave-1020ef0.bin -b ../../Release/1020ef0/MERGE_slave_1020ef0.bin -w -v
python npsbf.py -m ../../Release/1020ef1/chameleon-main-1020ef1.bin -b ../../Release/1020ef1/MERGE_main_1020ef1.bin -w -v
python npsbf.py -s ../../Release/1020ef1/chameleon-slave-1020ef1.bin -b ../../Release/1020ef1/MERGE_slave_1020ef1.bin -w -v
python npsbf.py -s ../../Release/1020ef1/chameleon-slave-1020ef1.bin -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/1020ef1/MERGE_slave_1020ef1_DSP_0_17_4_1.bin -w -v
python npsbf.py -s ../../Release/1020ef1/chameleon-main-1020ef1.bin -d ../../Release/flash_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -b ../../Release/1020ef1/MERGE_main_1020ef1_DSP_0_17_4_1.bin -w -v

python npsbf.py --cfg config-template-dual-33.xlsx -b ../../Release/MERGE.bin --sn A1020600233 -w -v
python npsbf.py -m ../../Release/20a05/chameleon-main-20a05.bin -s ../../Release/20a05/chameleon-slave-20a05.bin -d ../../Release/dsp_test.bin -dr 0x000b0300 --cfg config-template-dual-33.xlsx --sn A1020600233 -b ../../Release/20a05/MERGE_20a05_w_dsp_test.bin -w -v

'''
import sys
sys.path.append("..")
import os
import argparse
import struct
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE
from chameleon.flash import Flash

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
    parser.add_argument('-d', '--dsp', action='store', default=False, help='DSP firmware binary filename.')
    parser.add_argument('-dr', '--dsprevision', action='store', default=False, help='DSP firmware binary revision.')
    parser.add_argument('--cfg', action='store', default=False, help='module firmware config table filename.')
    parser.add_argument('--sn', action='store', default=False, help='module SN.')
    parser.add_argument('-b', '--binary', action='store', default=False, help='merged binary file.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default=False,
                        help='Verify merged binary file with component binary files.')
    parser.add_argument('-w', '--write', action='store_true', default=False, help='Write merged binary file.')
    arguments = parser.parse_args()

    npsbf_header = bytearray()
    npsbf_header.extend(b'\x00' * 256)
    npsbf_header[0:4] = struct.pack('<I', 0x20200505)
    npsbf_header[4:6] = struct.pack('<H', 0x0001)
    npsbf_valid_flags = 0

    bin_master = None
    bin_slave = None
    bin_dsp = None
    bin_cfg = None

    if arguments.master:
        if os.path.exists(arguments.master):
            with open(arguments.master, 'rb') as fm:
                npsbf_valid_flags |= 1 << 0
                bin = fm.read()
                bin_master = bin
                print("main revision = ", hex(struct.unpack('<I', bin[0x11c:0x120])[0]))
                npsbf_header[8:12] = bin[0x11c:0x120]
                bin_len = len(bin)
                print("main len = ", hex(bin_len))
                npsbf_header[12:16] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                print("main crc32 = ", hex(bin_crc32))
                npsbf_header[16:20] = struct.pack('<I', bin_crc32)
        else:
            print("Master binary file ", arguments.master, " doesn't exist.")
            sys.exit(0)

    if arguments.slave:
        if os.path.exists(arguments.slave):
            with open(arguments.slave, 'rb') as fs:
                npsbf_valid_flags |= 1 << 1
                bin = fs.read()
                bin_tmp = bytearray()
                bin_tmp.extend(bin)
                byte_left = (len(bin) + 0x10) % 256
                if byte_left:
                    bin_tmp.extend(b'\x00' * (256 - byte_left))
                bin = bin_tmp
                bin_slave = bin
                print("slave revision = ", hex(struct.unpack('<I', bin[0x11c:0x120])[0]))
                npsbf_header[20:24] = bin[0x11c:0x120]
                bin_len = len(bin)
                print("slave len = ", hex(bin_len))
                npsbf_header[24:28] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                print("slave crc32 = ", hex(bin_crc32))
                npsbf_header[28:32] = struct.pack('<I', bin_crc32)
                bin_slave.extend(b'\x00' * 0x8)
                bin_slave.extend(bin[0x11c:0x120])
                bin_slave.extend(struct.pack('<I', bin_crc32))
        else:
            print("Slave binary file ", arguments.slave, " doesn't exist.")
            sys.exit(0)

    if arguments.dsp:
        if os.path.exists(arguments.dsp):
            if not arguments.dsprevision:
                print("please provide DSP firmware revision.")
                sys.exit(0)
            with open(arguments.dsp, 'rb') as fs:
                npsbf_valid_flags |= 1 << 4
                bin = fs.read()
                bin_dsp = bin
                npsbf_header[56:60] = struct.pack('<I', int(arguments.dsprevision, 16))
                print("dsp revision = ", hex(int(arguments.dsprevision, 16)))
                bin_len = len(bin)
                print("dsp len = ", hex(bin_len))
                npsbf_header[60:64] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                print("dsp crc32 = ", hex(bin_crc32))
                npsbf_header[64:68] = struct.pack('<I', bin_crc32)
        else:
            print("DSP binary file ", arguments.dsp, " doesn't exist.")
            sys.exit(0)

    if arguments.cfg:
        if os.path.exists(arguments.cfg):
            if not arguments.sn:
                print("please provide module SN.")
                sys.exit(0)
            with open(arguments.cfg, 'rb') as fs:
                component_idx = 9
                component_start_offset = 8 + component_idx * 12
                npsbf_valid_flags |= 1 << component_idx
                from chameleon.common import buildUpgradeConfigBin, extendStreamWithPad
                bin = buildUpgradeConfigBin(arguments.cfg)
                bin_cfg = bin
                # with open('xx.bin', 'wb') as ff:
                #     ff.write(bin)
                # sn = b'\x41\x31\x30\x32\x30\x36\x30\x30\x32\x33\x33'
                sn = arguments.sn.encode()
                sn = extendStreamWithPad(sn, 16, b'\x20')
                sn_crc = CRC32(DEFAULT_CRC32_INIT_VALUE, sn, len(sn))
                npsbf_header[component_start_offset + 0:component_start_offset + 4] = struct.pack('<I', sn_crc)
                print("cfg revision, sn= ", arguments.sn, sn, 'sn_crc=', hex(sn_crc))
                bin_len = len(bin)
                print("cfg len = ", hex(bin_len))
                npsbf_header[component_start_offset + 4:component_start_offset + 8] = struct.pack('<I', bin_len)
                bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin, bin_len)
                print("cfg crc32 = ", hex(bin_crc32))
                npsbf_header[component_start_offset + 8:component_start_offset + 12] = struct.pack('<I', bin_crc32)
        else:
            print("config table file ", arguments.cfg, " doesn't exist.")
            sys.exit(0)

    npsbf_header[6:8] = struct.pack('<H', npsbf_valid_flags)

    if arguments.binary:
        filename = arguments.binary
        if bin_cfg:
            prefix, extension = os.path.splitext(filename)
            # kzeng modify, 2021-02-22
            # filename = prefix + '-cfg-' + arguments.sn + extension
            filename = prefix + extension

        if arguments.write:
            with open(filename, 'wb') as f:
                if bin_master:
                    npsbf_header.extend(bin_master)
                    if len(bin_master) % 256:
                        npsbf_header.extend(b'\x00' * (256 - (len(bin_master) % 256)))

                if bin_slave:
                    npsbf_header.extend(bin_slave)
                    if len(bin_slave) % 256:
                        npsbf_header.extend(b'\x00' * (256 - (len(bin_slave) % 256)))

                if bin_dsp:
                    npsbf_header.extend(bin_dsp)
                    if len(bin_dsp) % 256:
                        npsbf_header.extend(b'\x00' * (256 - (len(bin_dsp) % 256)))

                if bin_cfg:
                    npsbf_header.extend(bin_cfg)
                    if len(bin_cfg) % 256:
                        npsbf_header.extend(b'\xff' * (256 - (len(bin_cfg) % 256)))

                print(hex(len(npsbf_header)))
                # print(npsbf_header[0:256])
                f.write(npsbf_header)

        if arguments.verify:
            with open(filename, 'rb') as f:
                bin = f.read()
                if bin[0:256] == npsbf_header[0:256]:
                    print('Header verification succeed.')
                else:
                    print('Header verification FAILED.')
                component_valid_flags = struct.unpack('<H', npsbf_header[6:8])[0]
                print(hex(component_valid_flags))
                offset = 0
                for c in range(16):
                    if 0 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[12:16])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[16:20])[0]
                        print(hex(bin_crc32))
                        if bin[256 + offset:256 + offset + bin_len] == bin_master:
                            print('Master image verification succeed.')
                        else:
                            print('Master image verification FAILED.')
                        offset += (bin_len + 255) // 256 * 256
                        print("master offset: ", hex(offset))
                    if 1 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[24:28])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[28:32])[0]
                        print(hex(bin_crc32))
                        if bin[256 + offset:256 + offset + bin_len] == bin_slave[0:bin_len]:
                            print('Slave image verification succeed.')
                        else:
                            print('Slave image verification FAILED.')
                        offset += (bin_len + 255) // 256 * 256
                        print("slave offset: ", hex(offset))
                    if 4 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[60:64])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[64:68])[0]
                        print(hex(bin_crc32))
                        if bin[256 + offset:256 + offset + bin_len] == bin_dsp:
                            print('DSP image verification succeed.')
                        else:
                            print('DSP image verification FAILED.')
                        offset += (bin_len + 255) // 256 * 256
                    if 9 == c and (component_valid_flags & (1 << c)):
                        print('config bin verification succeed.')
