import sys
sys.path.append(r'..\..')
import serial
import struct
import time
import datetime
import configparser
import os
import serial.tools.list_ports
import binascii

from Python.chameleon.broker import Broker
# from Python.cfp2dco.eeprom import EEPROM
from Python.chameleon.flash import Flash
from Python.chameleon.nvr import NVR

from Python.chameleon.eventlog import EventLog


# from Python.chameleon.crc import Crc32
# from Python.chameleon.common import downloadConfigFile
# import Python.utilities.calCrc

from openpyxl import load_workbook
import pandas as pd

DEBUG = False
SERIAL_ON = True
PAGE_SIZE = 256

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")
SER_BAUDRATE = cf.getint("device", "baudrate")


def set_dldsp(binfilepath):
    with open(binfilepath, 'rb') as f:
        bin = f.read()

    return("OK! " + str(len(bin)))


def set_dlfiles(file_type, dlfilespath, write_mode, dwld_start_address):
    # with open(dlfilespath, 'rb') as f:
    #     bin = f.read()

    # if file_type != 'table':
    #    return "coming soon ..."

    # print("------------------dlfilespath-----------------------")
    # return (dlfilespath)
    # verify spaces in filename? -----------------------------------------
    if " " in dlfilespath:
        print("Hint: Do not include spaces in the file name.")
        return("Hint: Do not include spaces in the file name.")
    # verify end----------------------------------------------------------

    # ----------------------------------------------------------------
    if file_type == 'fpga' or file_type == 'dsp':
        # return("handle fpga or dsp ...")
        broker = Broker()
        #broker.port = arguments.port
        broker.port = SER_PORT
        broker.baudrate = SER_BAUDRATE
        flash = Flash(broker)

        #START_SECTOR = int(arguments.start)
        if file_type == 'fpga':
            START_SECTOR = 0
        else:
            START_SECTOR = 1536

        binary = dlfilespath
        if binary:
            with open(binary, 'rb') as f:
                f.seek(0, os.SEEK_END)
                size = f.tell()
                f.seek(0)
                size += Flash.PAGE_SIZE
                sector_count = size // Flash.SECTOR_SIZE
                if size % Flash.SECTOR_SIZE:
                    sector_count += 1
                page_count = size // Flash.PAGE_SIZE
                if size % Flash.PAGE_SIZE:
                    page_count += 1
                size -= Flash.PAGE_SIZE

                print('Binary file: \t{}'.format(binary))
                print('File Size: \t{} bytes'.format(size))
                print('Flash Sectors: \t{}'.format(sector_count))
                print('Flash Pages: \t{}'.format(page_count))
                print('Flash Start Sector: \t{}'.format(START_SECTOR))

                download = True
                if download:
                    epoch = time.time()
                    for s in range(sector_count):
                        sys.stdout.write(
                            'Erasing sector {}...'.format(s + START_SECTOR))
                        sys.stdout.flush()
                        flash.erase_sector(s + START_SECTOR)
                        sys.stdout.write('done.\n')
                    print('Erase Time: {:.3f} s'.format(time.time() - epoch))

                    address = START_SECTOR * Flash.SECTOR_SIZE
                    # data = struct.pack('<I', size)
                    # print('header page data {}...'.format(size))
                    # flash.program(address, data)
                    # count = data
                    # print(count)

                    epoch = time.time()
                    # if count != ''.join(format(b, '02x') for b in struct.pack('<I', size)):
                    #     print('Could not program header sector.')
                    if 0:
                        pass
                    else:
                        address += Flash.PAGE_SIZE
                        remaining = size
                        # page_count contains head page, so here minus 1, just to page_count-1
                        for page in range(1, page_count):
                            count = Flash.PAGE_SIZE
                            if remaining < Flash.PAGE_SIZE:
                                count = remaining
                            data = f.read(count)
                            F = 'Programming page {:04d}. Address: {:#010X} Count: {}.'
                            # if page%100 == 0:
                            #     print(F.format(page, address, count))
                            print(F.format(page, address, count))
                            if write_mode == "quick":
                                #flash.program(address, data, True)
                                flash.program(address, data)
                            else:
                                flash.program(address, data)
                            address += Flash.PAGE_SIZE
                            remaining -= Flash.PAGE_SIZE

                    address = START_SECTOR * Flash.SECTOR_SIZE
                    data = struct.pack('<I', size)
                    print('header page data {}...'.format(size))
                    flash.program(address, data)
                    count = flash.read(address, 4)
                    print(count)

                    print('Programming Time: {:.3f} s'.format(
                        time.time() - epoch))

                verify = False
                if verify:
                    print('Verifying...')
                    epoch = time.time()
                    f.seek(0)
                    address = START_SECTOR * Flash.SECTOR_SIZE
                    count = flash.read(address, 4)
                    if count != ''.join(format(b, '02x') for b in struct.pack('<I', size)):
                        print('Could not verify header sector.')
                    else:
                        print('Verfication header size {}'.format(size))
                        address += Flash.PAGE_SIZE
                        remaining = size
                        while remaining:
                            count = remaining
                            if count > Flash.PAGE_SIZE:
                                count = Flash.PAGE_SIZE
                            data = flash.read(address, count)
                            v_data = ''.join(format(b, '02x')
                                             for b in f.read(count))
                            if data != v_data:
                                print(
                                    'Verification failed at address {:010X}.'.format(address))
                                break
                            else:
                                print(
                                    'Verification at address {:010x}.'.format(address))
                            address += count
                            remaining -= count
                    # print('done.\n')
                    #print('Verification Time: {:.3f} s'.format(time.time() - epoch))
                    print('Verification Time: {:.3f} s'.format(
                        time.time() - epoch))
        # return "handle fpga ..."
        print("Download OK! " +
              'Time Consuming: {:.3f} s'.format(time.time() - epoch))

        print("Download completely.\r\n")
        # return ('Send complet. ' + file_type + ' : ' +str(len(bin)))
        return ('Download completely. ')

    # ----------------------------------------------------------------
    if file_type == 'config_table':
        print('-------download config table-------') 
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-cfg.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch upgrade-fw-cfg ...')
        os.system("upgrade-fw-cfg.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')
        return ('Download completely. ')

        # epoch = time.time()        
        # _broker = Broker()
        # _broker.port = SER_PORT
        # _broker.baudrate = SER_BAUDRATE
        # flash = Flash(_broker)

        # params_file = dlfilespath
        # print('params_file=' + params_file)

        # downloadConfigFile(flash, params_file)  

        # print('Download config table completely, Time: {:.3f}s'.format(time.time() - epoch))
        # return ('Download completely. ')

    # ----------------------------------------------------------------
    if file_type == 'old_config_table':
        print('-------download old config table-------')
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-oldconfig.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch upgrade-fw-oldconfig ...')
        os.system("upgrade-fw-oldconfig.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')
        print("Download completely.\r\n")

    #     _broker = Broker()
    #     _broker.port = SER_PORT
    #     _broker.baudrate = SER_BAUDRATE

    #     params_file = dlfilespath

    #     wb = load_workbook(filename=params_file, data_only=True)
    #     # DSP sheet Start
    #     sheet_name = wb['DSP']

    #     dspSrcDatas = []

    #     for i in sheet_name['E']:
    #         if(None != i.value):
    #             dspSrcDatas.append(i.value)

    #     dspByteCounts = []
    #     for i in sheet_name['C']:
    #         if(None != i.value):
    #             dspByteCounts.append(i.value)

    #     if len(dspSrcDatas) != len(dspByteCounts):
    #         print("length error!\r\n")
    #         return

    #     dspDataStream = []
    #     i = 0
    #     length = len(dspSrcDatas)
    #     while i < length:
    #         data = int(dspSrcDatas[i])
    #         if data < 0:
    #             data = 256**dspByteCounts[i] + data  # completment buma

    #         byteNum = 0
    #         while byteNum < dspByteCounts[i]:
    #             dspDataStream.append((data >> (byteNum*8))
    #                                  & 0xFF)  # little endian
    #             byteNum += 1
    #         i += 1
    #     print("dspDataStream\r\n")
    #     print(dspDataStream)
    #     print("dspDataStream len\r\n")
    #     print(len(dspDataStream))
    #     i = 0
    #     total = 0
    #     while i < length:
    #         total += dspByteCounts[i]
    #         i += 1
    #     print("total len\r\n")
    #     print(total)
    # # DSP sheet End

    # # DAC Sheet Start
    #     sheet_name = wb['DAC']
    #     dacArr = []

    #     target_sheetRow = sheet_name['E']

    #     for i in target_sheetRow:
    #         if (None != i.value) and ('Translate Val' != i.value):
    #             dacArr.append(int(i.value))
    #     dacStream = []
    #     length = len(dacArr)
    #     j = 0
    #     while j < length:
    #         dacStream.append(dacArr[j] & 0xFF)  # little endian
    #         dacStream.append((dacArr[j] >> 8) & 0xFF)
    #         j += 1
    #     print("dacStream\r\n")
    #     print(dacStream)
    #     print("dacStream len\r\n")
    #     print(len(dacStream))

    # # DDM Sheet Start----------------------------------------------------------
    #     pdata = pd.read_excel(params_file, sheet_name="DDM", usecols=[0, 1, 3])
    #     pdata = pdata.dropna(how='any')
    #     ddmStream = []
    #     for index, row in pdata.iterrows():
    #         bytes_count = int(row[0])
    #         value = int(row[1])
    #         # print("bytes count: " + str(bytes_count))
    #         # print("value: " + str(value))

    #         # if bytes_count == 4:
    #         # #pass
    #         # if value < 0:
    #         # value = 256**4 + value
    #         # byteNum = 0
    #         # while byteNum < 4:
    #         # ddmStream.append((value >> (byteNum*8)) & 0xFF)
    #         # byteNum += 1
    #         # elif bytes_count == 1:
    #         # if value < 0:
    #         # value = 256 + value
    #         # ddmStream.append(value)

    #         if value < 0:
    #             value = 256**bytes_count + value  # completment buma

    #         byteNum = 0
    #         while byteNum < bytes_count:
    #             ddmStream.append((value >> (byteNum*8))
    #                              & 0xFF)  # little endian
    #             byteNum += 1

    #     print("ddmStream\r\n")
    #     print(ddmStream)
    #     print("ddmStream len\r\n")
    #     print(len(ddmStream))
    # # DDM Sheet end-------------------------------------------------------------

    #     if SERIAL_ON:
    #         CFG_TABLE_START_ADDR = 0x300000
    #         stream = dspDataStream + dacStream + ddmStream
    #         totalLen = len(stream)
    #         flash = Flash(_broker)
    #         i = 0
    #         while i < 4:
    #             flash.erase_sector(
    #                 int(CFG_TABLE_START_ADDR / flash.SECTOR_SIZE) + i)
    #             i += 1

    #         addr = CFG_TABLE_START_ADDR
    #         i = 0
    #         while totalLen >= PAGE_SIZE:
    #             sendStream = stream[i*PAGE_SIZE:(i+1)*PAGE_SIZE]
    #             print("sendStream\r\n")
    #             print(sendStream)
    #             flash.program(addr, sendStream)
    #             i += 1
    #             totalLen -= PAGE_SIZE
    #             addr += PAGE_SIZE
    #             print("totalLen left %d\r\n" % totalLen)

    #         if totalLen > 0:
    #             sendStream = stream[i*PAGE_SIZE:(i*PAGE_SIZE + totalLen)]
    #             print("sendStream\r\n")
    #             print(sendStream)
    #             flash.program(addr, sendStream)
    #             print("final send %d\r\n" % totalLen)

    #         print("write download flag to flash")
    #         flash.cfg_table_crccal_flgaset()

    #     print("Download completely.\r\n")

    if file_type == 'nvr':
        print('-------download nvr -------') 
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-nvr.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch upgrade-fw-nvr ...')
        os.system("upgrade-fw-nvr.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')
        return ('Download completely. ')

        # _broker = Broker()
        # _broker.port = SER_PORT
        # _broker.baudrate = SER_BAUDRATE
        # flash = Flash(_broker)

        # params_file = dlfilespath

        # wb = load_workbook(filename=params_file, data_only=True)
        # nvr1 = wb['Sheet1']
        # nvr2 = wb['Sheet2']
        # nvr3 = wb['Sheet3']
        # nvr4 = wb['Sheet4']

        # NVR1 = []
        # NVR2 = []
        # NVR3 = []
        # NVR4 = []
        # i = 0
        # while i < 0x80:
        #     NVR1.append(nvr1['D%d' % (4 + i)].value)
        #     NVR2.append(nvr2['D%d' % (4 + i)].value)
        #     NVR3.append(nvr3['D%d' % (4 + i)].value)
        #     NVR4.append(nvr4['D%d' % (4 + i)].value)
        #     i += 1

        # print("NVR1:", NVR1)
        # print("NVR2:", NVR2)
        # print("NVR3:", NVR3)
        # print("NVR4:", NVR4)
        # crcAccum = 0xFFFFFFFF
        # crcAccum = Crc32(crcAccum, NVR1, 0x80)
        # crcAccum = Crc32(crcAccum, NVR2, 0x80)
        # crcAccum = Crc32(crcAccum, NVR3, 0x80)
        # crcAccum = Crc32(crcAccum, NVR4, 0x80)
        # #print('crcAccum 0x%08x.\n' % crcAccum)
        # crcBuf = []
        # crcBuf.append(crcAccum & 0xFF)
        # crcBuf.append((crcAccum >> 8) & 0xFF)
        # crcBuf.append((crcAccum >> 16) & 0xFF)
        # crcBuf.append((crcAccum >> 24) & 0xFF)
        # print("CRC:", crcBuf)
        # if SERIAL_ON:
        #     NVR1_2_TABLE_START_ADDR = 0x307000
        #     NVR3_4_TABLE_START_ADDR = 0x307100
        #     CRC_START_ADDR = 0x307200

        #     # flash.task_suspend()#avoid flash resource conflict
        #     startSector = int(NVR1_2_TABLE_START_ADDR / Flash.SECTOR_SIZE)
        #     print("startSector:", startSector)
        #     s = 0
        #     # while s < 2:
        #     flash.erase_sector(startSector + s)
        #     print("erased secotr %d\r\n" % (startSector + s))
        #     # s += 1
        #     flash.program(NVR1_2_TABLE_START_ADDR, bytearray(NVR1 + NVR2))
        #     print("programed page1 at flash address: ", NVR1_2_TABLE_START_ADDR)
        #     flash.program(NVR3_4_TABLE_START_ADDR, bytearray(NVR3 + NVR4))
        #     print("programed page2 at flash address: ", NVR3_4_TABLE_START_ADDR)
        #     flash.program(CRC_START_ADDR, bytearray(crcBuf))
        #     print("programed crc at flash address:", CRC_START_ADDR)
        #     flash.nvr_crccal_flgaset()
        #     # flash.task_resume()

    if file_type == 'dwld_mfw':
        print('dwld_mfw.............................>>>')
        print(dlfilespath)
        # ../flash_image_normal_v0_6_3_0_N_candidate.bin
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-mfw.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch: download module firmware binary ...')
        # python upgrade-fw.py -b ../../Release/v270/chameleon-merged-fw-v270.bin -p COM19
        os.system("upgrade-fw-mfw.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')
 
    if file_type == 'itla_firmware':
        print('itla_firmware.............................>>>')
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-itla.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch: download itla firmware binary ...')
        # python upgrade-fw.py --itla ../../Release/itla_fw/ECL_nITLA_V10.03-2.ray -p COM3
        os.system("upgrade-fw-itla.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')


    if file_type == 'dsp_firmware':
        print('dsp_firmware.............................>>>')
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-dsp.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch: download dsp firmware binary ...')
        # python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_14_2_0_N.bin -p COM3
        os.system("upgrade-fw-dsp.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')

    if file_type == 'dsp_firmware_a':
        print('dsp_firmware_a.............................>>>')
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-dsp-a.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch: download dsp firmware binary ...')
        # python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_S.bin --dspimg A -p COM3
        os.system("upgrade-fw-dsp-a.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')


    if file_type == 'dsp_firmware_b':
        print('dsp_firmware_b.............................>>>')
        print(dlfilespath)
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
        print("upgrade-fw-dsp-b.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch: download dsp firmware binary ...')
        # python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_S.bin --dspimg A -p COM3
        os.system("upgrade-fw-dsp-b.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('batchend ...')


    if file_type == 'dwld':
        print('dwld.............................>>>')
        print(dlfilespath)

        # ../flash_image_normal_v0_6_3_0_N_candidate.bin
        dlfilespath_1 = dlfilespath[3:]
        print(dlfilespath_1)
 
        # get dsp version from dsp filename ----------------------------
        try:
            # canopus_image_normal_v1_4_0_0_N.bin, deneb_image_normal_v1_4_0_0_N.bin
            # v = dlfilespath_1.lower().replace('flash_image_normal_v', '').replace('_n.bin', '').split('_')
            v = dlfilespath_1.lower().split('normal_v')[1].split('_n.')[0].split('_')
            ver = ''
            for i in v:
                v_tmp = '{:02X}'.format(int(i))
                ver = ver + v_tmp

            # dsp_version = int('0x' + ver, 16)
            dsp_version = '0x' + ver
            print(dsp_version)
        except:
            # flash_image_normal_v0_14_9_0_N.BIN
            print('DSP filename is invalid!')
            print('Please rename like this: flash_image_normal_v<xx_xx_xx_xx>_N.bin')
            print('Please try to download dsp file and move data again.')
            return "Failed"

        print("dsp_merge_tohost.bat" + " " + dlfilespath_1 + " " + SER_PORT)
        print('call batch dsp merge and download to host ...')
        
        print("dsp_version: ", dsp_version)
        os.system("dsp_merge_tohost.bat" + " " + dlfilespath_1 + " " + SER_PORT + " " + dsp_version)
        # python dsp_move.py --merge ../../Release/flash_image_normal_v0_10_0_0_N.bin -p COM19
        # print(os.system("pwd"))
        # os.system("cd ../../Python/utilities")
        # print(os.system("pwd"))
        # os.system("python dsp_move.py --merge ../../Webview/" + dlfilespath_1 + " -p " + SER_PORT)

        print('batchend ...')

        # print(dwld_start_address)
        # # here add preprocess ...
        # print('#'*50)
        # print('Cal CRC ...')
        # print('#'*50)

        # if os.path.exists('bin_merge_dsp.bin'):
        #     os.system("del bin_merge_dsp.bin")

        # # dsp_file = 'Canpus_flash_image_normal_v0_1_0_0_N.bin'
        # # dsp_file = bin_file = sys.argv[1]
        # dsp_file = bin_file = dlfilespath
        # print('Origin File Name: %s' % dsp_file)

        # # finally dsp bin file
        # addition_dsp_file = dsp_file.split('.')[0] + "_tmp1.bin"
        # addition_dsp_file_tmp1 = open(addition_dsp_file, 'ab')

        # with open(dsp_file, 'rb') as dsp1:
        #     dsp_bin = dsp1.read()

        # dsp_file_len = len(dsp_bin)
        # print('Origin File Len: %d' % dsp_file_len)

        # leftspace = dsp_file_len % 256

        # if leftspace == 0:
        #     addition = 0
        # else:
        #     addition = 256 - leftspace

        # print('Additon Len: ' + str(addition))

        # addition_dsp_file_tmp1.write(dsp_bin)

        # if addition != 0:
        #     print('Add Addition ...')
        #     print(addition)
        #     f_str = '{:0' + str(addition * 2) + 'X}'
        #     dsp_file_len_4 = ''.join(f_str.format( 0 ))
        #     addition_dsp_file_tmp1.write(bytearray.fromhex(dsp_file_len_4))

        # addition_dsp_file_tmp1.close()

        # # print(addition_dsp_file)
        # # crc_val = calCrc.main(addition_dsp_file)
        # crc_val = main(addition_dsp_file)
        # # print(hex(crc_val)[2:])

        # print('#'*50)
        # print('Merge Files ...')
        # print('#'*50)
        # # finally dsp bin file
        # bin_merge_dsp = open('bin_merge_dsp.bin', 'ab')

        # # part #1
        # dsp_file_len_1 = addition + dsp_file_len

        # dsp_bin_file_totallen = ''.join('{:08X}'.format( dsp_file_len_1 ))
        # print('File Len(hex):' + str(dsp_bin_file_totallen) + ', ' + str(int( ('0x'+str(dsp_bin_file_totallen)), 16)) )

        # dsp_bin_file_crc = ''.join('{:08X}'.format( crc_val ))
        # print('File CRC(hex):' + str(dsp_bin_file_crc))

        # # hex(i)[2::].decode('hex')[::-1].encode('hex')
        # dsp_bin_file_head = ''.join('{:0496X}'.format( 0 ))

        # bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_totallen))
        # bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_crc))
        # bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_head))
        # bin_merge_dsp.write(dsp_bin)

        # if addition != 0:
        #     print('add addition ...')
        #     f_str = '{:0' + str(addition * 2) + 'X}'
        #     dsp_file_len_4 = ''.join(f_str.format( 0 ))
        #     bin_merge_dsp.write(bytearray.fromhex(dsp_file_len_4))

        # bin_merge_dsp.close()

        # # clean tmp files
        # os.system("del *_tmp*.bin")

        # print('#'*50)
        # print('FINALLY FILE: bin_merge_dsp.bin')
        # print('#'*50)

        # dlfilespath = 'bin_merge_dsp.bin'

        # file_len = os.path.getsize(dlfilespath)

        # # step1, erasing sector and set download flag
        # # *DWLD -h/s/v/c [addr] [len]
        # buffer_string = ''
        # ser = serial.Serial(SER_PORT, 9600, timeout=1, writeTimeout=0)

        # dl_flag = True
        # for i in range(0, 25):
        #     addr = 65536 + i * 65536
        #     print("erasing addr: " + hex(addr))
        #     tx1 = ("*S25FL -e " + str(addr) + " \r\n").encode()
        #     ser.write(tx1)
        #     time.sleep(0.5)
        #     line1 = ser.readline(100)
        #     line1 = ser.readline(100)
        #     if '$0000' in str(line1):
        #         pass
        #     else:
        #         dl_flag = False
        #         break

        # if dl_flag:
        #     tx1 = ("*DWLD -s " + str(dwld_start_address) +
        #            " " + str(file_len) + " \r\n").encode()
        #     ser.write(tx1)
        #     time.sleep(0.5)
        #     buffer_string = ''
        #     line1 = ser.readline(100)
        #     line2 = ser.readline(100)
        #     line3 = ser.readline(100)
        #     print(line3)

        #     if '$0000' in str(line2):
        #         print('start sending ...')
        #         # print(buffer_string)
        #         # step2, send data to host board and write data to flash
        #         f = open(dlfilespath, 'rb')
        #         epoch = time.time()

        #         block = 0
        #         end_addr = int(dwld_start_address, 16)
        #         print('==================')
        #         print(end_addr)

        #         while True:
        #             chunk = f.read(256)
        #             # print(chunk)
        #             # print('-----------------------------------------------------------')
        #             if not chunk:
        #                 break

        #             # send data use cmd word (via comm)
        #             ser.write(chunk)
        #             block += 1
        #             end_addr += len(chunk)
        #             time.sleep(0.07)

        #             try:
        #                 while True:
        #                     line4 = ser.read(1)
        #                     if b'' != line4:
        #                         break
        #                     time.sleep(0.1)

        #                 # print(line4)
        #                 # if 'U' in str(line4):
        #                 if b'U' == line4:
        #                     status = 'OK'
        #                 else:
        #                     print('not ok, pass ...')
        #                     status = "FAILED"
        #                     # break
        #             except:
        #                 status = "FAILED#1"
        #                 print('read skip ...')

        #             print("block: #" + str(block) + "\tdownloading: " + str(len(chunk))
        #                   + "\tstart addr: " + str(dwld_start_address)
        #                   + "\tend addr: " + str(end_addr + len(chunk))
        #                   + "\tstatus: " + status)

        #             # break

        #         print('dsp download time: {:.3f} s'.format(
        #             time.time() - epoch))
        #         print("send complete\r\n")
        #         f.close()
        #         ser.close()
        #     else:
        #         print('download command failed')
        #         ser.close()

        # else:
        #     print('DWLD NOT OK...')


    #end of dwld ..................................................

    print("Send complete\r\n")
    return ('Download completely. ')

    # return("OK! " + file_type + str(len(bin)))
    # return "Temporarily not supported ..."


# def set_package(binfilepath):
#     # with open('../'+binfilepath, 'rb') as f:
#     # 	bin = f.read()
#     # return("OK! " + str(len(bin)))
#     return(binfilepath)


def getFileCRC(_path):
    try:
        blocksize = 1024 * 64
        f = open(_path, "rb")
        str = f.read(blocksize)
        crc = 0

        while(len(str) != 0):
            crc = binascii.crc32(str, crc)
            str = f.read(blocksize)
        f.close()
    except:
        print('get file crc error!')

    return crc
    # print(crc)


def merge_files(up_files, prod_type, prod_version):
    filename = ''
    # create filename & crc
    if 'FW' in up_files.split(','):
        filename = filename + '-' + 'FW'
        crc_fw = getFileCRC('../' + 'FW')

    if 'FPGA' in up_files.split(','):
        filename = filename + '-' + 'FPGA'
        crc_fpga = getFileCRC('../' + 'FPGA')

    if 'DSP' in up_files.split(','):
        filename = filename + '-' + 'DSP'
        crc_dsp = getFileCRC('../' + 'DSP')

    filename = 'CFP-DCO' + filename + '.bin'
    f0 = open("../php/" + filename, 'wb')

    for i in ['NEO', prod_type, prod_version]:
        f0.write(i.encode(encoding="utf-8"))

    # add file type and lenth
    if 'FW' in up_files.split(','):
        f0.write(bytes([1]))
    else:
        f0.write(bytes([0]))

    if 'FPGA' in up_files.split(','):
        f0.write(bytes([1]))
    else:
        f0.write(bytes([0]))

    if 'DSP' in up_files.split(','):
        f0.write(bytes([1]))
    else:
        f0.write(bytes([0]))

    # merge files
    if 'FW' in up_files.split(','):
        f0.write((open('../' + 'FW', 'rb')).read())

    if 'FPGA' in up_files.split(','):
        f0.write((open('../' + 'FPGA', 'rb')).read())

    if 'DSP' in up_files.split(','):
        f0.write((open('../' + 'DSP', 'rb')).read())

    f0.close()
    return filename + "&nbsp;&nbsp;&nbsp;&nbsp;<a href='" + filename + "'>Get it!</a>"

    # filename = 'CFP-DCO'
    # for fname in up_files.split(' '):
    #     filename = filename + '-' + fname.split('.')[0]

    # Merge files

    # filename = filename + '.bin'
    # f0 = open('../' + filename, 'wb')

    # for fname in up_files.split(' '):
    #     #filename = filename + '-' + fname.split['.'][0]
    #     f0.write((open('../'+fname, 'rb')).read())

    # f0.close()
    # return(filename + " created!&nbsp;&nbsp;" + "<a href='../" + filename + "'>Get bin-file</a>")

# ref dsp.move.py ------------------------------------------------------------


def only_move_data():
    print('only_move_data.............................')
    print('call batch dsp move data to module ...')

    os.system("dsp_move.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"
    # broker = Broker()
    # broker.port = SER_PORT
    # flash = Flash(broker)

    # START_SECTOR = 0
    # PROGRAM_FRAME_SIZE = 256 * 7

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

    # epoch = time.time()
    # for s in range(sector_count):
    #     sys.stdout.write('Erasing sector {}...'.format(s + START_SECTOR))
    #     sys.stdout.flush()
    #     flash.erase_sector(s + START_SECTOR)
    #     sys.stdout.write('done.\n')
    # print('Erase Time: {:.3f} s'.format(time.time() - epoch))

    # epoch = time.time()
    # address = 0x10000 # Host board store DSP area start
    # mcu_f_addr = START_SECTOR * Flash.SECTOR_SIZE
    # remaining = size + 0x100
    # while remaining:
    #     count = PROGRAM_FRAME_SIZE
    #     if remaining < PROGRAM_FRAME_SIZE:
    #         count = remaining

    #     while not broker.ddb_idle():
    #         pass

    #     if broker.dcpy(address, 0x9c04, count) == 0:
    #         print('dcpy failed.....')
    #         return "error"
    #         sys.exit(0)
            
    #     flash.program_from_host(mcu_f_addr, count)                        

    #     while broker.ddb_cip():
    #         pass

    #     flash.program_from_host(mcu_f_addr, count)                        
    #     F = 'Programming Address: {:#010X} Count: {}, dst = {:#010X}'
    #     print(F.format(address, count, mcu_f_addr))
    #     address += count
    #     mcu_f_addr += count
    #     remaining -= count
    #     #time.sleep(0.02)

    # print('Programming Time: {:.3f} s'.format(time.time() - epoch))
    # flash.check_dsp_crc()
    # return "ok"


def btn_eventlog_show(num):
    print("btn_eventlog_show...")
    print(num)
    if num.upper() == "ALL":
        print('call batch: btn_eventlog_show.............................')
        os.system("eventlog_show.bat" + " " + "nofile" + " " + SER_PORT)
        return "ok"
    else:
        # eventlog_num = int(num)
        print('call batch: btn_eventlog_show: ' + str(num) + '.............................')
        os.system("eventlog_show_num.bat" + " " + "nofile" + " " + SER_PORT + " " + num)
        return "ok"


def btn_eventlog_erase():
    print('call batch: btn_eventlog_erase.............................')
    os.system("eventlog_erase.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"


def btn_level_set(level):
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    el = EventLog(b)
    el.level = int(level)

def btn_level_get():
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    el = EventLog(b)
    return el.level


def btn_enable_set(enable):
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    el = EventLog(b)
    el.enable = int(enable)

def btn_enable_get():
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    el = EventLog(b)
    return el.enable


def clear_config():
    print('call batch: clear_config.............................')
    os.system("upgrade-fw-clearcfg.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"

def btn_activate():
    print('call batch: btn_activate.............................')
    os.system("upgrade-fw-activate.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"

def btn_activatex():
    print('call batch: btn_activatex.............................')
    os.system("upgrade-fw-activatex.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"

def btn_copy():
    print('call batch: btn_copy.............................')
    os.system("upgrade-fw-copy.bat" + " " + "nofile" + " " + SER_PORT)
    return "ok"

def btn_export_module_config_file(mod_sn):
    print('call batch: btn_export_module_config_file.............................')
    print(mod_sn)
    os.system("upgrade-fw-exportcfg.bat" + " " + "nofile" + " " + SER_PORT + " " + mod_sn )
    return "ok"

def btn_module_sn():
    print('call batch: btn_module_sn.............................')
    # get module sn
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    try:
        module_sn_str = ''
        for reg in range(0x8044, 0x8044 + 16):
            ret = b.mdio_read(reg)
            module_sn_str = module_sn_str + chr(ret)
        return module_sn_str
    except:
        return "error"


def btn_export_nvr_file():
    print('btn_export_nvr_file.............................')
    dt = datetime.datetime.now()
    dt_str = dt.strftime("%Y-%m-%d-%H-%M-%S")
    # do some thing ...
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    nvr = NVR(b)
    return nvr.export()

    # module_sn_str = ''
    # for reg in range(0x8044, 0x8044 + 16):
    #     ret = b.mdio_read(reg)
    #     module_sn_str = module_sn_str + chr(ret)
    # # print(module_sn_str)

    # wb = load_workbook('NVR-chameleon-template.xlsx')
    # print(wb.sheetnames)

    # # sheet1~6
    # for sheet in (0,1,2,3,4,5):
    #     print('##'*10 + "SHEET-" + str(sheet +1) + "##"*10)
    #     line = 0 
    #     for row in wb.worksheets[sheet].rows:
    #         line = line + 1
    #         if line > 3 and row[0].value != None:
    #             # print(row[0].value, '--->', row[2].value)
    #             # row[2].value = 'CE'
    #             row[2].value = hex(b.mdio_read( int('0x' + str(row[0].value), 16) ) )[2:].upper()
    #             print(row[0].value, '--->', row[2].value)

    # # filename1 = str(module_sn_str).strip() + '-NVR-' + dt_str + '.xlsx'
    # file_dir = "../../Release/NVR/"
    # if not (os.path.exists(file_dir)):
    #     os.makedirs(file_dir)
    # filename1 = os.path.join(file_dir,str(module_sn_str).strip() + '-NVR-' + dt_str + '.xlsx')
    # wb.save(filename = filename1)

    # print("win32com.client.Dispatch ....")
    # print(filename1)
    # # because openpyxl does not evalute the formula, so just use MS EXCEL to calculate the formula(open and save)
    # # https://groups.google.com/forum/#!topic/openpyxl-users/TWbBZjLj8Q0
    # import win32com.client
    # import pythoncom
    # pythoncom.CoInitialize()
    # xlApp = win32com.client.Dispatch('Excel.Application')
    # # xlBook = xlApp.Workbooks.Open(r'C:\hbhe\project\zte\Python\xxx.xlsx', ReadOnly = False)
    # xlBook = xlApp.Workbooks.Open(os.path.abspath(filename1), ReadOnly = False)
    # xlBook.Save()
    # xlApp.quit()

    # print("win32com.client.Dispatch end...")
    # return filename1
    # # return '\\CFP2-DCO-chameleon\\Webview\\python\\' + filename1


def verify_data():
    broker = Broker()
    broker.port = SER_PORT
    flash = Flash(broker)

    START_SECTOR = 0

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
    return "ok"

#test
#b = Broker()
#b.port = SER_PORT
#b.baudrate = SER_BAUDRATE
#set_dlfiles('config_table', '../new-xxx.xlsx', 'quick', 0x600000)
#sys.exit(0)


