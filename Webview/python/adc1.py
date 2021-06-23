import sys
sys.path.append('..\..')
import configparser
from Python.chameleon.broker import Broker

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

d = Broker()
d.port = SER_PORT


def get_adc_1(reg1, reg2):
    #print("test1")
    print(d.port)
    print(d.mdio_read(reg1))
    print(d.mdio_read(reg2))


def get_dac_1(reg1, reg2):
    #print("test2")
    print(d.port)
    d.mdio_write(reg1, 2000)
    print(d.mdio_read(reg1))
    d.mdio_write(reg2, 6666)
    print(d.mdio_read(reg2))


#test
get_adc_1(0x9022, 0x9023)
print("----------------")
get_dac_1(0x9060, 0x9061)