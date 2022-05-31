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

# network size -------------------------------------------------------
# 0.
def btn_set_lpb(status):
    # todo...
    val = b.mdio_read(0xB012)
    val = val & 0xFBFF
    val = val | (int(status) << 10)
    b.mdio_write(0xB012, val)
    return "btn_set_lpb ok : " + str(status)


def btn_get_lpb():
    # todo...
    val = b.mdio_read(0xB012)
    val = ((val >> 10) & 0x1)
    return val
# 1.


def btn_set_tpge(tpge_status):
    # todo...
    val = b.mdio_read(0xB011)
    val = val & 0xBFFF
    val = val | (int(tpge_status) << 14)
    b.mdio_write(0xB011, val)
    return "btn_set_tpge ok : " + str(tpge_status)


def btn_get_tpge():
    # todo...
    val = b.mdio_read(0xB011)
    val = ((val >> 14) & 0x1)
    return val


# 2.
def btn_set_tpp(tpp_status):
    # todo...
    val = b.mdio_read(0xB011)
    val = val & 0xCFFF
    val = val | (int(tpp_status) << 12)
    b.mdio_write(0xB011, val)
    return "btn_set_tpp ok : " + str(tpp_status)


def btn_get_tpp():
    # todo...
    val = b.mdio_read(0xB011)
    val = ((val >> 12) & 0x3)
    return val


# 3.
def btn_set_rpce(rpce_status):
    # todo...
    val = b.mdio_read(0xB012)
    val = val & 0xBFFF
    val = val | (int(rpce_status) << 14)
    b.mdio_write(0xB012, val)
    return "btn_set_rpce ok : " + str(rpce_status)


def btn_get_rpce():
    # todo...
    val = b.mdio_read(0xB012)
    val = ((val >> 14) & 0x1)
    return val
    return 0

# 4.


def btn_set_rpp(rpp_status):
    # todo...
    val = b.mdio_read(0xB012)
    val = val & 0xCFFF
    val = val | (int(rpp_status) << 12)
    b.mdio_write(0xB012, val)
    return "btn_set_rpp ok : " + str(rpp_status)


def btn_get_rpp():
    # todo...
    val = b.mdio_read(0xB012)
    val = ((val >> 12) & 0x3)
    return val


def bitErrCode_decode(val):
	Mantissa = val & 0x03FF
	Exponent = (val & 0xFC00)>>10
	# return (Mantissa*2**Exponent)
	# return str(Mantissa) + '*' + str(2) + '^' + str(Exponent)
	value = Mantissa*2**Exponent
	length = len(str(value))
	
	formatStr = "{:."+str(length-1)+"E}"
	# '%e' % value
	
	return formatStr.format(value)

# 5.
def btn_get_nlpdbc():
        # todo...
    val = b.mdio_read(0xB038)
    bitCount = bitErrCode_decode(val)
    return str(bitCount)

# 6.


def btn_get_nlnprec():
    # todo...
    val = b.mdio_read(0xB310)
    ErrCount = bitErrCode_decode(val)
    return str(ErrCount)

# 7.


def btn_get_fcbcopi():
    # todo...
    val = b.mdio_read(0xB5c0)
    FecCorrectedCount = val << 32
    val = b.mdio_read(0xB5c1)
    FecCorrectedCount = FecCorrectedCount + val << 16
    val = b.mdio_read(0xB5c2)
    FecCorrectedCount = FecCorrectedCount + val
    return str(FecCorrectedCount)

# 8.


def btn_get_fuccopi():
    # todo...
    val = b.mdio_read(0xB5c3)
    FecUnCorrectedCount = val << 16
    val = b.mdio_read(0xB5c4)
    FecUnCorrectedCount = FecUnCorrectedCount + val
    return str(FecUnCorrectedCount)

# 9.
def btn_get_rx_lol():
    #todo...
    val = b.mdio_read(0xB01D)

    if val & (1<<4):
        return 1
    else:
        return 0

# 10.
def btn_get_ber():
    #todo...
    value = 0.00001
    return '%.2E' % value




# host size -------------------------------------------------------
# 0.
def btn_set_host_lpb(status):
    # todo...
    val = b.mdio_read(0xB014)
    val = val & 0xFBFF
    val = val | (int(status) << 10)
    b.mdio_write(0xB014, val)
    return "btn_set_host_lpb ok : " + str(status)


def btn_get_host_lpb():
    # todo...
    val = b.mdio_read(0xB014)
    val = ((val >> 10) & 0x1)
    return val
# 1.
def btn_set_host_rpp(host_rpp_status):
    # todo...
    val = b.mdio_read(0xB014)
    val = val & 0xFF9F
    val = val | (int(host_rpp_status) << 5)
    b.mdio_write(0xB014, val)
    return "btn_set_host_rpp ok : " + str(host_rpp_status)


def btn_get_host_rpp():
    # todo...
    val = b.mdio_read(0xB014)
    val = ((val >> 5) & 0x3)
    return val

# 2.


def btn_set_host_rpce(host_rpce_status):
    # todo...
    val = b.mdio_read(0xB014)
    val = val & 0xFF7F
    val = val | (int(host_rpce_status) << 7)
    b.mdio_write(0xB014, val)
    return "btn_set_host_rpce ok : " + str(host_rpce_status)


def btn_get_host_rpce():
    # todo...
    val = b.mdio_read(0xB014)
    val = ((val >> 7) & 0x1)
    return val


# 3.
def btn_set_host_tpp(host_tpp_status):
    # todo...
    val = b.mdio_read(0xB014)
    val = val & 0xCFFF
    val = val | (int(host_tpp_status) << 12)
    b.mdio_write(0xB014, val)
    return "btn_set_host_tpp ok : " + str(host_tpp_status)


def btn_get_host_tpp():
    # todo...
    val = b.mdio_read(0xB014)
    val = ((val >> 12) & 0x3)
    return val

# 4.


def btn_set_host_tpge(host_tpge_status):
    # todo...
    val = b.mdio_read(0xB014)
    val = val & 0xBFFF
    val = val | (int(host_tpge_status) << 14)
    b.mdio_write(0xB014, val)
    return "btn_set_host_tpge ok : " + str(host_tpge_status)


def btn_get_host_tpge():
    # todo...
    val = b.mdio_read(0xB014)
    val = ((val >> 14) & 0x1)
    return val


# 5.
def btn_get_host_chlpdb():
    # todo...
    val = b.mdio_read(0xB039)
    bitCount = bitErrCode_decode(val)
    return str(bitCount)

# 6.


def btn_get_host_hl0pec():
    # todo...
    val = b.mdio_read(0xB630)
    ErrCount = bitErrCode_decode(val)
    return str(ErrCount)

# 7.
def btn_get_host_tx_lol():
    #todo...
    val = b.mdio_read(0xB01D)

    if val & (1<<6):
        return 1
    else:
        return 0


def btn_get_host_channel_1_pre_fec_ber():
    print("btn_get_host_channel_1_pre_fec_ber...")
    # todo...
    val1 = b.mdio_read(0x9040)
    val2 = b.mdio_read(0x9041)
    val3 = b.mdio_read(0x9042)
    val4 = b.mdio_read(0x9043)
    print(val1)
    print(val2)
    print(val3)
    print(val4)

    val5 = b.mdio_read(0x9044)
    val6 = b.mdio_read(0x9045)
    val7 = b.mdio_read(0x9046)
    val8 = b.mdio_read(0x9047)
    ret = (val5+val6+val7+val8)/(val1+val2+val3+val4)
    # return str(ret)
    return '%.2e' % ret




def btn_get_host_channel_2_pre_fec_ber():
    print("btn_get_host_channel_2_pre_fec_ber...")
    # todo...
    val1 = b.mdio_read(0x9048)
    val2 = b.mdio_read(0x9049)
    val3 = b.mdio_read(0x904a)
    val4 = b.mdio_read(0x904b)
    val5 = b.mdio_read(0x904c)
    val6 = b.mdio_read(0x904d)
    val7 = b.mdio_read(0x904e)
    val8 = b.mdio_read(0x904f)
    ret = (val5+val6+val7+val8)/(val1+val2+val3+val4)
    # return str(ret)
    return '%.2e' % ret


def btn_ber_opt1():
    print("btn_ber_opt1...")
    b.mdio_write(0x9067, 0x8)
    b.mdio_write(0xB012, 0x0600)
    return "btn_ber_opt1 ok"

def btn_ber_opt2():
    print("btn_ber_opt2...")
    b.mdio_write(0x9068, 0x1)
    return "btn_ber_opt2 ok"

def btn_ber_opt3():
    print("btn_ber_opt3...")
    b.mdio_write(0x9068, 0x0)
    return "btn_ber_opt3 ok"

def btn_get_pre_fec_ber():
    val1 = b.mdio_read(0x9070)
    val2 = b.mdio_read(0x9071)
    print(val1)
    print(val2)
    ba=bytearray()
    ba.append(val1 & 0xff)
    ba.append(val1 >> 8)
    ba.append(val2 & 0xff)
    ba.append(val2 >> 8)

    target=struct.unpack('<1f', ba)[0]
    # return str(target) 
    return '%.2e' % target





# def btn_get_pre_fec_ber():
#     print("btn_get_pre_fec_ber...")
#     val1 = b.mdio_read(0x9070)
#     val2 = b.mdio_read(0x9071)
#     b=bytearray()
#     b.append(val1&0xff)
#     b.append(val1>>8)
#     b.append(val2&0xff)
#     b.append(val2>>8)
#     target=struct.unpack('<1f', b)[0]
#     return str(target)


# ---------------------------------------------------------
def btn_get_dsp_post_fec():
    # dsp = Canopus(b)
    # rsp = dsp.ber()
    # return rsp['post-fec-cwc']
    return b.mdio_read_float(0x9098,1)

def btn_get_pre_fec_ber():
    # dsp = Canopus(b)
    # rsp = dsp.ber()
    # return rsp['pre-fec-ber']
    return b.mdio_read_float(0x9050,1)


# prefec: b.mdio_read_float(0x9050,1)
# postfec: b.mdio_read_float(0x9098,1)

