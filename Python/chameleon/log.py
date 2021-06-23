from .broker import Broker

import struct
import sys

UTIL_DEBUG_MAX_LOG_ROWS = 3
MAX_LOG_SIZE = 0x180

class Log:
    def __init__(self, broker):
        self._b = broker

    def read(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0e07)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.append(self._b.mdio_read(0x9c02 + i))
        return data

    def list(self):
        str = self.read()
        print(str)                    

    def disp(self):
        offset = Broker.DDB_SIZE - MAX_LOG_SIZE
        # len = 0x30             
        len = 0x50             
        data = []        
        for i in range(len):
            data.append(self._b.mdio_read(0x9c00 + offset + i))        
        print(' '.join(format(b, '04x') for b in data))        
        
        sys.stdout.write("\n")
        for i in range(len):
            val = self._b.mdio_read(0x9c00 + offset + i)
            sys.stdout.write(chr(val & 0xff) + chr(val >> 8 & 0xff))
        sys.stdout.write("\n")            
        sys.stdout.flush()
