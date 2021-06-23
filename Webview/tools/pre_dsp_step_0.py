import os
from socket import *
import time
import sys
import struct
import calCrc

print('#'*50)
print('Cal CRC ...')
print('#'*50)

if os.path.exists('bin_merge_dsp.bin'):
	os.system("del bin_merge_dsp.bin")

# dsp_file = 'Canpus_flash_image_normal_v0_1_0_0_N.bin'
dsp_file = bin_file = sys.argv[1]
print('Origin File Name: %s' % dsp_file)

# finally dsp bin file
addition_dsp_file = dsp_file.split('.')[0] + "_tmp1.bin"
addition_dsp_file_tmp1 = open(addition_dsp_file, 'ab')

with open(dsp_file, 'rb') as dsp1:
    dsp_bin = dsp1.read()

dsp_file_len = len(dsp_bin)
print('Origin File Len: %d' % dsp_file_len)

leftspace = dsp_file_len % 256

if leftspace == 0:
    addition = 0
else:
    addition = 256 - leftspace

print('Additon Len: ' + str(addition))

addition_dsp_file_tmp1.write(dsp_bin)

if addition != 0:
    print('Add Addition ...')
    dsp_file_len_4 = ''.join('{:0' + str(addition * 2) +'X}'.format( 0 ))
    addition_dsp_file_tmp1.write(bytearray.fromhex(dsp_file_len_4))

addition_dsp_file_tmp1.close()

# print(addition_dsp_file)
crc_val = calCrc.main(addition_dsp_file)
# print(hex(crc_val)[2:])

print('#'*50)
print('Merge Files ...')
print('#'*50)
# finally dsp bin file
bin_merge_dsp = open('bin_merge_dsp.bin', 'ab')

# part #1
dsp_file_len_1 = addition + dsp_file_len

dsp_bin_file_totallen = ''.join('{:04X}'.format( dsp_file_len_1 ))
print('File Len(hex):' + str(dsp_bin_file_totallen) + ', ' + str(int( ('0x'+str(dsp_bin_file_totallen)), 16)) )

dsp_bin_file_crc = ''.join('{:04X}'.format( crc_val ))
print('File CRC(hex):' + str(dsp_bin_file_crc))

# hex(i)[2::].decode('hex')[::-1].encode('hex')
dsp_bin_file_head = ''.join('{:0498X}'.format( 0 ))

bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_totallen))
bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_crc))
bin_merge_dsp.write(bytearray.fromhex(dsp_bin_file_head))
bin_merge_dsp.write(dsp_bin)

if addition != 0:
    print('add addition ...')
    dsp_file_len_4 = ''.join('{:0' + str(addition * 2) +'X}'.format( 0 ))
    bin_merge_dsp.write(bytearray.fromhex(dsp_file_len_4))

bin_merge_dsp.close()

# clean tmp files
os.system("del *_tmp*.bin")


print('#'*50)
print('FINALLY FILE: bin_merge_dsp.bin')
print('#'*50)


