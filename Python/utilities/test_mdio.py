#cd chameleon; python test_mdio.py
import sys
sys.path.append('..')

import time
import struct
import secrets

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.itla import ITLA
from chameleon.cdm import CDM
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.flash import Flash

CONFIG_SECTOR = Flash.SECTOR_COUNT - 1
CONFIG_ADDRESS = Flash.SECTOR_SIZE * CONFIG_SECTOR

class Mod:
    def __init__(self, b):
        self._b = b
        self.laser = ITLA(b)
        self.cdm = CDM(b)
        self.abc = ABC(b)
        self.canopus = Canopus(b)

    def startup(self):
        print('*** trigger_and_get_error_correction_statistics')
        print('=============================================')
        self.trigger_and_get_error_correction_statistics()

    def trigger_and_get_error_correction_statistics(self):
        epoch = time.time()
        
        # triggerMonitors 1
        val = self._b.mdio_read(0x9c00)
        while not (val == 0x0001):
            pass
        
        self._b.mdio_write(0x9c03, 0x0008)
        self._b.mdio_write(0x9c04, 0x016c)
        self._b.mdio_write(0x9c05, 0x0004)
        self._b.mdio_write(0x9c06, 0x0000)
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 5)  #payload size
        self._b.mdio_write(0x9c00, 0x0f07)

        val = self._b.mdio_read(0x9c00)
        while (val & 0xff00 == 0x0200 or val == 0x0001):
            time.sleep(0.001)
            val = self._b.mdio_read(0x9c00)            
            pass

        rxlen = self._b.mdio_read(0x9c01)
        resp1 = self._b.mdio_read(0x9c02)
        resp2 = self._b.mdio_read(0x9c03)
        print("resp:",hex(rxlen), hex(resp1), hex(resp2)) 
        
        # triggerMonitors  2
        val = self._b.mdio_read(0x9c00)
        while not (val == 0x0001):
            pass
        
        self._b.mdio_write(0x9c03, 0x0008)
        self._b.mdio_write(0x9c04, 0x016c)
        self._b.mdio_write(0x9c05, 0x0004)
        self._b.mdio_write(0x9c06, 0x0000)
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 5)  #payload size
        self._b.mdio_write(0x9c00, 0x0f07)

        val = self._b.mdio_read(0x9c00)
        while (val & 0xff00 == 0x0200 or val == 0x0001):
            time.sleep(0.001)
            val = self._b.mdio_read(0x9c00)            
            pass

        rxlen = self._b.mdio_read(0x9c01)
        resp1 = self._b.mdio_read(0x9c02) # dsp resp len
        resp2 = self._b.mdio_read(0x9c03) # status + info
        print("resp:",hex(rxlen), hex(resp1), hex(resp2)) 

        # get stat data
        val = self._b.mdio_read(0x9c00)
        while not (val == 0x0001):
            pass
        self._b.mdio_write(0x9c03, 0x000c)
        self._b.mdio_write(0x9c04, 0x0167)
        self._b.mdio_write(0x9c05, 0x0084)
        self._b.mdio_write(0x9c06, 0x0000)
        self._b.mdio_write(0x9c07, 0x0100)  # channel + direction
        self._b.mdio_write(0x9c08, 0x0000)  # pad        
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 7)  #payload size
        self._b.mdio_write(0x9c00, 0x0f07)
        
        val = self._b.mdio_read(0x9c00)
        while (val & 0xff00 == 0x0200 or val == 0x0001):
            time.sleep(0.001)
            val = self._b.mdio_read(0x9c00)            
            pass

        rxlen = self._b.mdio_read(0x9c01)
        resp1 = self._b.mdio_read(0x9c02) # dsp resp len
        resp2 = self._b.mdio_read(0x9c03) # status + info
        print("resp:",hex(rxlen), hex(resp1), hex(resp2)) 
                                
        resArray = []
        rxlen = self._b.mdio_read(0x9c01)
        i = 0
        while i < rxlen:
            data = self._b.mdio_read(0x9c02+i)
            resArray.append(data>>8)
            resArray.append(data & 0xFF)
            i += 1
        
        response = struct.pack('%sB'%len(resArray), *resArray)                    
        rsp = {}
        rsp['accum_bit_count'] = struct.unpack('<Q', response[4:0xc])[0]
        rsp['accum_corrected_error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['accum_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x14:0x1c])[0]
        rsp['accum_codeword_count'] = struct.unpack('<Q', response[0x1c:0x24])[0]
        rsp['max_corrected_bit_count'] = struct.unpack('<Q', response[0x24:0x2c])[0]
        rsp['max_corrected_error_count'] = struct.unpack('<Q', response[0x2c:0x34])[0]
        rsp['max_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x34:0x3c])[0]
        rsp['max_codeword_count'] = struct.unpack('<Q', response[0x3c:0x44])[0]
        rsp['min_corrected_bit_count'] = struct.unpack('<Q', response[0x44:0x4c])[0]
        rsp['min_corrected_error_count'] = struct.unpack('<Q', response[0x4c:0x54])[0]
        rsp['min_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x54:0x5c])[0]
        rsp['min_codeword_count'] = struct.unpack('<Q', response[0x5c:0x64])[0]
        rsp['instant_corrected_bit_count'] = struct.unpack('<Q', response[0x64:0x6c])[0]
        rsp['instant_corrected_error_count'] = struct.unpack('<Q', response[0x6c:0x74])[0]
        rsp['instant_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x74:0x7c])[0]
        rsp['instant_codeword_count'] = struct.unpack('<Q', response[0x7c:0x84])[0]                
        print(rsp)
        
        ber = rsp['accum_corrected_error_count'] / rsp['accum_bit_count'];
        print('ber =', ber)
        
        # accum_bit_count_0 = self._b.mdio_read(0x9c04)
        # accum_bit_count_1 = self._b.mdio_read(0x9c05)
        # accum_bit_count_2 = self._b.mdio_read(0x9c06)
        # accum_bit_count_3 = self._b.mdio_read(0x9c07)
        
        # accum_corrected_error_count_0 = self._b.mdio_read(0x9c08)
        # accum_corrected_error_count_1 = self._b.mdio_read(0x9c09)
        # accum_corrected_error_count_2 = self._b.mdio_read(0x9c0a)
        # accum_corrected_error_count_3 = self._b.mdio_read(0x9c0b)
        
        # accum_uncorrected_codeword_count_0 = self._b.mdio_read(0x9c0c)
        # accum_uncorrected_codeword_count_1 = self._b.mdio_read(0x9c0d)
        # accum_uncorrected_codeword_count_2 = self._b.mdio_read(0x9c0e)
        # accum_uncorrected_codeword_count_3 = self._b.mdio_read(0x9c0f)
        
        # accum_codeword_count_0 = self._b.mdio_read(0x9c10)
        # accum_codeword_count_1 = self._b.mdio_read(0x9c11)
        # accum_codeword_count_2 = self._b.mdio_read(0x9c12)
        # accum_codeword_count_3 = self._b.mdio_read(0x9c13)
                
        # max_corrected_bit_count_0 = self._b.mdio_read(0x9c14)
        # max_corrected_bit_count_1 = self._b.mdio_read(0x9c15)
        # max_corrected_bit_count_2 = self._b.mdio_read(0x9c16)
        # max_corrected_bit_count_3 = self._b.mdio_read(0x9c17)
                
        # max_corrected_error_count_0 = self._b.mdio_read(0x9c18)
        # max_corrected_error_count_1 = self._b.mdio_read(0x9c19)
        # max_corrected_error_count_2 = self._b.mdio_read(0x9c1a)
        # max_corrected_error_count_3 = self._b.mdio_read(0x9c1b)
                
        # max_uncorrected_codeword_count_0 = self._b.mdio_read(0x9c1c)
        # max_uncorrected_codeword_count_1 = self._b.mdio_read(0x9c1d)
        # max_uncorrected_codeword_count_2 = self._b.mdio_read(0x9c1e)
        # max_uncorrected_codeword_count_3 = self._b.mdio_read(0x9c1f)
        
        print('{:.3f} s'.format(time.time() - epoch))

    @property
    def current(self):
        return self._b.current

    @property
    def voltage(self):
        return self._b.voltage

SER_PORT = "COM19"
b = Broker()
b.port = SER_PORT
d = Mod(b)
d.startup()

print ("#########")
