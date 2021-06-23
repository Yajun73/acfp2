import sys
sys.path.append("..")
from chameleon.flash import Flash
import serial
import struct
import time
import os
import serial.tools.list_ports
import binascii
import struct 


COMPORT = 'COM33'
dwld_start_address = '0x1B0000'
# dlfilespath = 'dsp_m400_flash_image_normal_v0_1_0_0_N.bin'
args = len(sys.argv)

if args == 2:
    action = 'download'
elif args == 3:
    action = 'verify'
else:
    print('usage: python fw_dl_to_host.py [FW_BIN_FILE] <-v>')
    sys.exit(0)


if action == 'download':
    dlfilespath = sys.argv[1]
    # dlfilespath = 'test.bin'
    # dlfilespath = 'test_bin_file.bin'
    # dlfilespath = 'HEATER_MAPPING_20140210.bin'

    print('dwld.............................')
    print(dwld_start_address)
    file_len = os.path.getsize(dlfilespath)

    # step1, erasing sector and set download flag
    # *DWLD -h/s/v/c [addr] [len]
    buffer_string = ''
    ser = serial.Serial(COMPORT, 9600, timeout=1, writeTimeout=0 )

    dl_flag = True
    for i in range(0, 4):
        addr = 65536 * 27 + i * 65536
        print("erasing addr: " + hex(addr))
        tx1 = ("*S25FL -e " + str(addr) + " \r\n").encode()
        ser.write(tx1)
        time.sleep(0.5)
        line1 = ser.readline(100)
        line1 = ser.readline(100)
        if '$0000' in str(line1):
            pass
        else:
            dl_flag = False
            break


    if dl_flag:
        tx1 = ("*DWLD -s " + str(dwld_start_address) + " " + str(file_len) + " \r\n").encode()
        ser.write(tx1)
        time.sleep(0.5)
        buffer_string = ''
        line1 = ser.readline(100)
        line2 = ser.readline(100)
        line3 = ser.readline(100)
        print(line3)

        if '$0000' in str(line2):
            print('start sending ...')
            # print(buffer_string)
            # step2, send data to host board and write data to flash
            f = open(dlfilespath, 'rb')
            epoch = time.time()

            block = 0
            end_addr = int(dwld_start_address,16)
            print('==================')
            print(end_addr)


            while True:
                chunk = f.read(256)
                # print(chunk)
                # print('-----------------------------------------------------------')
                if not chunk:
                    break

                # send data use cmd word (via comm)
                ser.write(chunk)
                block += 1
                end_addr += len(chunk)
                time.sleep(0.07)

                try:
                    while True:
                        line4 = ser.read(1)
                        if b'' != line4:
                            break
                        time.sleep(0.1)
                    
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
                    
                print("block: #" +  str(block) + "\tdownloading: " + str(len(chunk)) 
                    + "\tstart addr: " + str(dwld_start_address)
                    + "\tend addr: " + str(end_addr + len(chunk)) 
                    + "\tstatus: " + status )

                # break

            print('dsp download time: {:.3f} s'.format(time.time() - epoch))
            print("send complete\r\n")
            f.close( )
            ser.close()
        else:
            print('download command failed')
            ser.close()

    else:
        print('DWLD NOT OK...')
elif action == 'verify':
    print('start verify ...')
    line = ''
    dlfilespath = sys.argv[1]
    file_len = os.path.getsize(dlfilespath)

    # step1, erasing sector and set download flag
    # *DWLD -h/s/v/c [addr] [len]
    buffer_string = ''
    ser = serial.Serial(COMPORT, 9600, timeout=1, writeTimeout=0 )
    tx1 = ("*s25fl -r " + str(0x1b0000 + Flash.MAX_MAIN_CODE_SIZE -4) + " 4 \r\n").encode()
    ser.write(tx1)
    ser.readline()
    rx = ser.readline()
    print(rx)
    tmp_crc = int(str(rx).split('>')[1].split('\\')[0], 16)
    crc = ((tmp_crc & 0xff) << 24) | ((tmp_crc & 0xff00) << 8) | ((tmp_crc & 0xff0000) >>8) | ((tmp_crc & 0xff000000) >> 24)
    print(' main MCU crc in file = 0x%x ' % crc)
    tx1 = ("*DWLD -v " + str(0x1b0000) + " " + str(Flash.MAX_MAIN_CODE_SIZE - 4) + " \r\n").encode()
    ser.write(tx1)
    time.sleep(3)
    line = str(ser.readline())
    time.sleep(0.01)
    line = str(ser.readline())
    # print(line)
    cal_crc = int(str(line).split('>')[1].split('\\')[0], 16)
    print('cal crc = 0x%x' % cal_crc)
    if crc == cal_crc:
        print('crc check done')
    else :
        print('crc check fail')
    ser.close()
    print(" serial close")