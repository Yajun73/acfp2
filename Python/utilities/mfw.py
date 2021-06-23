
import sys
sys.path.append("../chameleon")
import argparse
import math
import os
import struct
import time

import crc32
import Flash

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Module Firmware Merge Utility')
    parser.add_argument('-m',
                        '--master',
                        action='store',
                        default = 'chameleon-fw-master.bin',
                        help='Master MCU Firmware Binary.')
    parser.add_argument('-s',
                        '--slave',
                        action='store',
                        default = 'chameleon-fw-slave.bin',
                        help='Slave MCU Firmware Binary.')
    parser.add_argument('-o',
                        '--output',
                        action='store',
                        default = 'chameleon-fw.bin',
                        help='Merged Module Firmware Binary.')
    arguments = parser.parse_args()

    with open(arguments.master, 'rb') as f:
        print('Master Binary: \t{}'.format(arguments.master))
        bin_master = f.read()
        print('Master File Size: \t{} bytes'.format(len(bin_master)))
        # bin_master_crc32 = crc32.CRC32(DEFAULT_CRC32_INIT_VALUE, bin_master, len(bin_master))
        # print('CRC32: \t{:x}'.format(bin_master_crc32))
    with open(arguments.slave, 'rb') as f:
        print('Slave Binary: \t{}'.format(arguments.slave))
        bin_slave = f.read()
        print('Slave File Size: \t{} bytes'.format(len(bin_slave)))
        # bin_slave_crc32 = crc32.CRC32(DEFAULT_CRC32_INIT_VALUE, bin_slave, len(bin_slave))
        # print('CRC32: \t{:x}'.format(bin_slave_crc32))

    bin_output = bytearray()
    if (len(bin_master) > (Flash.MAX_MAIN_CODE_SIZE - 4)):
        bin_output.extend(bin_master[:(Flash.MAX_MAIN_CODE_SIZE-4)])
    else:
        bin_output.extend(bin_master)
        bin_output.extend(b'\x00' * (Flash.MAX_MAIN_CODE_SIZE - len(bin_master) - 4))
    bin_master_crc32 = crc32.CRC32(crc32.DEFAULT_CRC32_INIT_VALUE, bin_output, len(bin_output))
    print('Master CRC32: \t{:x}'.format(bin_master_crc32))
    bin_output.extend(struct.pack('<I', bin_master_crc32))

    bin_output.extend(bin_slave)
    mod_left = (len(bin_output) + 4) % 8
    if mod_left:
        bin_output.extend(b'\x00'*(8 - mod_left))
    bin_slave_crc32 = crc32.CRC32(crc32.DEFAULT_CRC32_INIT_VALUE, bin_output[Flash.MAX_MAIN_CODE_SIZE:], len(bin_output) - Flash.MAX_MAIN_CODE_SIZE)
    print('Slave CRC32: \t{:x}'.format(bin_slave_crc32))
    bin_output.extend(struct.pack('<I', bin_slave_crc32))
    
    # with open(arguments.output, 'wb') as f:
    #     f.write(bin_output)
    
    # with open(r'slave.bin', 'wb') as f:
    #     f.write(bin_output[0x1cc00:])

    # with open(r'master.bin', 'wb') as f:
    #     f.write(bin_output[:0x1cc00])