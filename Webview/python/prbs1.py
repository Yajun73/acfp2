from Python.chameleon.broker import Broker
from Python.chameleon.canopus import Canopus

import configparser
import serial
import sys
import struct
sys.path.append(r'..\..')

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def btn_set_904f_0():
    # mdio_write_bit(self, addr, idx, bool):
    print('btn_set_904f_0 !!!')
    b.mdio_write_bit(0x904F, 0, 1)
    return "btn_set_904f_0 ok"


#9600----------------------------------------------------------------
def btn_set_9600_0():
    # mdio_write_bit(self, addr, idx, bool):
    print('btn_set_9600_0 !!!')
    b.mdio_write_bit(0x9600, 0, 1)
    return "btn_set_9600_0 ok"


#9601----------------------------------------------------------------
def btn_set_9601_14(reg_9601_14_val):
    print('btn_set_9601_14 !!!')
    val = int(reg_9601_14_val)
    b.mdio_write_bit(0x9601, 14, val)
    return "btn_set_9601_14 ok : " + str(val)


def btn_get_9601_14():
    print('btn_get_9601_14 !!!')
    val = b.mdio_read(0x9601) >> 14 & 1
    return val


def btn_set_9601_13(reg_9601_13_val):
    print('btn_set_9601_13 !!!')
    val = int(reg_9601_13_val)
    b.mdio_write_bit(0x9601, 13, val)
    return "btn_set_9601_13 ok : " + str(val)


def btn_get_9601_13():
    print('btn_get_9601_13 !!!')
    val = b.mdio_read(0x9601) >> 13 & 1
    return val


def btn_set_9601_12_to_8(reg_9601_12_to_8_val):
    print('btn_set_9601_12_to_8 !!!')
    val = reg_9601_12_to_8_val.split('_')
    # "Channel select, 1 means select
    # [12]:RSVD
    # [11]:1:FramerD, 0:NotSelected
    # [10]:1:FramerC, 0:NotSelected
    # [9]:1:FramerB, 0:NotSelected
    # [8]:1:FramerA, 0:NotSelected"
    b.mdio_write_bit(0x9601, 11, int(val[0]))
    b.mdio_write_bit(0x9601, 10, int(val[1]))
    b.mdio_write_bit(0x9601, 9, int(val[2]))
    b.mdio_write_bit(0x9601, 8, int(val[3]))
    return "btn_set_9601_12_to_8 ok : " + str(reg_9601_12_to_8_val)


def btn_get_9601_12_to_8():
    print('btn_get_9601_12_to_8 !!!')
    val1 = b.mdio_read(0x9601) >> 11 & 1
    val2 = b.mdio_read(0x9601) >> 10 & 1
    val3 = b.mdio_read(0x9601) >> 9 & 1
    val4 = b.mdio_read(0x9601) >> 8 & 1
    print(str(val1) + '_' + str(val2) + '_' + str(val3) + '_' + str(val4))
    return str(val1) + '_' + str(val2) + '_' + str(val3) + '_' + str(val4)


def btn_set_9601_7_to_6(reg_9601_7_to_6_val):
    print('btn_set_9601_7_to_6 !!!')
    val = reg_9601_7_to_6_val.split('_')
    # "Direction (Checker)
    # [7]: 1:Egress, 0:None
    # [6]: 1:Ingress, 0:None"
    b.mdio_write_bit(0x9601, 7, int(val[0]))
    b.mdio_write_bit(0x9601, 6, int(val[1]))
    return "btn_set_9601_7_to_6 ok : " + str(reg_9601_7_to_6_val)


def btn_get_9601_7_to_6():
    print('btn_get_9601_7_to_6 !!!')
    val1 = b.mdio_read(0x9601) >> 7 & 1
    val2 = b.mdio_read(0x9601) >> 6 & 1
    print(str(val1) + '_' + str(val2))
    return str(val1) + '_' + str(val2)


def btn_set_9601_5_to_4(reg_9601_5_to_4_val):
    print('btn_set_9601_5_to_4 !!!')
    val = reg_9601_5_to_4_val.split('_')
    # "Direction (Generator)
    # [5]: 1:Egress, 0:None
    # [4]: 1:Ingress, 0:None"
    b.mdio_write_bit(0x9601, 5, int(val[0]))
    b.mdio_write_bit(0x9601, 4, int(val[1]))
    return "btn_set_9601_5_to_4 ok : " + str(reg_9601_5_to_4_val)


def btn_get_9601_5_to_4():
    print('btn_get_9601_5_to_4 !!!')
    val1 = b.mdio_read(0x9601) >> 5 & 1
    val2 = b.mdio_read(0x9601) >> 4 & 1
    print(str(val1) + '_' + str(val2))
    return str(val1) + '_' + str(val2)


def btn_set_9601_3_to_0(reg_9601_3_to_0_val):
    print('btn_set_9601_3_to_0 !!!')
    val = int(reg_9601_3_to_0_val)
    b.mdio_write_bitx(0x9601, 3, 0, val)
    return "btn_set_9601_3_to_0 ok : " + str(val)


def btn_get_9601_3_to_0():
    print('btn_get_9601_3_to_0 !!!')
    val = b.mdio_read(0x9601) >> 0 & 0b111
    return val


def btn_set_9601_all(reg_9601_val):
    print('btn_set_9601_all !!!')
    val = int(reg_9601_val)
    print(val)
    b.mdio_write(0x9601, val)
    return "btn_set_9601_all ok : " + str(val)



#9602----------------------------------------------------------------
def btn_set_9602_14(reg_9602_14_val):
    print('btn_set_9602_14 !!!')
    val = int(reg_9602_14_val)
    b.mdio_write_bit(0x9602, 14, val)
    return "btn_set_9602_14 ok : " + str(val)


def btn_get_9602_14():
    print('btn_get_9602_14 !!!')
    val = b.mdio_read(0x9602) >> 14 & 1
    return val


def btn_set_9602_12_to_8(reg_9602_12_to_8_val):
    print('btn_set_9602_12_to_8 !!!')
    val = reg_9602_12_to_8_val.split('_')
    # "Channel select, 1 means select
    # [12]:RSVD
    # [11]:1:FramerD, 0:NotSelected
    # [10]:1:FramerC, 0:NotSelected
    # [9]:1:FramerB, 0:NotSelected
    # [8]:1:FramerA, 0:NotSelected"
    b.mdio_write_bit(0x9602, 11, int(val[0]))
    b.mdio_write_bit(0x9602, 10, int(val[1]))
    b.mdio_write_bit(0x9602, 9, int(val[2]))
    b.mdio_write_bit(0x9602, 8, int(val[3]))
    return "btn_set_9602_12_to_8 ok : " + str(reg_9602_12_to_8_val)


def btn_get_9602_12_to_8():
    print('btn_get_9602_12_to_8 !!!')
    val1 = b.mdio_read(0x9602) >> 12 & 1
    val2 = b.mdio_read(0x9602) >> 11 & 1
    val3 = b.mdio_read(0x9602) >> 10 & 1
    val4 = b.mdio_read(0x9602) >> 9 & 1
    val5 = b.mdio_read(0x9602) >> 8 & 1
    print(str(val1) + '_' + str(val2) + '_' + str(val3) + '_' + str(val4) + '_' + str(val5))
    return str(val1) + '_' + str(val2) + '_' + str(val3) + '_' + str(val4) + '_' + str(val5)


def btn_set_9602_7_to_6(reg_9602_7_to_6_val):
    print('btn_set_9602_7_to_6 !!!')
    val = reg_9602_7_to_6_val.split('_')
    # "Direction (Checker)
    # [7]: 1:Egress, 0:None
    # [6]: 1:Ingress, 0:None"
    b.mdio_write_bit(0x9602, 7, int(val[0]))
    b.mdio_write_bit(0x9602, 6, int(val[1]))
    return "btn_set_9602_7_to_6 ok : " + str(reg_9602_7_to_6_val)


def btn_get_9602_7_to_6():
    print('btn_get_9602_7_to_6 !!!')
    val1 = b.mdio_read(0x9602) >> 7 & 1
    val2 = b.mdio_read(0x9602) >> 6 & 1
    print(str(val1) + '_' + str(val2))
    return str(val1) + '_' + str(val2)


def btn_set_9602_5_to_4(reg_9602_5_to_4_val):
    print('btn_set_9602_5_to_4 !!!')
    val = reg_9602_5_to_4_val.split('_')
    # "Direction (Generator)
    # [5]: 1:Egress, 0:None
    # [4]: 1:Ingress, 0:None"
    b.mdio_write_bit(0x9602, 5, int(val[0]))
    b.mdio_write_bit(0x9602, 4, int(val[1]))
    return "btn_set_9602_5_to_4 ok : " + str(reg_9602_5_to_4_val)


def btn_get_9602_5_to_4():
    print('btn_get_9602_5_to_4 !!!')
    val1 = b.mdio_read(0x9602) >> 5 & 1
    val2 = b.mdio_read(0x9602) >> 4 & 1
    print(str(val1) + '_' + str(val2))
    return str(val1) + '_' + str(val2)


def btn_set_9602_3_to_0(reg_9602_3_to_0_val):
    print('btn_set_9602_3_to_0 !!!')
    val = int(reg_9602_3_to_0_val)
    b.mdio_write_bitx(0x9602, 3, 0, val)
    return "btn_set_9602_3_to_0 ok : " + str(val)


def btn_get_9602_3_to_0():
    print('btn_get_9602_3_to_0 !!!')
    val = b.mdio_read(0x9602) >> 0 & 0b111
    return val

def btn_set_9602_all(reg_9602_val):
    print('btn_set_9602_all !!!')
    val = int(reg_9602_val)
    print(val)
    b.mdio_write(0x9602, val)
    return "btn_set_9602_all ok : " + str(val)

#9603
def btn_set_9603_5(reg_9603_5_val):
    print('btn_set_9603_5 !!!')
    val = int(reg_9603_5_val)
    b.mdio_write_bit(0x9603, 5, val)
    return "btn_set_9603_5 ok : " + str(val)


def btn_get_9603_5():
    print('btn_get_9603_5 !!!')
    val = b.mdio_read(0x9603) >> 5 & 1
    return val


def btn_set_9603_4(reg_9603_4_val):
    print('btn_set_9603_4 !!!')
    val = int(reg_9603_4_val)
    b.mdio_write_bit(0x9603, 4, val)
    return "btn_set_9603_4 ok : " + str(val)


def btn_get_9603_4():
    print('btn_get_9603_4 !!!')
    val = b.mdio_read(0x9603) >> 4 & 1
    return val


def btn_set_9603_3_to_0(reg_9603_3_to_0_val):
    print('btn_set_9603_3_to_0 !!!')
    val = int(reg_9603_3_to_0_val)
    b.mdio_write_bitx(0x9603, 3, 0, val)
    return "btn_set_9603_3_to_0 ok : " + str(val)


def btn_get_9603_3_to_0():
    print('btn_get_9603_3_to_0 !!!')
    val = b.mdio_read(0x9603) >> 0 & 0b111
    return val


def btn_set_9603_all(reg_9603_val):
    print('btn_set_9603_all !!!')
    val = int(reg_9603_val)
    print(val)
    b.mdio_write(0x9603, val)
    return "btn_set_9603_all ok : " + str(val)


def btn_get_statistics1():
    print('btn_get_statistics1 !!!')
    pps_fa_bit_count = b.mdio_read_uint64(0x9630, 1)
    pps_fb_bit_count = b.mdio_read_uint64(0x9640, 1)
    pps_fc_bit_count = b.mdio_read_uint64(0x9650, 1)
    pps_fd_bit_count = b.mdio_read_uint64(0x9660, 1)
    pps_fx_bit_count = b.mdio_read_uint64(0x9670, 1)
    pps_bit_count = pps_fa_bit_count + pps_fb_bit_count + pps_fc_bit_count + pps_fd_bit_count + pps_fx_bit_count

    pps_fa_bit_error_count = b.mdio_read_uint64(0x9634, 1)
    pps_fb_bit_error_count = b.mdio_read_uint64(0x9644, 1)
    pps_fc_bit_error_count = b.mdio_read_uint64(0x9654, 1)
    pps_fd_bit_error_count = b.mdio_read_uint64(0x9664, 1)
    pps_fx_bit_error_count = b.mdio_read_uint64(0x9674, 1)
    pps_bit_error_count = pps_fa_bit_error_count + pps_fb_bit_error_count + pps_fc_bit_error_count + pps_fd_bit_error_count + pps_fx_bit_error_count

    return str(pps_bit_count)+'_'+str(pps_bit_error_count)



def btn_get_statistics2():
    print('btn_get_statistics2 !!!')
    pps_fa_bit_count = b.mdio_read_uint64(0x9638, 1)
    pps_fb_bit_count = b.mdio_read_uint64(0x9648, 1)
    pps_fc_bit_count = b.mdio_read_uint64(0x9658, 1)
    pps_fd_bit_count = b.mdio_read_uint64(0x9668, 1)
    pps_fx_bit_count = b.mdio_read_uint64(0x9678, 1)
    pps_bit_count = pps_fa_bit_count + pps_fb_bit_count + pps_fc_bit_count + pps_fd_bit_count + pps_fx_bit_count

    pps_fa_bit_error_count = b.mdio_read_uint64(0x963c, 1)
    pps_fb_bit_error_count = b.mdio_read_uint64(0x964c, 1)
    pps_fc_bit_error_count = b.mdio_read_uint64(0x965c, 1)
    pps_fd_bit_error_count = b.mdio_read_uint64(0x966c, 1)
    pps_fx_bit_error_count = b.mdio_read_uint64(0x967c, 1)
    pps_bit_error_count = pps_fa_bit_error_count + pps_fb_bit_error_count + pps_fc_bit_error_count + pps_fd_bit_error_count + pps_fx_bit_error_count

    return str(pps_bit_count)+'_'+str(pps_bit_error_count)


def btn_get_uca():
    print('btn_get_uca !!!')
    val = b.mdio_read_uint64(0x9056, 1)
    return val
