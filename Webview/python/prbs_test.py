import sys
sys.path.append(r'..\..')

from Python.chameleon.broker import Broker
import configparser
import serial
import time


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
		
if __name__ == '__main__':
	bit_count1 = 0
	bit_count2 = 0
	
	for loop in range(200):
		bit_count1 = eval(btn_get_nlpdbc())
		
		bit_count2 = bit_count1
		start_tick = time.time()
		while (bit_count1 == bit_count2):
			time.sleep(1)
			bit_count2 = eval(btn_get_nlpdbc())
			
			if ((time.time()-start_tick) > 30):
				print("Time-out!")
				break
			
		print("Delt Time = %s,bit count1 = %E,bit count2 = %E,Delt Value = %E" % (time.time()-start_tick,bit_count1,bit_count2,bit_count2-bit_count1))
		
		

		


