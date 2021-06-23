'''
Move DSP fireware code from host to module
'''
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

def wait_command_complete(time_out = 30):

    returnStatus = 'In_progress'
    
    timeStartTick = time.time()
    b = Broker()
    status = b.mdio_read(0xB051)
    status = (status & 0xC000)>>14
    print(status)
    while(1):
        if status == 1:
            returnStatus = 'Complete'
            
            break;
        elif status == 3:
            returnStatus = 'Failed'
           
            break;
        elif status == 0:
            returnStatus = 'Idle'
            break
        else:
            if (time.time()-timeStartTick) > time_out:
                returnStatus = status
                print('time out')
                break;
            status = b.mdio_read(0xB051)
            status = (status & 0xC000)>>14
    #returnStatus = 'Idle'
    print(returnStatus)
    return  returnStatus

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='DSP Binary Download Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM33',
                        help='COM Port Name of Host-EVB.')
    parser.add_argument('-s',
                        '--start',
                        action='store_true',
                        default = False,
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

    # START_SECTOR = arguments.start

    # size = broker.get_dsp_len()
    # sector_count = size // Flash.SECTOR_SIZE
    # if size % Flash.SECTOR_SIZE:
    #     sector_count += 1
    # page_count = size // Flash.PAGE_SIZE
    # if size % Flash.PAGE_SIZE:
    #     page_count += 1

    # print('File Size: \t{} bytes'.format(size))
    # print('Flash Sectors: \t{}'.format(sector_count))
    # print('Flash Pages: \t{}'.format(page_count))
    # print('Flash Start Sector: \t{}'.format(START_SECTOR))

    if arguments.start:
        epoch = time.time()
        print('FW download start')
        val = broker.mdio_read(0xb04c)
        val |= 1 << 12
        broker.mdio_write(0xB04D, val)
        #return "Success!"
        status = broker.mdio_read(0xb051)
        status = (status & 0xC000)>>14
        while(1):
            if status == 1:
                returnStatus = 'Complete'
                
                break;
            elif status == 3:
                returnStatus = 'Failed'
            
                break;
            elif status == 0:
                returnStatus = 'Idle'
                break
            else:
                if (time.time()-epoch) > 300:
                    returnStatus = status
                    print('time out')
                    break;
                status = broker.mdio_read(0xB051)
                status = (status & 0xC000)>>14

        print(returnStatus)


        # if wait_command_complete() == 'Complete':
        #     print('FW download start success')
        #     # return "Success!"
        # else:
        #     print('FW download start failed')
        #     # return "Failed!"


    if arguments.download:
        print('FW download...')
        epoch = time.time()
        dsp_start_address = 0
        size_in_host = broker.get_FW_len()
        print(size_in_host)
        if broker.dcpy_fw(0x1b0000, dsp_start_address, size_in_host) == 0:
            print('dcpy_b failed.....')
            sys.exit(0)

        flash.check_dsp_crc()
        print('Verification Time: {:.3f} s'.format(time.time() - epoch))

    if arguments.verify:
        print('Verifying...')
        epoch = time.time()
        address = START_SECTOR * Flash.SECTOR_SIZE

        dsp_header_in_host = broker.get_dsp_crc_header()
        dsp_header_in_module = flash.read(address, 0x100)
        if dsp_header_in_host.upper() != dsp_header_in_module.upper():
            print('Verification failed, address {:010X}.'.format(address))
            print(dsp_header_in_host)
            print('-'*10)
            print(dsp_header_in_module)
            print('-'*10)
        else:
            print('Verification header OK, address {:010x}.'.format(address))

        size_in_module = flash.read(address, 4)
        size_in_host = broker.get_dsp_len()
        if '{:>08X}'.format(size_in_host) != size_in_module:
            print('Verification Size failed, size_in_module={:08x}, size_in_module={}'.format(size_in_host, size_in_module))
        else:
            print('Verification Size OK, size = {:08x}'.format(size_in_host))

        flash.check_dsp_crc()
        print('Verification Time: {:.3f} s'.format(time.time() - epoch))
            
    # if arguments.frame:
    #     print('Verifying frame by frame...')
    #     flash.check_dsp_crc()
    #     epoch = time.time()
    #     address = START_SECTOR * Flash.SECTOR_SIZE
    #     count = flash.read(address, 4)
    #     if '{:>08X}'.format(size) != count:
    #         print('Could not verify header sector, count={}, size={:08X}'.format(count, size))
    #         sys.exit(1)
        
    #     print('Verfication header size {}'.format(size))
    #     #address += Flash.PAGE_SIZE
    #     remaining = size
    #     while remaining:
    #         count = remaining
    #         if count > Flash.PAGE_SIZE:
    #             count = Flash.PAGE_SIZE   

    #         flash_data = flash.read(address, count)
    #         file_data = ''.join(format(b, '02x') for b in f.read(count))
    #         if flash_data != file_data:
    #             print('Verification failed at address {:010X}.'.format(address))
    #             print(flash_data)
    #             print('-'*10)
    #             print(file_data)
    #             print('-'*10)
    #             break
    #         else:
    #             print('Verification at address {:010x}.'.format(address))
    #         address += count
    #         remaining -= count

    #     print('done.\n')
    #     print('Verification Time: {:.3f} s'.format(time.time() - epoch))