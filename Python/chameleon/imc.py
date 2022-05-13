from .broker import Broker
from .flash import Flash
import struct
import time
import sys
from .dpin import DPin
from .crc32 import *

class IMC:
    DDB_LEN0_CRC_VAL = 0x4a4a5a5a
    DDB_CRC_MAX_LEN = 150
    IMC_BASEADDR = 0x9C00
    IMC_DDB_SIZE = 0x200

    def __init__(self, broker):
        self._b = broker
        self._imc_pin = DPin(self._b, 'MCU_INT2_MAIN')
        self._regs_shadow = [0] * self.DDB_CRC_MAX_LEN

    def regw(self, addr, data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c04, data)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0e03)
        if (self.IMC_BASEADDR + self.IMC_DDB_SIZE) > addr >= self.IMC_BASEADDR: #except msa
            self._regs_shadow[addr - self.IMC_BASEADDR] = data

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
        regval = self._b.mdio_read(0x9c02)
        if (self.IMC_BASEADDR + self.IMC_DDB_SIZE) > addr >= self.IMC_BASEADDR: #except msa
            self._regs_shadow[addr - self.IMC_BASEADDR] = regval
        return regval

    def regw_bits(self, addr, bits, val):
        oldval = self.regr(addr)
        newval = (oldval & ~bits) | val
        # print("reg{} write {}".format(addr, newval))
        self.regw(addr, newval)

    def regw_bit(self, addr, bit_idx, val):
        self.regw_bits(addr, 1 << bit_idx, val << bit_idx)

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
        self._b.mdio_write(0x9c02, 0x04)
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

    def idle_old(self):
        return 0x0001 == self.regr(0x9c00)

    def cip_old(self):
        val = self.regr(0x9c00)
        return (val == 0x0001 or val & 0xff00 == 0x0200)

    def idle(self):
        return not self.cip()

    def cip(self):
        time.sleep(0.01)
        if self._imc_pin.state == 1:
            return True
        else:
            return False
            # return (self.regr(0x9c00) >> 8 & 0xff) != Broker.DDB_STATUS_CMD_COMPLETED_SUCCEED

    def crc_insert(self):
        print("_regs_shadow: {}".format(self._regs_shadow))
        crc_accum = DEFAULT_CRC32_INIT_VALUE
        len = self._regs_shadow[1]
        if len > self.DDB_CRC_MAX_LEN:
            return
        if(len == 0):
            crc_accum = self.DDB_LEN0_CRC_VAL
        else:
            crc_accum = Crc32_16bit_Offset(crc_accum, self._regs_shadow, 2, len)  # calc origin little-endian crc
        print("crc_accum: {:#x}".format(crc_accum))
        self.regw(0x9c02 + len , crc_accum & 0xffff)
        self.regw(0x9c02 + len + 1, crc_accum >> 16)

    def crc_check(self):
        crc_accum = DEFAULT_CRC32_INIT_VALUE
        len = self.regr(0x9c01)
        if len > self.DDB_CRC_MAX_LEN:
            return False
        for i in range(len+2):
            self.regr(0x9c02 + i)
        if len == 0:
            crc_accum = self.DDB_LEN0_CRC_VAL
        else:
            crc_accum = Crc32_16bit_Offset(crc_accum, self._regs_shadow, 2, len)
        if self._regs_shadow[2 + len] == (crc_accum & 0xffff) and self._regs_shadow[2 + len + 1] == (crc_accum >> 16):
            return True
        else:
            return False


    def firmware_version(self):

        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)
        while self._b.ddb_cip():
            pass
        ver_active = self._b.mdio_read(0x9c02) | (self._b.mdio_read(0x9c03) << 16)
        ver_inactive = self._b.mdio_read(0x9c04) | (self._b.mdio_read(0x9c05) << 16)
        ver_A = self._b.mdio_read(0x9c06) | (self._b.mdio_read(0x9c07) << 16)
        ver_B = self._b.mdio_read(0x9c08) | (self._b.mdio_read(0x9c09) << 16)
        # print("ImageActive:{:#x}, ImageInactive:{:#x}".format(ver_active, ver_inactive))
        print("ImageActive:{:#x}, ImageInactive:{:#x},ImageA:{:#x}, ImageB:{:#x}".format(ver_active, ver_inactive,ver_A,ver_B))
        return ver_active, ver_inactive, ver_A, ver_B  # actived image, inactived image

    def get_release_str(self, release):
        if 0 == release or 0xffffffff == release:
            return 'INVALID'
        customer = (release >> 28) & 0xf
        major = (release >> 24) & 0xf
        minor = (release >> 16) & 0xff
        build = (release >> 8) & 0xff
        little = (release >> 0) & 0xff
        release_str = "{}.{}.{}.{}.{}".format(customer, major, minor, build, little)
        return release_str

    def ver_info(self):
        results = {}
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)
        while self._b.ddb_cip():
            pass
        ver_active = self._b.mdio_read(0x9c02) | (self._b.mdio_read(0x9c03) << 16)
        ver_inactive = self._b.mdio_read(0x9c04) | (self._b.mdio_read(0x9c05) << 16)
        active_img = self._b.mdio_read(0x9c0A)
        ver_A = self._b.mdio_read(0x9c06) | (self._b.mdio_read(0x9c07) << 16)
        ver_B = self._b.mdio_read(0x9c08) | (self._b.mdio_read(0x9c09) << 16)

        results['image_A'] = {'ver': ver_A if ver_A != 0xffffffff else 'INVALID',
                              'ver_hex': "{:#010x}".format(ver_A) if ver_A != 0xffffffff else "INVALID",
                              'release': self.get_release_str(ver_A),
                              'active': active_img == 0}
        results['image_B'] = {'ver': ver_B if ver_B != 0xffffffff else 'INVALID',
                              'ver_hex': "{:#010x}".format(ver_B) if ver_B != 0xffffffff else "INVALID",
                              'release': self.get_release_str(ver_B),
                              'active': active_img == 1}
        # if active_img == 0:
        #     results['image_A'] = {'ver': ver_A if ver_A != 0xffffffff else 'INVALID',
        #                           'ver_hex': "{:#010x}".format(ver_A) if ver_A != 0xffffffff else "INVALID",
        #                           'release': self.get_release_str(ver_A),
        #                           'active': active_img == 0}
        #     results['image_B'] = {'ver': ver_B if ver_B != 0xffffffff else 'INVALID',
        #                           'ver_hex': "{:#010x}".format(ver_B) if ver_B != 0xffffffff else "INVALID",
        #                           'release': self.get_release_str(ver_B),
        #                           'active': active_img == 1}
        #
        # else:
        #     results['image_B'] = {'ver': ver_B if ver_B!=0xffffffff else 'INVALID',
        #                           'ver_hex': "{:#010x}".format(ver_B) if ver_B != 0xffffffff else "INVALID",
        #                           'release': self.get_release_str(ver_B),
        #                             'active': active_img == 1}
        #     results['image_A'] = {'ver': ver_A if ver_A!=0xffffffff else 'INVALID',
        #                           'ver_hex': "{:#010x}".format(ver_A) if ver_A != 0xffffffff else "INVALID",
        #                           'release': self.get_release_str(ver_A),
        #                             'active': active_img == 0}
        return results

    def upgrade_start(self):
        while not self.idle():
            pass
        self.regw(0x9c02, 0x01)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)
        while self.cip():
            pass

    def upgrade_complete(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x03)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)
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
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)
        while self.cip():
            pass

    def run_image_a(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x04)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

    def run_image_b(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x05)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

    def commit_image_a(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x06)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

        while self.cip():
            pass

    def commit_image_b(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x07)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

        while self.cip():
            pass

    def copy_image(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x0a)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

        while self.cip():
            pass

    @property
    def download_address(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x09)
        self.regw(0x9c01, 1)
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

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
        self.regw(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f0c)

        while self.cip():
            pass


    def mem_erase(self, addr):  # erase slave mcu_flash

        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x10)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_write(self, addr, data):  # write slave mcu_flash
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x11)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        for i in range(len(data) // 2):
            self._b.mdio_write(0x9c05 + i, struct.unpack('<H', data[i * 2:i * 2 + 2])[0])
        self._b.mdio_write(0x9c01, 3 + len(data) // 2)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_copy(self):  # copy_image
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x12)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_read(self, addr, len): # len: register numbers

        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x13)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, len)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.extend(struct.pack('<H', self._b.mdio_read(0x9c02 + i)))
        return data
      
    def mem_reset(self):
        while not self.idle():
            pass

        self.regw(0x9c02, 0x14)
        self.regw(0x9c01, 1)
        self.crc_insert()
        self.regw(0x9c00, 0x0f06)

        # while not self._b.ddb_idle():
        #     pass
        # self._b.mdio_write(0x9c02, 0x14)
        # self._b.mdio_write(0x9c01, 1)
        # self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        # # while self._b.ddb_cip():
        # #     pass

    def mem_crc32(self, addr, len):

        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x15)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, len & 0xffff)
        self._b.mdio_write(0x9c06, len >> 16)
        self._b.mdio_write(0x9c01, 5)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass
        data = self._b.mdio_read(0x9c02) | self._b.mdio_read(0x9c03) << 16
        return data

    def mem_mass_erase(self, bank_id=1):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x16)
        self._b.mdio_write(0x9c03, bank_id)  # erase flash bank B: 0x20000 - 0x40000
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, Broker.FORWARD_DDB_FLAG | 0x0f06)
        while self._b.ddb_cip():
            pass    
    
    def mem_mass_erase_bank_b(self):
        self.mem_mass_erase(1) # 0:bank A (0x0 - 0x20000), 1:bank B (0x20000 - 0x40000)

    def mem_page_erase_bank_b(self):
        addr = Flash.INACTIVE_IMAGE_BASE # image B start addr = 0x80000, total 64 pages
        for i in range(0, 64):
            self.mem_erase(addr)     
            addr += Flash.MCU_FLASH_PAGE_SIZE 
            print('i=', i)
            time.sleep(0.01)

    def read_msa(self, addr):
        return self.regr(addr)

    def write_msa(self, addr, val):
        if addr == 0x9c00:
            print('can not write DDB_BASEADDR 0x9C00!')
            return
        self.regw(addr, val)
        return

    def boot_slave(self):
        slave_resetn = DPin(self._b, 'INNER_RST2')
        slave_resetn.state = 0
        time.sleep(1)
        slave_resetn.state = 1
        # time.sleep(0.01)
        ret = self.regr_dld(8, 24)
        print(ret)
        self.regw_dld(0x07, b'\x0E\x06\x45\x00\x00\x00\x00\x00\xb5')