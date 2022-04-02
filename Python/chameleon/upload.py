'''

python upload-fw.py -b constellation.bin --type 0x17 -p COM3    //ADC

python upload-fw.py -b constellation.bin --type 0x27 -p COM3    //FCR

'''
import sys
import struct

from .broker import Broker
from .crc32 import CRC32
from .crc32 import DEFAULT_CRC32_INIT_VALUE


class Upload:
    UPLOAD_SRC_TYPE_DSP_DU = 7

    def __init__(self, broker):
        self._b = broker
        
    def abort(self):
        print('upload abort')
        self._b.mdio_write_bit(0xB04A, 13, 1)
        return "Success!"                

    def err_info(self):
        return (self._b.mdio_read(0xB04A) >> 11) & 0b11

    def start(self, block_size, upload_type):
        '''
        :param block_size: upload max size, 0x80 max
        :param upload_type: 0x27:constellation, other: reserved
        :return: "Success!" if success, "Fail!" if fail
        '''
        print('upload start...')
        self._b.mdio_write(0xB04B, block_size) # upload max size, 0x80 max
        self._b.mdio_write(0xB04A, 1 << 15 | (upload_type & 0xff)) # start command
        if self.err_info() != 0:
            return "Fail!"
        return "Success!"

    def upload(self, filepath):        
        print("upload file ",filepath)        
        stream = bytearray()
        while (True):                   
            if self._b.wait_register_bit(0xB04B, 15, 1, 120, 0, False) == Broker.WAIT_REGISTER_TIMEOUT: # wait to 0xB04B.bit15 = 1, max wait time 120s
                print('wait block ready timeout!')
                sys.exit(0)
            remaining_cycle = self._b.mdio_read(0x9044) >> 8
            print("remaining cycle:{}".format(remaining_cycle))
            if self._b.mdio_read(0xB04A) >> 13 & 1: # if read a Abort
                print('Abort')
                sys.exit(0)                     
                                                                  
            if self._b.mdio_read(0xB050) >> 8 & 1:  # if Data is Available     
                str = bytearray()                        
                len = self._b.mdio_read(0xBE00)
                print('len=', len)
                for i in range(0, len):
                    str.extend(struct.pack('>H', self._b.mdio_read(0xBE01 + i))) # swap byte

                crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, str, len * 2)                    
                crc32_reg_hi = self._b.mdio_read(0xBE01 + len)                    
                crc32_reg_lo = self._b.mdio_read(0xBE01 + len + 1)                    
                crc32_reg = (crc32_reg_hi << 16) | (crc32_reg_lo & 0xffff)                            
                print('crc', hex(crc32), hex(crc32_reg))
                if crc32_reg != crc32:
                    print('crc error, require retry')
                    # self._b.mdio_write(0xB04A, 0b1001 << 11) # notice module that block done but crc error
                    self._b.mdio_write_bitx(0xB04A, 14, 11, 0b1001)  # notice module that block done but crc error
                    continue

                stream.extend(str)
                
                if self._b.mdio_read(0xB050) >> 7 & 1: # if upload is completed done
                    break

                # self._b.mdio_write(0xB04A, 0b1000 << 11) # notice module that block done and no error
                self._b.mdio_write_bitx(0xB04A, 14, 11, 0b1000)  # notice module that block done and no error
                
        with open(filepath, 'wb') as f:                
            f.write(stream)
                    
        f.close()   
        return "Success!"



