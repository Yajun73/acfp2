from .broker import Broker
from .flash import Flash
import struct
import time
import sys
from .dpin import DPin
from .crc32 import *

class WDT:

    def __init__(self, broker):
        self._b = broker

    @property
    def master_enable(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0001)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0e)

        while self._b.ddb_cip():
            pass
        en = self._b.mdio_read(0x9c02)
        return en

    @master_enable.setter
    def master_enable(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0001)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0e)

        while self._b.ddb_cip():
            pass

    @property
    def slave_enable(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0100)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0e)

        while self._b.ddb_cip():
            pass
        en = self._b.mdio_read(0x9c02)
        return en

    @slave_enable.setter
    def slave_enable(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0100)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0e)

        while self._b.ddb_cip():
            pass
