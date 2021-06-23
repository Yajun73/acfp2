'''
python upload-fw.py -b constellation.bin --type 0x67 --size 128 -p COM3

python upload-fw.py -b constellation.bin --type 0x67 -p COM3

'''
import sys
import time
import struct
import os

from .broker import Broker
from .crc32 import CRC32
from .flash import Flash
from .crc32 import DEFAULT_CRC32_INIT_VALUE
from .version import Version
from .common import dumpHex

class Upload:
    UPLOAD_TYPE_CONSTELLATION = 7
    UPLOAD_TYPE_CONFIG_TABLE = 1

    def __init__(self, broker):
        self._b = broker
        
    def abort(self):
        print('upload abort')
        self._b.mdio_write(0xB04A, 1 << 13)    
        return "Success!"                
                
    def start(self, block_size, type):
        print('upload start...')
        self._b.mdio_write(0xB04B, block_size) # upload max size        
        self._b.mdio_write(0xB04A, 1 << 15 | type) # start command
        return "Success!"

    def upload(self, filepath):        
        print("upload file ",filepath)        
        stream = bytearray()
        while (True):                   
            if self._b.wait_register_bit(0xB04B, 15, 1, 120, 0) == Broker.WAIT_REGISTER_TIMEOUT: # wait to 0xB04B.bit15 = 1, max wait time 120s
                print('wait block ready timeout!')
                sys.exit(0)              
                                      
            if self._b.mdio_read(0xB04A) >> 13 & 1: # if read a Abort
                print('Abort')
                sys.exit(0)                     
                                                                  
            if self._b.mdio_read(0xB050) >> 8 & 1:  # if Data is Available     
                str = bytearray()                        
                len = self._b.mdio_read(0xBE00)
                print('len=', len)
                for i in range(0, len):
                    str.extend(struct.pack('>H', self._b.mdio_read(0xBE01 + i)))
                    
                crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, str, len * 2)                    
                crc32_reg_hi = self._b.mdio_read(0xBE01 + len)                    
                crc32_reg_lo = self._b.mdio_read(0xBE01 + len + 1)                    
                crc32_reg = (crc32_reg_hi << 16) | (crc32_reg_lo & 0xffff)                            
                print('crc', hex(crc32), hex(crc32_reg))
                if crc32_reg != crc32:
                    print('crc error, require retry')
                    self._b.mdio_write(0xB04A, 0b1001 << 11) # notice module that block done but crc error
                    continue

                stream.extend(str)
                
                if self._b.mdio_read(0xB050) >> 7 & 1: # if upload is completed done
                    break

                self._b.mdio_write(0xB04A, 0b1000 << 11) # notice module that block done and no error                    
                
        with open(filepath, 'wb') as f:                
            f.write(stream)
                    
        f.close()   
        return "Success!"
        

