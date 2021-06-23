import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time

from chameleon.broker import Broker
from chameleon.flash import Flash

PROGRAM_FRAME_SIZE = 256 * 7

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='DSP Binary Download Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM16',
                        help='COM Port Name of Host-EVB.')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default = 'm200c_flash_image_normal_1_3_0_0N.bin',
                        help='DSP Binary Filename.')
    parser.add_argument('-s',
                        '--start',
                        action='store',
                        default = 0,
                        help='Start Sector.')
    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default = False,
                        help='Download the Binary.')
    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default = False,
                        help='Verify the Binary.')
    arguments = parser.parse_args()


    broker = Broker()
    broker.port = arguments.port
    flash = Flash(broker)

    START_SECTOR = arguments.start

    if arguments.binary:
        with open(arguments.binary, 'rb') as f:
            f.seek(0, os.SEEK_END)
            size = f.tell()
            f.seek(0)
            # size += Flash.PAGE_SIZE
            sector_count = size // Flash.SECTOR_SIZE
            if size % Flash.SECTOR_SIZE:
                sector_count += 1
            page_count = size // Flash.PAGE_SIZE
            if size % Flash.PAGE_SIZE:
                page_count += 1
                # size += size % Flash.PAGE_SIZE

            print('Binary file: \t{}'.format(arguments.binary))
            print('File Size: \t{} bytes'.format(size))
            print('Flash Sectors: \t{}'.format(sector_count))
            print('Flash Pages: \t{}'.format(page_count))
            print('Flash Start Sector: \t{}'.format(START_SECTOR))

            if arguments.download:
                epoch = time.time()
                for s in range(sector_count):
                    sys.stdout.write('Erasing sector {}...'.format(s + START_SECTOR))
                    sys.stdout.flush()
                    flash.erase_sector(s + START_SECTOR)
                    sys.stdout.write('done.\n')
                print('Erase Time: {:.3f} s'.format(time.time() - epoch))

                epoch = time.time()
                #if count != ''.join(format(b, '02x') for b in struct.pack('<I', size)):
                # if '{:>08X}'.format(size - 0x100) != count:
                #     print('Could not verify header sector, count={}, size={:08X}'.format(count, size - 0x100))

                #     print('Could not program header sector.')
                #     pass
                if 0:
                    pass
                else:
                    address = 0x10000 #Host board store DSP area start
                    mcu_f_addr = START_SECTOR * Flash.SECTOR_SIZE
                    remaining = size
                    while remaining:
                        count = PROGRAM_FRAME_SIZE
                        if remaining < PROGRAM_FRAME_SIZE:
                            count = remaining

                        while not broker.ddb_idle():
                            pass

                        if broker.dcpy(address, 0x9c04, count) == 0:
                            print('dcpy failed.....')
                            sys.exit(0)
                        flash.program_from_host(mcu_f_addr, count)                        

                        while broker.ddb_cip():
                            pass

                        F = 'Programming Address: {:#010X} Count: {}, dst = {:#010X}'
                        print(F.format(address, count, mcu_f_addr))
                        address += count
                        mcu_f_addr += count
                        remaining -= count
                        #time.sleep(0.02)

                print('Programming Time: {:.3f} s'.format(time.time() - epoch))
                flash.check_dsp_crc()

            if arguments.verify:
                print('Verifying...')
                flash.check_dsp_crc()
                epoch = time.time()
                f.seek(0)
                address = START_SECTOR * Flash.SECTOR_SIZE
                count = flash.read(address, 4)
                #size -= 0x100
                #if count != ''.join(format(b, '02x') for b in struct.pack('<I', size)):
                if '{:>08X}'.format(size - 0x100) != count:
                    print('Could not verify header sector, count={}, size={:08X}'.format(count, size - 0x100))
                else:
                    print('Verfication header size {}'.format(size))
                    #address += Flash.PAGE_SIZE
                    remaining = size
                    while remaining:
                        count = remaining
                        if count > Flash.PAGE_SIZE:
                            count = Flash.PAGE_SIZE   

                        flash_data = flash.read(address, count)
                        file_data = ''.join(format(b, '02x') for b in f.read(count))
                        if flash_data != file_data:
                            print('Verification failed at address {:010X}.'.format(address))
                            print(flash_data)
                            print('-'*10)
                            print(file_data)
                            print('-'*10)
                            break
                        else:
                            print('Verification at address {:010x}.'.format(address))
                        address += count
                        remaining -= count
                print('done.\n')
                print('Verification Time: {:.3f} s'.format(time.time() - epoch))
            

