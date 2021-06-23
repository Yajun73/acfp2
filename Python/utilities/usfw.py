
import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time
sys.path.append("../chameleon")
import crc32
from random import randint 

from chameleon.broker import Broker
from chameleon.imc import IMC

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Master MCU Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM13',
                        help='COM Port Name of Host-EVB.')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = 'chameleon-fw-master.bin',
                        help='Module Firmware Binary Filename.')
    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default = False,
                        help='Download the Binary.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default = False,
                        help='Verify Downloaded Binary.')
    parser.add_argument('-r',
                        '--random',
                        action='store_true',
                        default = False,
                        help='Randomly Verify Downloaded Binary.')
    parser.add_argument('-k',
                        '--checksum',
                        action='store_true',
                        default = False,
                        help='Verify Downloaded Binary with CRC32.')
    parser.add_argument('-c',
                        '--commit',
                        action='store_true',
                        default = False,
                        help='Commit Downloaded Binary.')

                    
    arguments = parser.parse_args()


    broker = Broker()
    broker.port = arguments.port
    mem = IMC(broker)

    if arguments.binary:
        with open(arguments.binary, 'rb') as f:
            bin_data = f.read()
            if (len(bin_data) / 8):
                bin_data += b'\x00'*(8-int(len(bin_data)/8))
            print('Binary file: \t{}'.format(arguments.binary))
            print('File Size: \t{} bytes'.format(len(bin_data)))
            bin_crc32 = crc32.CRC32(crc32.DEFAULT_CRC32_INIT_VALUE, bin_data, len(bin_data))
            
            if arguments.download:
                epoch = time.time()
                start_epoch = epoch
                
                sys.stdout.write('Download Start...')
                sys.stdout.flush()
                start_addr = 0x20000
                while start_addr < 0x20000 + 2048*58:
                    mem.mem_erase(start_addr)
                    start_addr += 2048
                print(' {:.3f} s'.format(time.time() - epoch))


                BLOCK_SIZE = 0x200
                block_start = 0
                block_size = BLOCK_SIZE
                start_addr = 0x20000
                while block_start < len(bin_data):
                    epoch = time.time()
                    sys.stdout.write('Downloading 0x{:x} '.format(block_start))
                    if len(bin_data) - block_start > BLOCK_SIZE:
                        sys.stdout.write(' with {} bytes ...'.format(BLOCK_SIZE))
                        sys.stdout.flush()
                        mem.mem_write(start_addr, bin_data[block_start:block_start+BLOCK_SIZE])
                        print(' {:.3f} s'.format(time.time() - epoch))
                        block_start += BLOCK_SIZE
                        start_addr += BLOCK_SIZE
                    else:
                        sys.stdout.write(' with {} bytes ...'.format(len(bin_data) - block_start))
                        sys.stdout.flush()
                        mem.mem_write(start_addr, bin_data[block_start:])
                        print(' {:.3f} s'.format(time.time() - epoch))
                        break
               
                print('Totally {:.3f} s'.format(time.time() - start_epoch))

        if arguments.verify:
            passed = False
            start_epoch = time.time()

            if arguments.checksum:
                img_crc32 = mem.mem_crc32(0x20000, len(bin_data))
                print("image crc32 {:x} vs binary crc32 {:x}".format(img_crc32, bin_crc32))  
                passed =   img_crc32 == bin_crc32
            elif arguments.random:
                BLOCK_SIZE = 0x200
                passed = True
                for i in range(10):
                    if 0 == i:
                        block_start = len(bin_data)//BLOCK_SIZE * BLOCK_SIZE
                        block_len = len(bin_data) - block_start
                    else:
                        block_start = randint(0, len(bin_data)//BLOCK_SIZE) * BLOCK_SIZE
                        block_len = BLOCK_SIZE
                    epoch = time.time()
                    sys.stdout.write('Verifying 0x{:x} '.format(block_start))
                    sys.stdout.write(' with {} bytes ...'.format(block_len))
                    sys.stdout.flush()
                    data = mem.mem_read(0x20000 + block_start, block_len//2)
                    if data == bin_data[block_start:block_start+block_len]:
                        print(' okay! {:.3f} s'.format(time.time() - epoch))
                    else:
                        print(' oops! {:.3f} s'.format(time.time() - epoch))
                        passed = False
            else:  
                passed = True             
                epoch = start_epoch
                BLOCK_SIZE = 0x200
                block_start = 0
                block_size = BLOCK_SIZE
                start_addr = 0x20000
                while block_start < len(bin_data):
                    epoch = time.time()
                    sys.stdout.write('Verifying 0x{:x} '.format(block_start))
                    if len(bin_data) - block_start > BLOCK_SIZE:
                        sys.stdout.write(' with {} bytes ...'.format(BLOCK_SIZE))
                        sys.stdout.flush()
                        data = mem.mem_read(start_addr, BLOCK_SIZE//2)
                        if data == bin_data[block_start:block_start+BLOCK_SIZE]:
                            print(' okay! {:.3f} s'.format(time.time() - epoch))
                        else:
                            print(' oops! {:.3f} s'.format(time.time() - epoch))
                            passed = False
                        block_start += BLOCK_SIZE
                        start_addr += BLOCK_SIZE
                    else:
                        sys.stdout.write(' with {} bytes ...'.format(len(bin_data) - block_start))
                        sys.stdout.flush()
                        data = mem.mem_read(start_addr, (len(bin_data) - block_start)//2)
                        if data == bin_data[block_start:]:
                            print(' okay! {:.3f} s'.format(time.time() - epoch))
                        else:
                            print(' oops! {:.3f} s'.format(time.time() - epoch))
                            passed = False
                        break
                
            print('Totally {:.3f} s'.format(time.time() - start_epoch))

            if arguments.commit and passed:
                k1b0, = struct.unpack('<I', mem.mem_read(0x1dfe0,2))
                k2b0, = struct.unpack('<I', mem.mem_read(0x1dfe8,2))
                k1b1 = k1b0 + 1
                mem.mem_write(0x3dfe0, struct.pack('<I', k1b1) + b'\x00'*8)
                mem.mem_write(0x3dfe8, struct.pack('<I', 0)*2)