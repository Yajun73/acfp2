import sys
sys.path.append(r'..\..')
import serial
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.dpin import DPin
import time

import math
import struct
import binascii
import pandas as pd

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")
#SER_BAUDRATE = cf.getint("device", "baudrate")

b = Broker()
b.port = SER_PORT
#b.baudrate = SER_BAUDRATE


def get_reg(reg):
    reg1 = int(reg, 16)
    reg_all_dict = {}
    ret = '{:016b}'.format(b.mdio_read(reg1))
    for item in range(0, 16):
        reg_all_dict.update({item: ret[::-1][item]})

    print(str(reg_all_dict))
    return (reg_all_dict)


def get_reg_bitval(reg, pos):
    reg1 = int(reg, 16)
    ret = '{:016b}'.format(b.mdio_read(reg1))
    ret2 = ret[::-1]
    return (int(ret2[pos]))


def set_reg(reg, idx, val):
    reg1 = int(reg, 16)
    ret = '{:016b}'.format(b.mdio_read(reg1))
    # create data
    list1 = list(ret[::-1])
    list1[int(idx)] = val
    str1 = ''.join(list1)
    str2 = str1[::-1]
    b.mdio_write(reg1, int(str2, 2))
    return "set_reg ok"


def get_regmap(reg):
    reg1 = int(reg)
    reg_str = ''
    for a in range(0, 16):
        ret = b.mdio_read(reg1 + int(a))
        reg_str = reg_str + str(ret) + ','

    return reg_str


def get_regval(reg_val):
    reg_val1 = int(reg_val, 16)
    ret = '{:016b}'.format(reg_val1)
    return ret[::-1]


# def checksum_all_and_tag(p1, p2, p3, p4):
#       #p1 = '0x8000,0x807E,0x807F,checksum_s1';
#       ret_all_dict = {}
#       #p1---------------------------------------------------------------
#       p1 = p1.split(",")
#       p1_reg_sum = 0
#       for p1_addr in range( int(p1[0], 16), int(p1[1], 16) + 1  ):
#             p1_reg_val = b.mdio_read(p1_addr)
#             p1_reg_sum += p1_reg_val
#             time.sleep(0.01)

#       p1_tmp = '{:016b}'.format(p1_reg_sum)
#       p1_low_8_bit = int( p1_tmp[ len(p1_tmp)-8 : len(p1_tmp) ],  2)
#       p1_checksum_val = b.mdio_read( int(p1[2], 16) )
#       #compare
#       if p1_low_8_bit == p1_checksum_val:
#             ret_all_dict.update({p1[0]: 'CHECKSUM_OK'})
#       else:
#             ret_all_dict.update({p1[0]: 'CHECKSUM_NOT_OK'})

#       #p2---------------------------------------------------------------
#       p2 = p2.split(",")
#       p2_reg_sum = 0
#       for p2_addr in range( int(p2[0], 16), int(p2[1], 16) + 1 ):
#             p2_reg_val = b.mdio_read(p2_addr)
#             p2_reg_sum += p2_reg_val
#             time.sleep(0.01)

#       p2_tmp = '{:016b}'.format(p2_reg_sum)
#       p2_low_8_bit = int( p2_tmp[ len(p2_tmp)-8 : len(p2_tmp) ],  2)

#       p2_checksum_val = b.mdio_read( int(p2[2], 16) )
#       #compare
#       if p2_low_8_bit == p2_checksum_val:
#             ret_all_dict.update({p2[0]: 'CHECKSUM_OK'})
#             ret_all_dict.update({'0x80C8': 'CHECKSUM_OK'})
#       else:
#             ret_all_dict.update({p2[0]: 'CHECKSUM_NOT_OK'})
#             ret_all_dict.update({'0x80C8': 'CHECKSUM_NOT_OK'})

#       #p3---------------------------------------------------------------
#       p3 = p3.split(",")
#       p3_reg_sum = 0
#       for p3_addr in range( int(p3[0], 16), int(p3[1], 16) + 1 ):
#             p3_reg_val = b.mdio_read(p3_addr)
#             p3_reg_sum += p3_reg_val
#             time.sleep(0.01)

#       p3_tmp = '{:016b}'.format(p3_reg_sum)
#       p3_low_8_bit = int( p3_tmp[ len(p3_tmp)-8 : len(p3_tmp) ],  2)

#       p3_checksum_val = b.mdio_read( int(p3[2], 16) )
#       #compare
#       if p3_low_8_bit == p3_checksum_val:
#             ret_all_dict.update({p3[0]: 'CHECKSUM_OK'})
#       else:
#             ret_all_dict.update({p3[0]: 'CHECKSUM_NOT_OK'})

#       #p4---------------------------------------------------------------
#       p4 = p4.split(",")
#       p4_reg_sum = 0
#       for p4_addr in range( int(p4[0], 16), int(p4[1], 16) + 1 ):
#             p4_reg_val = b.mdio_read(p4_addr)
#             p4_reg_sum += p4_reg_val
#             time.sleep(0.01)

#       p4_tmp = '{:016b}'.format(p4_reg_sum)
#       p4_low_8_bit = int( p4_tmp[ len(p4_tmp)-8 : len(p4_tmp) ],  2)

#       p4_checksum_val = b.mdio_read( int(p4[2], 16) )
#       #compare
#       if p4_low_8_bit == p4_checksum_val:
#             ret_all_dict.update({p4[0]: 'CHECKSUM_OK'})
#       else:
#             ret_all_dict.update({p4[0]: 'CHECKSUM_NOT_OK'})

#       #return p1_ret
#       #print(str(ret_all_dict))
#       return(ret_all_dict)


def get_regval_one(reg_addr):
    reg_addr1 = int(reg_addr, 16)
    # ret = b.mdio_read(reg_addr1)
    ret = '{:016b}'.format(b.mdio_read(reg_addr1))
    # return ret
    return ret[::-1]  #revers


def set_regval_one(reg_addr, reg_val):
    b.mdio_write(int(reg_addr, 16), int(str(reg_val), 2))
    return "set_reg ok"


def set_dlfiles(dlfilespath):
    # with open(dlfilespath, 'rb') as f:
    #     bin = f.read()
    list_all = {}

    pdata1 = pd.read_excel(dlfilespath, sheet_name="Sheet1", usecols=[0, 3])
    pdata1 = pdata1.dropna(how='any')
    list1 = []
    for index, row in pdata1.iterrows():
        #print(row[0])
        # list1.append(row[1])
        list_all.update({row[0]: row[1]})

    pdata2 = pd.read_excel(dlfilespath, sheet_name="Sheet2", usecols=[0, 3])
    pdata2 = pdata2.dropna(how='any')
    list2 = []
    for index, row in pdata2.iterrows():
        #print(row[0])
        # list2.append(row[1])
        list_all.update({row[0]: row[1]})

    pdata3 = pd.read_excel(dlfilespath, sheet_name="Sheet3", usecols=[0, 3])
    pdata3 = pdata3.dropna(how='any')
    list3 = []
    for index, row in pdata3.iterrows():
        #print(row[0])
        # list3.append(row[1])
        list_all.update({row[0]: row[1]})

    pdata4 = pd.read_excel(dlfilespath, sheet_name="Sheet4", usecols=[0, 3])
    pdata4 = pdata4.dropna(how='any')
    list4 = []
    for index, row in pdata4.iterrows():
        #print(row[0])
        # list4.append(row[1])
        list_all.update({row[0]: row[1]})

    # list_all.append(list1)
    # list_all.append(list2)
    # list_all.append(list3)
    # list_all.append(list4)
    # return str(list_all)
    # return "filesize: " + str(len(bin)) + " filepath: " + dlfilespath

    return (list_all)

    # gpio_all_dict = {}
    # for item in gpio_all:
    #       dio = DPin(b, item)
    #       gpio_all_dict.update({item: dio.state})

    # print(str(gpio_all_dict))
    # return(gpio_all_dict)


# def checksum_all_and_tag_cmd():
#       #p1 = '0x8000,0x807E,0x807F,checksum_s1';
#       p1 = '0x8000,0x807E,0x807F'
#       p2 = '0x8080,0x80FE,0x80FF'
#       p3 = '0x8100,0x817F,0x8180'
#       p4 = '0x8180,0x81FE,0x81FF'
#       ret_all_dict = {}
#       #p1---------------------------------------------------------------
#       p1 = p1.split(",")
#       p1_reg_sum = 0
#       for p1_addr in range( int(p1[0], 16), int(p1[1], 16) + 1  ):
#             p1_reg_val = b.mdio_read(p1_addr)
#             p1_reg_sum += p1_reg_val
#             time.sleep(0.01)

#       p1_tmp = '{:016b}'.format(p1_reg_sum)
#       p1_low_8_bit = int( p1_tmp[ len(p1_tmp)-8 : len(p1_tmp) ],  2)
#       p1_checksum_val = b.mdio_read( int(p1[2], 16) )
#       #compare
#       ret_all_dict.update({"a_"+str(p1_low_8_bit): p1_checksum_val})
#       # if p1_low_8_bit == p1_checksum_val:
#       #       ret_all_dict.update({p1[0]: 'CHECKSUM_OK'})
#       # else:
#       #       ret_all_dict.update({p1[0]: 'CHECKSUM_NOT_OK'})

#       #p2---------------------------------------------------------------
#       p2 = p2.split(",")
#       p2_reg_sum = 0
#       for p2_addr in range( int(p2[0], 16), int(p2[1], 16) + 1 ):
#             p2_reg_val = b.mdio_read(p2_addr)
#             p2_reg_sum += p2_reg_val
#             time.sleep(0.01)

#       p2_tmp = '{:016b}'.format(p2_reg_sum)
#       p2_low_8_bit = int( p2_tmp[ len(p2_tmp)-8 : len(p2_tmp) ],  2)

#       p2_checksum_val = b.mdio_read( int(p2[2], 16) )
#       #compare
#       ret_all_dict.update({'b_'+str(p2_low_8_bit): p2_checksum_val})
#       # if p2_low_8_bit == p2_checksum_val:
#       #       ret_all_dict.update({p2[0]: 'CHECKSUM_OK'})
#       #       ret_all_dict.update({'0x80C8': 'CHECKSUM_OK'})
#       # else:
#       #       ret_all_dict.update({p2[0]: 'CHECKSUM_NOT_OK'})
#       #       ret_all_dict.update({'0x80C8': 'CHECKSUM_NOT_OK'})

#       #p3---------------------------------------------------------------
#       p3 = p3.split(",")
#       p3_reg_sum = 0
#       for p3_addr in range( int(p3[0], 16), int(p3[1], 16) + 1 ):
#             p3_reg_val = b.mdio_read(p3_addr)
#             p3_reg_sum += p3_reg_val
#             time.sleep(0.01)

#       p3_tmp = '{:016b}'.format(p3_reg_sum)
#       p3_low_8_bit = int( p3_tmp[ len(p3_tmp)-8 : len(p3_tmp) ],  2)

#       p3_checksum_val = b.mdio_read( int(p3[2], 16) )
#       #compare
#       ret_all_dict.update({'c_'+str(p3_low_8_bit): p3_checksum_val})
#       # if p3_low_8_bit == p3_checksum_val:
#       #       ret_all_dict.update({p3[0]: 'CHECKSUM_OK'})
#       # else:
#       #       ret_all_dict.update({p3[0]: 'CHECKSUM_NOT_OK'})

#       #p4---------------------------------------------------------------
#       p4 = p4.split(",")
#       p4_reg_sum = 0
#       for p4_addr in range( int(p4[0], 16), int(p4[1], 16) + 1 ):
#             p4_reg_val = b.mdio_read(p4_addr)
#             p4_reg_sum += p4_reg_val
#             time.sleep(0.01)

#       p4_tmp = '{:016b}'.format(p4_reg_sum)
#       p4_low_8_bit = int( p4_tmp[ len(p4_tmp)-8 : len(p4_tmp) ],  2)

#       p4_checksum_val = b.mdio_read( int(p4[2], 16) )
#       #compare
#       ret_all_dict.update({'d_'+str(p4_low_8_bit): p4_checksum_val})
#       # if p4_low_8_bit == p4_checksum_val:
#       #       ret_all_dict.update({p4[0]: 'CHECKSUM_OK'})
#       # else:
#       #       ret_all_dict.update({p4[0]: 'CHECKSUM_NOT_OK'})

#       #return p1_ret
#       print(str(ret_all_dict))
#       #return(ret_all_dict)

# if __name__ == "__main__":
#       print("reg.py...")
#       checksum_all_and_tag_cmd()


def get_flash(reg):
    reg_str = ''
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print ('MYMSG-->>>' + str(e))
        return("connect_error1")
    # *s25fl -r 0x10000 16
    tx1 = ("*s25fl "+ "-r " + reg + " 16\r\n").encode()
    ser.write(tx1)

    time.sleep(0.01)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
        if str(ser.read(ser.inWaiting())) == 'b\'\'':
                break

    ser.close()
    s1 = str(buffer_string)
    s2 = s1.split(">")
    s3 = s2[1].split('\\')
    buffer_string = s3[0]
    #return str(int(buffer_string, 16)) + ' mA'
    print(buffer_string)
    # return str(buffer_string)
    # 00183000DCE667FF0000000000000000
    reg_str = "0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{},0x{}".format(
        buffer_string[0:2],buffer_string[2:4],buffer_string[4:6],buffer_string[6:8],
        buffer_string[8:10],buffer_string[10:12],buffer_string[12:14],buffer_string[14:16],
        buffer_string[16:18],buffer_string[18:20],buffer_string[20:22],buffer_string[22:24],
        buffer_string[24:26],buffer_string[26:28],buffer_string[28:30],buffer_string[30:32])
    return reg_str


