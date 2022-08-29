'''
Move DSP fireware code from host to module
usage:
Step1: merge dsp bin in local directory
python dsp_move.py --merge ../../Release/dsp_bin/canopus/canopus_image_normal_v0_17_4_1_N.bin -dr 0x00110401 -p COM3
python dsp_move.py --merge ../../Release/dsp_bin/canopus/canopus_image_normal_v1_5_0_0_N.bin -dr 0x01050000 -p COM13
python dsp_move.py --merge ../../Release/dsp_bin/canopus/canopus_image_normal_v1_6_0_0_N.bin -dr 0x01060000 -p COM3
python dsp_move.py --merge ../../Release/dsp_bin/canopus/flash_image_normal_v1_28_0_1_N.bin -dr 0x011C0001 -p COM3
python dsp_move.py --merge ../../Release/dsp_bin/canopus/flash_image_normal_v1_28_0_1_S.bin -dr 0x011C0001 -p COM3

Step2: move merged dsp_bin to host
python dsp_move.py --tohost -p COM13

Step3: move host img to flash(s25fl014) in module
python dsp_move.py -d -v -p COM13
python dsp_move.py -d -v --image b -p COM3

other utilities:
python dsp_move.py -d2 ../../Release/dsp_bin/canopus/flash_image_normal_v1_22_2_0_S.bin -dr 0x01160200 --image b -v -p COM3
python dsp_move.py --erase a -p COM3
python dsp_move.py --erase b -p COM3
python dsp_move.py --info -p COM3          #Length Crc Revision
python dsp_move.py --export dsp_exported.bin -p COM3

ref：
struct.pack('<I', xx)       pack，   <: little-endian,   I: unsigned int,    >: big-endian,
struct.pack('<H', xx)       pack，   <: little-endian,   H: unsigned short,  >: big-endian,
struct.unpack('<I', xx)     unpack， <: little-endian,   I: unsigned int,    >: big-endian,
struct.unpack('<H', xx)     unpack， <: little-endian,   H: unsigned short,  >: big-endian,
'''
import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time
import serial.tools.list_ports
from chameleon.version import Version
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.crc32 import CRC32
from chameleon.crc32 import DEFAULT_CRC32_INIT_VALUE

PROGRAM_FRAME_SIZE = 256
MERGED_DSP_TMP_FILE = '_bin_merge_dsp.bin'

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='DSP Binary Download Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM40',
                        help='COM Port Name of Host-EVB.')
    parser.add_argument('-d',
                        '--download',
                        action='store_true',
                        default = False,
                        help='Download the Binary.')
    parser.add_argument('-d2',
                        '--download2',
                        action='store',
                        default=False,
                        help='Download the Binary(dsp fw bin).')

    parser.add_argument('-v',
                        '--verify',
                        action='store_true',
                        default = False,
                        help='Verify the Binary.')
    parser.add_argument('-m',
                        '--merge',
                        action='store',
                        default = False,
                        help='pre-handle dsp bin file')
    parser.add_argument('--image',
                        action ='store',
                        default = 'A',
                        help='target image.')    
    parser.add_argument('-dr',
                        '--dsprevision',
                        action ='store',
                        default = '0x1',
                        help='DSP firmware binary revision.')    
    parser.add_argument('-t',
                        '--tohost',
                        action='store_true',
                        default = False,
                        help='From PC to Host EVB.')
    parser.add_argument('--export',
                        action='store',
                        default = False, # '_dsp_exported.bin',
                        help='Export the DSP code in module into a file')
    parser.add_argument('--erase',
                        action='store',
                        default = False,
                        help='erase DSP header A or B')    
    parser.add_argument('--info',
                        action='store_true',
                        default = False,
                        help='images header info')    
    
    arguments = parser.parse_args()

    broker = Broker()
    broker.port = arguments.port
    broker.mdio_write_set_ready()
    
    flash = Flash(broker)    

    if not arguments.image:
        print("please input target image A or B.")
        sys.exit(0)
        
    target_image = arguments.image    
    if target_image.upper() == 'A':        
        target_address = Flash.DSP_FW_START_ADDR            # DSP image A
    elif target_image.upper() == 'B':
        target_address = Flash.DSP_FW_START_ADDR_2ND      # DSP image B
    else:
        print('invalid Image')
        sys.exit(0)

    START_SECTOR = target_address // Flash.SECTOR_SIZE

    if arguments.download:
        print('=========Move DSP merged bin to Module=========')
        ver = Version(broker)
        print('current running FW version:', hex(ver.active_fw_version()))
        print("move DSP from host to target image:{}, address:{:#x}".format(target_image,target_address))
        # choice = input('Continue?[y/n]')
        # if not choice.lower() in ('y', 'yes'):
        #     sys.exit(0)
        
        epoch = time.time()
        size = broker.get_dsp_len() + 0x100 
        sector_count = size // Flash.SECTOR_SIZE
        if size % Flash.SECTOR_SIZE:
            sector_count += 1
        page_count = size // Flash.PAGE_SIZE
        if size % Flash.PAGE_SIZE:
            page_count += 1

        print('File Size: \t{} bytes'.format(size))
        print('Flash Sectors: \t{}'.format(sector_count))
        print('Flash Pages: \t{}'.format(page_count))
        print('Flash Start Sector: \t{}'.format(START_SECTOR))
        
        for s in range(sector_count):
            sys.stdout.write('\rErasing sector {:03d}, ({:03d}/{:03d})...'.format(s + START_SECTOR,s+1,sector_count))
            sys.stdout.flush()
            flash.erase_sector(s + START_SECTOR)
            sys.stdout.write('\tdone.')
            sys.stdout.flush()
        print('Erase Time: {:.3f} s'.format(time.time() - epoch))

        epoch = time.time()
        address = 0x10000 # Host board store DSP area start
        mcu_f_addr = START_SECTOR * Flash.SECTOR_SIZE
        remaining = size
        block_idx = 0
        block_sum = size//PROGRAM_FRAME_SIZE
        # has_dcpy_v = (broker.get_host_fw_version() >= 0x2000c and ver.val['A_image'] >= 0x20b00) # 0x2000c -> 2.0.12
        has_dcpy_v = broker.get_host_fw_version() >= 0x2000c
        if not has_dcpy_v:
            print("Not support *dcpy_v, suggest to update host FW to 2.0.12+")
            time.sleep(1)

        while remaining:
            loop_start_time = time.time()
            count = PROGRAM_FRAME_SIZE
            if remaining < PROGRAM_FRAME_SIZE:
                count = remaining

            while not broker.ddb_idle():
                pass

            retry_times_crc = 0                        
            while (True):
                retry_times_dcpy = 0
                while broker.dcpy(address, 0x9c04, count) == 0:
                    print('dcpy err, retry...')
                    time.sleep(1)
                    retry_times_dcpy += 1
                    if retry_times_dcpy > 3:
                        print('dcpy retry times exceed limit, please download again!')
                        sys.exit(0)

                if not has_dcpy_v:
                    break   
                
                if broker.dcpy_v(address, 0x9c04, count) == 1:
                    break
                
                print('dcpy_v CRC err, retry...')
                retry_times_crc += 1
                if retry_times_crc > 3:
                    print('dcpy_v CRC retry times exceed limit, please download again!')
                    sys.exit(0)

            flash.program_from_host(mcu_f_addr, count)  #program ex-flash by DDB::flash()->program                                  
            
            while broker.ddb_cip():
                pass

            print('\rHostAddr: {:#010X}, Count: {}({}/{}), ModuleAddr = {:#010X}\t'.format(address,
                                                                                            count,
                                                                                            block_idx + 1,
                                                                                            block_sum,
                                                                                            mcu_f_addr,
                                                                                            ),
                  end="")
            
            address += count
            mcu_f_addr += count
            remaining -= count
            block_idx +=1
            #time.sleep(0.02)

        print('\nProgramming Time: {:.3f} s'.format(time.time() - epoch))
        if target_address == Flash.DSP_FW_START_ADDR:
            flash.check_dsp_crc(0)
        else:
            flash.check_dsp_crc(1)
        sys.exit(0)

    if arguments.download2:
        time_start = time.time()
        print('=========DSP Bin Merge=========')
        if not arguments.dsprevision:
            print("please provide target DSP firmware revision.")
            sys.exit(0)
        target_revision = int(arguments.dsprevision, 16)
        print("dsp target_revision = ", hex(target_revision))

        # generate DSP merged file, include: 256 bytes header +  dsp binary(N*256bytes, padding 0)
        print(' \n' + arguments.download2 + '\n')
        epoch = time.time()
        # dsp binary: N*256bytes, padding 0
        with open(arguments.download2, 'rb') as f:
            dsp_str = f.read()
            print('origin Size={} bytes \n'.format(len(dsp_str)))

        dsp_len = len(dsp_str)
        tail_len = dsp_len % 256
        if tail_len != 0:
            tail_padding = b'\x00' * (256 - tail_len)
            dsp_str = dsp_str + tail_padding
            print('Can not div 256 and adjust its len,', dsp_len, 256 - tail_len, len(dsp_str), '\n')
            # dsp-bin Header: 256bytes, padding 0
        dsp_bin_name = arguments.download2.lower()
        encryption_flag = False
        if "image_normal_v" in dsp_bin_name and ("_n.bin" in dsp_bin_name or "_s.bin" in dsp_bin_name):
            encryption_flag = "_s.bin" in dsp_bin_name
        else:
            print("invalid bin, format should be xxx_image_normal_vx_x_x_x_N.bin or xxx_image_normal_vx_x_x_x_S.bin")
            sys.exit(1)
        crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, dsp_str, len(dsp_str))
        print('len=0x{:x}, crc32=0x{:x}, encryption_flag:{}'.format(len(dsp_str), crc32, encryption_flag))
        stream = bytearray()

        stream.extend(struct.pack('<I', len(dsp_str)))
        stream.extend(struct.pack('<I', crc32))
        stream.extend(struct.pack('<I', target_revision))
        stream.extend(struct.pack('<I', Flash.DSP_ENCRYPT_FLAG_VAL if encryption_flag else 0))
        stream.extend(b'\x00' * (256 - 16))

        stream.extend(dsp_str)
        with open(MERGED_DSP_TMP_FILE, 'wb') as f:
            f.write(stream)

        print('Merge Time: {:.3f} s'.format(time.time() - epoch))

        print('=========Download DSP merged bin to Module=========')
        ver = Version(broker)
        print('current running FW version:', hex(ver.active_fw_version()))
        print("Download DSP FW bin to target image:{}, address:{:#x}".format(target_image, target_address))

        epoch = time.time()
        with open(MERGED_DSP_TMP_FILE, 'rb') as f:
            merg_bin = f.read()
            size = len(merg_bin)
            sector_count = size // Flash.SECTOR_SIZE
            if size % Flash.SECTOR_SIZE:
                sector_count += 1

            mcu_f_addr = START_SECTOR * Flash.SECTOR_SIZE
            print('File Total Size: \t{:#x} bytes'.format(size))
            print('Flash Sectors Count: \t{}'.format(sector_count))
            print('Flash Start Sector: \t{:#x}'.format(START_SECTOR))
            print('Flash Start Addr: \t {:#x}'.format(mcu_f_addr))

            # choice = input('Continue?[y/n]')
            # if not choice.lower() in ('y', 'yes'):
            #     sys.exit(0)
            for s in range(sector_count):
                sys.stdout.write('\rErasing sector {:#05x}, ({:03d}/{:03d})...'.format(s + START_SECTOR,
                                                                                       s + 1,
                                                                                       sector_count))
                sys.stdout.flush()
                flash.erase_sector(s + START_SECTOR)
                sys.stdout.write('\tdone.')
                sys.stdout.flush()
            print('Erase Time: {:.3f} s'.format(time.time() - epoch))

        epoch = time.time()

        flash.program_bulk_sw(mcu_f_addr,merg_bin)

        print('Programming Time: {:.3f} s'.format(time.time() - epoch))
        print('=========CHECK DATA CRC =========')
        if target_address == Flash.DSP_FW_START_ADDR:
            flash.check_dsp_crc(0)
        else:
            flash.check_dsp_crc(1)
        print("Download complete, total used time: {:.3f} s".format(time.time() -time_start))
        sys.exit(0)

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

        # flash.check_dsp_crc()
        if target_address == Flash.DSP_FW_START_ADDR:
            flash.check_dsp_crc(0)
        else:
            flash.check_dsp_crc(1)
        
        print('Verification Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)
            
    if arguments.merge:
        print('=========DSP Bin Merge=========')
        if not arguments.dsprevision:
            print("please provide target DSP firmware revision.")
            sys.exit(0)
        target_revision = int(arguments.dsprevision, 16)
        print("dsp target_revision = ", hex(target_revision))
                
        # generate DSP merged file, include: 256 bytes header +  dsp binary(N*256bytes, padding 0)
        print(' \n' + arguments.merge + '\n')
        epoch = time.time()
        # dsp binary: N*256bytes, padding 0
        with open(arguments.merge, 'rb') as f:
            dsp_str = f.read()
            print('origin Size={} bytes \n'.format(len(dsp_str)))
        
        dsp_len = len(dsp_str)
        tail_len = dsp_len % 256
        if tail_len != 0:
            tail_padding = b'\x00' * (256 - tail_len)
            dsp_str = dsp_str + tail_padding
            print('Can not div 256 and adjust its len,', dsp_len, 256 - tail_len, len(dsp_str), '\n')            
        # dsp-bin Header: 256bytes, padding 0
        dsp_bin_name = arguments.merge.lower()
        encryption_flag = False
        if "image_normal_v" in dsp_bin_name and ("_n.bin" in dsp_bin_name or "_s.bin" in dsp_bin_name):
            encryption_flag = "_s.bin" in dsp_bin_name
        else:
            print(
                "invalid dsp fw bin, format should be xxx_image_normal_vx_x_x_x_N.bin or xxx_image_normal_vx_x_x_x_S.bin")
            sys.exit(1)
        crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, dsp_str, len(dsp_str))   
        print('len=0x{:x}, crc32=0x{:x}, encryption_flag:{}'.format(len(dsp_str), crc32, encryption_flag))
        stream = bytearray()
        
        stream.extend(struct.pack('<I', len(dsp_str)))  
        stream.extend(struct.pack('<I', crc32))
        stream.extend(struct.pack('<I', target_revision))
        stream.extend(struct.pack('<I', Flash.DSP_ENCRYPT_FLAG_VAL if encryption_flag else 0))
        stream.extend(b'\x00' * (256 - 16))
        
        stream.extend(dsp_str)
        with open(MERGED_DSP_TMP_FILE, 'wb') as f:
            f.write(stream)        
        
        print('Merge Time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)
            
    if arguments.tohost:
        # Move DSP merged file from PC to HOST evb
        print('=========Move DSP merged bin to HOST evb=========')
        epoch = time.time()
        dlfilespath = MERGED_DSP_TMP_FILE
        dwld_start_address = '0x10000'
        print('host dwld_start_address={} \n'.format(dwld_start_address))
        file_len = os.path.getsize(dlfilespath)

        buffer_string = ''
        ser = serial.Serial(arguments.port, 9600, timeout=1, writeTimeout=0 )

        # Erasing sector and set download flag
        for i in range(0, 25):
            addr = 65536 + i * 65536
            # print("erasing addr: " + hex(addr))
            print("\rerasing host exflash addr: {:#x}".format(addr),end='')
            tx1 = ("*S25FL -e " + str(addr) + " \r\n").encode()
            ser.write(tx1)
            time.sleep(0.5)
            line1 = ser.readline(100)
            line1 = ser.readline(100)
            if not ('$0000' in str(line1)):
                print('DWLD erase failed...')
                sys.exit(0)
        print("\nerasing complete")
        # Set start addr, *DWLD -h/s/v/c [addr] [len]                
        tx1 = ("*DWLD -s " + str(dwld_start_address) + " " + str(file_len) + " \r\n").encode()
        ser.write(tx1)
        time.sleep(0.5)
        buffer_string = ''
        line1 = ser.readline(100)
        line2 = ser.readline(100)
        line3 = ser.readline(100)
        if not ('$0000' in str(line2)):
            print('set start_address failed')
            ser.close()
            sys.exit(0)
        
        # Start sending from PC to Host EVB                
        print('start sending ...')
        f = open(dlfilespath, 'rb')

        block = 0
        end_addr = int(dwld_start_address, 16)
        print('==================')
        # print(hex(end_addr))
        while True:
            chunk = f.read(256)
            if not chunk:
                break
            
            # send data use cmd word (via comm)
            ser.write(chunk)
            block += 1
            end_addr += len(chunk)
            # time.sleep(0.07)

            try:
                while True:
                    line4 = ser.read(1)
                    if b'' != line4:
                        break
                    time.sleep(0.15)
                
                # print(line4)
                # if 'U' in str(line4):
                if b'U' == line4:
                    status = 'OK'
                else:
                    print('not ok, pass ...')
                    status = "FAILED"
                    # break
            except:
                status = "FAILED#1"
                print('read skip ...')
                
            # print("\rblock: #" +  str(block) + "\tdownloading: " + str(len(chunk))
            #     + "\tend addr: " + str(hex(end_addr + len(chunk)))
            #     + "\tstatus: " + status ,end='')
            print("\rblock: #{}\tdownloading: {}\tend addr:{:#x}\tstatus:{}".format(block,
                                                                             len(chunk),
                                                                             end_addr + len(chunk),
                                                                             status),
                  end='')
            if status != 'OK':
                print("Failed..., please try again", status)
                sys.exit(0)
            # break
        print("\ndownload to Host complete")
        f.seek(0,0)
        da = f.read(8)
        # len_in_file = struct.unpack('>I',da[:4])[0]
        # crc_in_file = str(hex(struct.unpack('>I', da[4:])[0]))
        len_in_file = struct.unpack('<I',da[:4])[0]
        crc_in_file = str(hex(struct.unpack('<I', da[4:])[0]))
        crc_in_file_1 = struct.unpack('<I', da[4:])[0]
        print("len_in_file:{:#x},crc_in_file:{:#x}".format(len_in_file,crc_in_file_1))
        addr = '0x10100'
        tx1 = ("*s25fl -v " + str(addr) + " " + str(len_in_file) + " \r\n").encode()
        ser.write(tx1)
        time.sleep(0.5)
        buffer_string = ''
        line1 = ser.readline(100)
        line2 = ser.readline(100)
        line3 = ser.readline(100)
        if ('$0000' in str(line2)):
            print('begin crc calculte')
            while True:
                tx1 = ("*s25fl -rcrc \r\n").encode()
                ser.write(tx1)
                time.sleep(0.5)
                buffer_string = ''
                line1 = ser.readline(100)
                line2 = ser.readline(100)
                line3 = ser.readline(100)
                if ('$0000' in str(line2)):
                    if not (crc_in_file in str(line2)):   
                        print("crc calculate done but crc not match")           
                        ser.close()
                        sys.exit()
                    print("CRC calculate done and CRC match")
                    break   
                print("crc calculte in processing ....")

            print('dsp download time: {:.3f} s'.format(time.time() - epoch))
            print("send complete\r\n")
        else:
            print("not support crc calculte")                         
            
        print('dsp download time: {:.3f} s'.format(time.time() - epoch))
        print("send complete\r\n")
        f.close( )
        ser.close() 
        sys.exit(0)       

    if arguments.export:
        #Export the merged DSP bin file from module, time: 13440.972 s
        print('export DSP code from module, output file=', arguments.export)
        
        epoch = time.time()
        stream = bytearray()                
        address = START_SECTOR * Flash.SECTOR_SIZE
        header = flash.rb(address, 0x100)     
        stream.extend(header)
        address += 0x100
           
        # size = struct.unpack('>I', header[0x0:4])[0]
        # crc32_in_header = struct.unpack('>I', header[0x4:8])[0]
        size = struct.unpack('<I', header[0x0:4])[0]
        crc32_in_header = struct.unpack('<I', header[0x4:8])[0]
        print(hex(size), hex(crc32_in_header))

        count = size // Flash.PAGE_SIZE
        if (size % Flash.PAGE_SIZE) != 0:
            print('Should never reach here!')
            count += 1
         
        for i in range(count):
            print(i, hex(address))
            flash_data = flash.rb(address, Flash.PAGE_SIZE)
            stream.extend(flash_data)
            address += Flash.PAGE_SIZE    

        print(hex(len(stream)))
        with open(arguments.export, 'wb') as f:
            f.write(stream)        
        f.close()        
        print('Export done, time: {:.3f} s'.format(time.time() - epoch))
        sys.exit(0)

    if arguments.info:
        epoch = time.time()       
        image_a_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR)         
        image_b_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR_2ND)     
        # print('DSP Image A', hex(image_a_header['length']), hex(image_a_header['crc']), hex(image_a_header['revision']), "is_new_format=", image_a_header['is_new_format'])    
        # print('DSP Image B', hex(image_b_header['length']), hex(image_b_header['crc']), hex(image_b_header['revision']), "is_new_format=", image_b_header['is_new_format'])    
        # print('DSP Image A', hex(image_a_header['length']), hex(image_a_header['crc']), hex(image_a_header['revision']))
        # print('DSP Image B', hex(image_b_header['length']), hex(image_b_header['crc']), hex(image_b_header['revision']))

        print("DSP Img A, lengh:{:#x}, crc: {:#x}, revision:{:#x}, encrypt_flag:{:#x}".format(image_a_header['length'],
                                                                                              image_a_header['crc'],
                                                                                              image_a_header['revision'],
                                                                                              image_a_header['encrypt_flag'],
                                                                                              ))
        print("DSP Img B, lengh:{:#x}, crc: {:#x}, revision:{:#x}, encrypt_flag:{:#x}".format(image_b_header['length'],
                                                                                              image_b_header['crc'],
                                                                                              image_b_header['revision'],
                                                                                              image_b_header['encrypt_flag'],
                                                                                              ))
        sys.exit(0)
            
    if arguments.erase:
        if not arguments.erase.lower() in ('a', 'b'):
            print("invalid copy parameter(a or b)")
            sys.exit(0)            
        epoch = time.time()        
        if arguments.erase.lower() == "a":
            src_addr = Flash.DSP_FW_START_ADDR
        else:
            src_addr = Flash.DSP_FW_START_ADDR_2ND         
        flash.erase_sector_x(src_addr, 0x100) # just need erase DSP header
        print("erase image:{} OK".format(arguments.erase))       
        sys.exit(0)
