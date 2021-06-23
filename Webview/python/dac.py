import sys
sys.path.append(r'..\..')
import serial
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.aout import Aout

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def get_dac(item):
	aout = Aout(b, item)
	cells_val = str(round(aout.aval, 3)) + "," + str(hex(int(aout.dval)))
	return cells_val

def set_dac(item, dac_phy_val):
	aout = Aout(b, item)
	aout.aval = float(dac_phy_val)
	return "set_dac ok"
