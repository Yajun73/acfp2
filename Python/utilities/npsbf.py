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
    
if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='NeoPhotonics Standard Binary File Utility')
    parser.add_argument('-m',
                        '--master',
                        action='store',
                        default = False,
                        help='module firmware master MCU binary filename.')
    parser.add_argument('-s',
                    '--slave',
                    action='store',
                    default = False,
                    help='module firmware slave MCU binary filename.')
    parser.add_argument('-d',
                    '--dsp',
                    action='store',
                    default = False,
                    help='DSP firmware binary filename.')    
    parser.add_argument('-dr',
                    '--dsprevision',
                    action='store',
                    default = False,
                    help='DSP firmware binary revision.')  
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = False,
                        help='merged binary file.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default = False,
                        help='Verify merged binary file with component binary files.')
    parser.add_argument('-w',
                        '--write',
                        action='store_true',
                        default = False,
                        help='Write merged binary file.')
    arguments = parser.parse_args()
    

    npsbf_header = bytearray()
    npsbf_header.extend(b'\x00'*Flash.NPSBF_BLOCK_SIZE)
    npsbf_header[0:4] = struct.pack('<I', 0x20200505)
    npsbf_header[4:6] = struct.pack('<H', 0x0001)
    npsbf_valid_flags = 0


    bin_master = None
    bin_slave = None
    bin_dsp = None

    if arguments.master:
        if os.path.exists(arguments.master):
            with open(arguments.master, 'rb') as fm:
               npsbf_valid_flags |=  1<<0
               bin = fm.read()
            #    bin_master = bin
               bin_master_tmp = bytearray()
               # bin_master_tmp.extend(bin[0:0x494])
               # bin_master_tmp.extend(b'\xff'*((0x2000-0x494)))
               bin_master_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
               bin_master_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
               bin_master_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
               bin_master = bin_master_tmp
               print("main revision = ", hex(struct.unpack('<I', bin_master[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4])[0]))
               npsbf_header[8:12] = bin_master[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4]
               bin_len = len(bin_master)
               print("main len = ", hex(bin_len))
               npsbf_header[12:16] = struct.pack('<I', bin_len)
               bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin_master, bin_len)
               print("main crc32 = ", hex(bin_crc32))
               npsbf_header[16:20] = struct.pack('<I', bin_crc32)
        else:
            print("Master binary file ", arguments.master, " doesn't exist.")
            sys.exit(0)

    if arguments.slave:
        if os.path.exists(arguments.slave):
            with open(arguments.slave, 'rb') as fs:
               npsbf_valid_flags |=  1<<1
               bin = fs.read()
               # bin_tmp = bytearray()
               # bin_tmp.extend(bin)
               bin_slave_tmp = bytearray()
               bin_slave_tmp.extend(bin[0:Flash.SIGNATURE_START_ADDR])
               bin_slave_tmp.extend(b'\xff'*(Flash.SIGNATURE_END_ADDR-Flash.SIGNATURE_START_ADDR))
               bin_slave_tmp.extend(bin[Flash.SIGNATURE_END_ADDR:])
               byte_left = (len(bin) + Flash.SLAVE_FW_BIN_TAIL_LEN) % Flash.NPSBF_BLOCK_SIZE #0x10: tail_len
               if byte_left:
                   bin_slave_tmp.extend(b'\xff'*(Flash.NPSBF_BLOCK_SIZE - byte_left)) # padding 0xff ,old is 0
               # bin = bin_tmp
               bin_slave = bin_slave_tmp
               print("slave revision = ", hex(struct.unpack('<I', bin[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4])[0]))
               npsbf_header[20:24] = bin[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4]
               if npsbf_header[20:24] != npsbf_header[8:12]:
                   raise Exception("MAIN SLAVE bin revision inconsistent!")
               bin_len = len(bin_slave)   # bin_len without tail
               print("slave len = ", hex(bin_len))
               npsbf_header[24:28] = struct.pack('<I', bin_len) # bin_len without tail
               bin_crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, bin_slave, bin_len) # CRC without tail
               print("slave crc32 = ", hex(bin_crc32))
               npsbf_header[28:32] = struct.pack('<I', bin_crc32)
               # different with main_bin, slave_bin has tail
               bin_slave.extend(b'\x00'*0x8)               
               bin_slave.extend(bin[Flash.VERSION_BASE_ADDR:Flash.VERSION_BASE_ADDR+4])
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
               npsbf_valid_flags |=  1<<4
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

    npsbf_header[6:8] = struct.pack('<H', npsbf_valid_flags)

    if arguments.binary:
        if arguments.write:
            with open(arguments.binary, 'wb') as f:
                npsbf_header.extend(bin_master)
                if len(bin_master) % Flash.NPSBF_BLOCK_SIZE:
                    npsbf_header.extend(b'\xff'*(Flash.NPSBF_BLOCK_SIZE - (len(bin_master) % Flash.NPSBF_BLOCK_SIZE)))
                npsbf_header.extend(bin_slave)
                if len(bin_slave) % Flash.NPSBF_BLOCK_SIZE:
                    npsbf_header.extend(b'\xff'*(Flash.NPSBF_BLOCK_SIZE - (len(bin_slave) % Flash.NPSBF_BLOCK_SIZE)))
                if bin_dsp:
                    npsbf_header.extend(bin_dsp)
                    if len(bin_dsp) % Flash.NPSBF_BLOCK_SIZE:
                        npsbf_header.extend(b'\x00'*(Flash.NPSBF_BLOCK_SIZE - (len(bin_dsp) % Flash.NPSBF_BLOCK_SIZE)))
                print(hex(len(npsbf_header)))
                # print(npsbf_header[0:Flash.NPSBF_BLOCK_SIZE])
                f.write(npsbf_header)

        if arguments.verify:
            with open(arguments.binary, 'rb') as f:
                bin = f.read()
                if bin[0:Flash.NPSBF_BLOCK_SIZE] == npsbf_header[0:Flash.NPSBF_BLOCK_SIZE]:
                    print('Header verification succeed.')
                else:
                    print('Header verification FAILED.')
                component_valid_flags = struct.unpack('<H', npsbf_header[6:8])[0]
                print(hex(component_valid_flags))
                offset = 0
                for c in range(16):
                    # check main-bin
                    if 0 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[12:16])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[16:20])[0]
                        print(hex(bin_crc32))
                        if bin[Flash.NPSBF_BLOCK_SIZE+offset:Flash.NPSBF_BLOCK_SIZE+offset+bin_len] == bin_master:
                            print('Master image verification succeed.')
                        else:
                            print('Master image verification FAILED.')
                        offset += (bin_len + Flash.NPSBF_BLOCK_SIZE-1) // Flash.NPSBF_BLOCK_SIZE * Flash.NPSBF_BLOCK_SIZE
                        print("master offset: ", hex(offset))
                    # check slave-bin
                    if 1 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[24:28])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[28:32])[0]
                        print(hex(bin_crc32))
                        if bin[Flash.NPSBF_BLOCK_SIZE+offset:Flash.NPSBF_BLOCK_SIZE+offset+bin_len] == bin_slave[0:bin_len]:
                            print('Slave image verification succeed.')
                        else:
                            print('Slave image verification FAILED.')
                        offset += (bin_len + Flash.NPSBF_BLOCK_SIZE-1) // Flash.NPSBF_BLOCK_SIZE * Flash.NPSBF_BLOCK_SIZE
                        print("slave offset: ", hex(offset))
                    # check dsp-bin
                    if 4 == c and (component_valid_flags & (1 << c)):
                        bin_len = struct.unpack('<I', bin[60:64])[0]
                        print(hex(bin_len))
                        bin_crc32 = struct.unpack('<I', bin[64:68])[0]
                        print(hex(bin_crc32))
                        if bin[Flash.NPSBF_BLOCK_SIZE+offset:Flash.NPSBF_BLOCK_SIZE+offset+bin_len] == bin_dsp:
                            print('DSP image verification succeed.')
                        else:
                            print('DSP image verification FAILED.')
                        offset += (bin_len + Flash.NPSBF_BLOCK_SIZE-1) // Flash.NPSBF_BLOCK_SIZE * Flash.NPSBF_BLOCK_SIZE
                        


