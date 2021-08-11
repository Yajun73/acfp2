from .broker import Broker
from .flash import Flash
import struct
import time

class IMC:
    def __init__(self, broker):
        self._b = broker

    def regw(self, addr, data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c04, data)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0e03)
        while self._b.ddb_cip():
            pass

    def regr(self, addr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0e03)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def regw_dld(self, addr, data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr)
        length = int(len(data) / 2)
        for i in range(length):
            self._b.mdio_write(0x9c04 + i, (data[2*i + 1] << 8) | data[2*i])
        if len(data) % 2:
            self._b.mdio_write(0x9c04 + length,  data[2*length])
            length += 1
        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0e03)
        while self._b.ddb_cip():
            pass

    def regr_dld(self, addr, len):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c04, len)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0e03)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        data = bytearray()
        for i in range(len):
            r = self._b.mdio_read(0x9c02 + i)
            data += struct.pack('<H', r)
            # data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data


    def idle(self):
        return 0x0001 == self.regr(0x9c00)

    def cip(self):
        val = self.regr(0x9c00)
        return (val == 0x0001 or val & 0xff00 == 0x0200)

    def upgrade_start(self):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x01)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)
        while self.cip():
            pass

    def upgrade_complete(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x03)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)
        while self.cip():
            pass

        return bool(self.regr(0x9c02))

    def upgrade_downloading(self, data):
        while not self.idle():
            pass

        block_size = len(data) // 2
        for i in range(block_size):
            self.regw(0x9c03 + i, struct.unpack('<H', data[i*2:i*2+2])[0])

        self.regw(0x9c02, 0x02)
        self.regw(0x9c01, 1 + block_size)
        self.regw(0x9c00, 0x0f0c)
        while self.cip():
            pass

    def run_image_a(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x04)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

    def run_image_b(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x05)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

    def commit_image_a(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x06)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

    def commit_image_b(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x07)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

    def copy_image(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x0a)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

    @property
    def download_address(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x09)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

        return self.regr(0x9c02) | self.regr(0x9c03) << 16

    @download_address.setter
    def download_address(self, addr):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x09)
        self.regw(0x9c03, addr)
        self.regw(0x9c04, addr >> 16)
        self.regw(0x9c01, 3)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

    def firmware_version(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x08)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f0c)

        while self.cip():
            pass

        ver_a = 0
        ver_a += self.regr(0x9c02)
        ver_a += self.regr(0x9c03) << 16
        ver_b = 0
        ver_b += self.regr(0x9c04)
        ver_b += self.regr(0x9c05) << 16
        return ver_a, ver_b

    def disp_firmware_version(self):
        ver_a, ver_b = self.firmware_version()
        print('Actived image =', hex(ver_a))
        print('Inactived image = ', hex(ver_b))

    def mem_erase(self, addr):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x10)
        self.regw(0x9c03, addr & 0xffff)
        self.regw(0x9c04, addr >> 16)
        self.regw(0x9c01, 3)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass

    def mem_write(self, addr, data):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x11)
        self.regw(0x9c03, addr & 0xffff)
        self.regw(0x9c04, addr >> 16)
        for i in range(len(data)//2):
            self.regw(0x9c05 + i, struct.unpack('<H', data[i*2:i*2+2])[0])
        self.regw(0x9c01, 3 + len(data)//2)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass

    def mem_copy(self):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x12)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass

    def mem_read(self, addr, len):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x13)
        self.regw(0x9c03, addr & 0xffff)
        self.regw(0x9c04, addr >> 16)
        self.regw(0x9c05, len)
        self.regw(0x9c01, 4)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass
        data = bytearray()
        len = self.regr(0x9c01)
        for i in range(len):
            data.extend(struct.pack('<H', self.regr(0x9c02 + i)))
        return data

    def mem_reset(self):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x14)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, 0x0f06)
        # while self.cip():
        #     pass
    
    def mem_crc32(self, addr, len):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x15)
        self.regw(0x9c03, addr & 0xffff)
        self.regw(0x9c04, addr >> 16)
        self.regw(0x9c05, len & 0xffff)
        self.regw(0x9c06, len >> 16)
        self.regw(0x9c01, 5)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass
        data = self.regr(0x9c02) | self.regr(0x9c03) << 16
        return data

    def mem_mass_erase(self, bank_id = 1):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x16)
        self.regw(0x9c03, bank_id) # erase flash bank B: 0x20000 - 0x40000
        self.regw(0x9c01, 2)
        self.regw(0x9c00, 0x0f06)
        while self.cip():
            pass

    def mem_mass_erase_bank_b(self):
        self.mem_mass_erase(1) # 0:bank A (0x0 - 0x20000), 1:bank B (0x20000 - 0x40000)

    def mem_page_erase_bank_b(self):
        addr = 0x20000 # image B start addr = 0x20000, total 64 pages = 128K
        for i in range(0, 64):
            self.mem_erase(addr)     
            addr += Flash.MCU_FLASH_PAGE_SIZE 
            print('i=', i)
            time.sleep(0.01)