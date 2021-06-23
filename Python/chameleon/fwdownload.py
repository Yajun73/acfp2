from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout

import time
import struct


class Fwdownload:
    def __init__(self, broker):
        self._b = broker

    def state(self):
        state = self._b.mdio_read(0xb051)
        state = (state & 0xc000) >> 14
        return state

    def start(self):
        self._b.mdio_write(0xb04d, 1 << 12)
        time.sleep(1)
        while True:
            state = self._b.mdio_read(0xb051)
            state = (state & 0xc000) >> 14
            if  state == 0 or state == 1:
                return 1
            elif state == 3:
                return 0

    def download(self):
        fw_len = self._b.get_FW_len()
        start_addr = 0x1b0000
        state =  self._b.dcpy_fw(start_addr, 0, fw_len)
        if state :
            print("fw download success")
        else:
            print("fw download fail")
        return state 


    def complete(self):
        print('start verify ...')
        self._b.mdio_write(0xb04d, 0x2000)
        time.sleep(1)
        while 1:
            state = self._b.mdio_read(0xb051)
            state = (state & 0xc000) >> 14
            if state == 0 or state == 1:
                return 1
            elif state == 3:
                return 0

    def run(self):
        image = (self._b.mdio_read(0xb051) & 0x80) >> 7
        print('running image = %d' %image)
        if image:
            self._b.mdio_write(0xb04d, 3 << 12)    # run image A
            print('switch to image A...')
        else:
            self._b.mdio_write(0xb04d, 4 << 12)    # run image B
            print('switch to image B...')
        time.sleep(10)
        while 1:
            state = self._b.mdio_read(0xb051)
            state = (state & 0xc000) >> 14
            if state == 1 or state == 0:
                return 1
            elif state == 3:
                return 0


    def commit(self):
        image = (self._b.mdio_read(0xb051) & 0x80) >> 7
        print('runing image = %d' %image)
        if image:
            self._b.mdio_write(0xb04d, 9 << 12)    # commit image B
            print('commit image B...')
        else:
            self._b.mdio_write(0xb04d, 8 << 12)    # commit image A
            print('commit image A...')
        time.sleep(1)
        while 1:
            state = self._b.mdio_read(0xb051)
            state = (state & 0xc000) >> 14
            if state == 1 or state == 0:
                return 1
            elif state == 3:
                return 0



