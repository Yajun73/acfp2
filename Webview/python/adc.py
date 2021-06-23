import sys
sys.path.append(r'..\..')
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.ain import Ain

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def get_adc(idx):
    aio = Ain(b, idx)
    cells_val = str(round(aio.aval, 3)) + "," + str(hex(int(aio.dval)))
    return cells_val
