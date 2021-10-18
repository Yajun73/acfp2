
import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time
import crc32 

from chameleon.broker import Broker

def module_upgrade_start(b):
    b051 = b.mdio_read(0xb051)
    if (b051 & 0xf000 == 0x1000): # idle
        b.mdio_write(0xb04d, 0x1000) # upgrade start
        while (b.mdio_read(0xb051) & 0xf000 == 0x2000): # command in process
            pass
    return b.mdio_read(0xb051)

def module_upgrade_downloading(b, data):
    # BLOCK_SIZE = b.mdio_read(0xb04c) & 0x7fff
    BLOCK_SIZE = 128
    block_start_addr = 0

    while block_start_addr < len(data):
        if (len(data) - block_start_addr > BLOCK_SIZE*2):
            block_size = BLOCK_SIZE
        else:
            block_size = (len(data) - block_start_addr) // 2

        epoch = time.time()
        sys.stdout.write('Downloading at 0x{:x} with {} bytes...'.format(
            block_start_addr, block_size * 2
        ))
        sys.stdout.flush()
        
        b.mdio_write(0xbc00, block_size)
        for i in range(block_size):
            b.mdio_write(0xbc01+i, 
                struct.unpack('<H', data[block_start_addr + i*2:block_start_addr + i*2 + 2])[0])
        b.mdio_write(0xb04c, 0x8000)

        # time.sleep(1)

        while True:
            b04c = b.mdio_read(0xb04c)
            # print(b04c)
            if b04c & 0x8000 == 0x0:
                break
            pass

        block_start_addr += block_size*2
        print(' {:.3f} s'.format(time.time() - epoch))

def module_upgrade_complete(b):
    b051 = b.mdio_read(0xb051)
    if (b051 & 0xf000 == 0x1000): # idle
        b.mdio_write(0xb04d, 0x2000) # upgrade complete
        while (b.mdio_read(0xb051) & 0xf000 == 0x2000): # command in process
            pass
    return b.mdio_read(0xb051)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Module Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM13',
                        help='COM Port Name of Host-EVB.')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = 'chameleon-fw.bin',
                        help='Module Firmware Binary Filename.')
    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default = False,
                        help='Download the Binary.')
    arguments = parser.parse_args()


    broker = Broker()
    broker.port = arguments.port

    if arguments.binary:
        with open(arguments.binary, 'rb') as f:
            bin_data = f.read()
            print('Binary file: \t{}'.format(arguments.binary))
            print('File Size: \t{} bytes'.format(len(bin_data)))

            if arguments.download:
                epoch = time.time()
                epoch_start = epoch
                sys.stdout.write('Download Start...')
                sys.stdout.flush()
                b051 = module_upgrade_start(broker)
                print(' B051:{:x} {:.3f} s'.format(b051, time.time() - epoch))

                module_upgrade_downloading(broker, bin_data)

                epoch = time.time()
                sys.stdout.write('Download Complete...')
                sys.stdout.flush()
                b051 = module_upgrade_complete(broker)
                print(' B051:{:x} {:.3f} s'.format(b051, time.time() - epoch))

                print(' Totally {:.3f} s'.format(time.time() - epoch_start))