import ctypes
import struct
import time
import os

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.flash import Flash
from chameleon.imc import IMC
from chameleon.crc32 import CRC32
from chameleon.version import Version
from chameleon.apc import APC
from chameleon.abc import ABC
from chameleon.itla import ITLA
from chameleon.configuration import Configuration
from chameleon.cdm import CDM
from chameleon.canopus import Canopus
from chameleon.ltc import LTC
from chameleon.log import Log
from chameleon.config import Config
from chameleon.ddm import DDM
from chameleon.upgrade import Upgrade
from chameleon.tracetone import TraceTone
from chameleon.canopus_api import CanopusApi
from chameleon.nvr import NVR
from chameleon.common import dumpDict, dumpHex
from chameleon.eventlog import EventLog
from chameleon.odcc import ODCC
from chameleon.oha import OHA
from chameleon.cbreg import CBREG
from chameleon.uart import UART
from chameleon.wdt import WDT

import configparser
import argparse

cf = configparser.ConfigParser()
if os.path.exists("C:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini"):
    cf.read("C:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini")
    SER_PORT = cf.get("device", "port")
elif os.path.exists("D:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini"):
    cf.read("D:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini")
    SER_PORT = cf.get("device", "port")
elif os.path.exists("../Webview/python/settings.ini"):
    cf.read("../Webview/python/settings.ini")
    SER_PORT = cf.get("device", "port")
else:
    SER_PORT = 'COM3'

parser = argparse.ArgumentParser(description='')
parser.add_argument('-p',
                    '--port',
                    action='store',
                    default='None',
                    help='COM Port name of host EVB')
arguments = parser.parse_args()


b = Broker()
if arguments.port != 'None':
    b.port = arguments.port
else:
    b.port = SER_PORT

flash = Flash(b)
imc = IMC(b)
abc = ABC(b)
apc = APC(b)
itla = ITLA(b)
cfg = Configuration(b)
cdm = CDM(b)
dsp = Canopus(b)
log = Log(b)
ltc = LTC(b)
config = Config(b)
ddm = DDM(b)
upgrade = Upgrade(b)
ver = Version(b)
ca = CanopusApi(dsp)
tt = TraceTone(b)
nvr = NVR(b)
elog = EventLog(b)
odcc = ODCC(b)
oha = OHA(b)
cb = CBREG(b)
uart = UART(b)
wdt = WDT(b)
# b.enter_vendor_password()
