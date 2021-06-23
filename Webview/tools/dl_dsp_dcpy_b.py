import sys
import serial
import struct
import time
import os
import serial.tools.list_ports
import binascii
import struct 

# dlfilespath = 'dsp_m400_flash_image_normal_v0_1_0_0_N.bin'
dlfilespath = sys.argv[1]

# dlfilespath = 'test.bin'
# dlfilespath = 'test_bin_file.bin'
# dlfilespath = 'HEATER_MAPPING_20140210.bin'

COMPORT = 'COM3'

print('dcpy.............................')
file_len = os.path.getsize(dlfilespath)

# step1, erasing sector and set download flag
# *DWLD -h/s/v/c [addr] [len]
buffer_string = ''
ser = serial.Serial(COMPORT, 9600, timeout=1, writeTimeout=0 )


tx1 = ("*DCPY -b 0x10000 0x0 " + str(file_len) + " \r\n").encode()
ser.write(tx1)
time.sleep(0.1)

buffer_string = ''
line1 = ser.readline(100)
line2 = ser.readline(100)
line3 = ser.readline(100)
print(line3)




