import struct
import time
from .broker import Broker
from .crc32 import CRC32
from .version import Version
from .canopus import Canopus

class Flash:
    # bin format
    NPSBF_BLOCK_SIZE = 0x100  #256
    # mcu-flash
    INACTIVE_IMAGE_BASE = 0x80000
    MAX_MAIN_CODE_SIZE = 0x78000 # 60*8k=480k=0x78000 the old is 0x1d800: 118k
    MAX_MAIN_CODE_ADDR = MAX_MAIN_CODE_SIZE + INACTIVE_IMAGE_BASE # 0xf8000, the old is 0x3d800
    VERSION_BASE_ADDR = 0x1e4   # 0x1ec -0x8
    K1B0_ADDR = 0x0007FFC0
    K2B0_ADDR = 0x0007FFC8
    K1B1_ADDR = 0x000FFFC0
    K2B1_ADDR = 0x000FFFC8
    USTATE_ADDR = 0x0007A000
    ACTIVE_RUN_FLAG_ADDR = 0x7C010
    ACTIVE_COMMIT_FLAG_ADDR = 0x7C018
    ACTIVE_VALID_FLAG_ADDR = 0x7C020
    INACTIVE_RUN_FLAG_ADDR = 0xFC010
    INACTIVE_COMMIT_FLAG_ADDR = 0xFC018
    INACTIVE_VALID_FLAG_ADDR = 0xFC020

    B0_KERNEL_DLD_TIMEOUT_ADDR = 0x000FFFD8
    B1_KERNEL_DLD_TIMEOUT_ADDR = 0x0007FFD8

    RUNNING_VALUE = 0x1234abcd
    COMMITED_VALUE = 0xabcd1234
    STA_VALID_VALUE = 0x5aa5cdef

    FEECON1_ADDR = 0x40048038
    SIGNATURE_START_ADDR = 0x1ffc
    SIGNATURE_END_ADDR = 0x2000
    SIGNATURE_ADDR_STR = '0x0000000000001ffc'
    SLAVE_FW_BIN_TAIL_LEN = 0x10

    # ex-flash(s25fl064)
    PAGE_SIZE = 256
    PAGE_COUNT = 4 * 4 * 2 * 1024
    SECTOR_SIZE = 4 * 1024
    SECTOR_COUNT = 2 * 1024
    SIZE = SECTOR_SIZE * SECTOR_COUNT

    MCU_FLASH_PAGE_SIZE = 2048

    DSP_FW_START_ADDR = 0x0             # 0x0 - 0x200000
    DSP_FW_START_ADDR_2ND = 0x200000    # OLD is 0x600000 - 0x800000

    MSA_UPGRADE_FLAGS_ADDR = 0x440000

    CFG_FLAGS_ADDR = 0x441000

    NVR1_2_TABLE_START_ADDR = 0x442000 # 0x307000
    NVR3_4_TABLE_START_ADDR = 0x442100 # 0x307100

    NVR_FLAGS_ADDR = 0x443000
    NVR_DATA_CRC = NVR_FLAGS_ADDR + 0   # old is 0x307200
    NVR_DATA_FLAG = NVR_DATA_CRC + 4    # old is 0x307204
    NVR_DLD_FLAG_VAL = 0x5a

    VENDOR_NVR_ADDR = 0x444000
    USER_NVR_ADDR = 0x445000
    USER_NVR_PASSWORD_ADDR = 0x446000

    VENDOR_NVR_PASSWORD_VALUE = 0x87654321
    USER_NVR_PASSWORD_DEFAULT_VALUE = 0x01011100

    CFG_START_ADDR_COMMON = 0x500000
    CFG_START_ADDR_200G_QPSK = 0x501000
    CFG_START_ADDR_16QAM_PS = 0x502000
    CFG_START_ADDR_100G_QPSK = 0x503000
    CFG_START_ADDR_400G_16QAM = 0x504000
    CFG_START_ADDR_400ZR = 0x505000
    CFG_START_ADDR_200G_16QAM = 0x506000
    CFG_START_ADDR_400G_16QAM_PS = 0x507000

    # new cfg-canopus
    CFG_ADDR_COMMON = 0x500000 +0x3000      # common parameters, 1 sectors, from 0x500000 ~ 0x501000
    CFG_ADDR_C_200G_QPSK = 0x501000 +0x3000   # Canopus_200G_QPSK, 1 sectors, from 0x501000 ~ 0x502000
    CFG_ADDR_C_16QAM_PS = 0x502000 +0x3000    # Canopus_16QAM_PS, 1 sectors, from 0x502000 ~ 0x503000
    CFG_ADDR_C_400G_16QAM_SDFEC = 0x503000 +0x3000
    CFG_ADDR_C_400G_16QAMps_67Gbd = 0x504000 +0x3000
    CFG_ADDR_C_400G_16QAMps_69Gbd = 0x505000 +0x3000
    CFG_ADDR_C_400G_16QAM_ZR = 0x506000 +0x3000
    CFG_ADDR_C_400G_16QAM_ZR_Plus = 0x507000 +0x3000
    #new cfg-deneb
    CFG_ADDR_D_400G_16QAM_ZR = 0x508000 +0x3000            # Deneb_400G_16QAM_ZR, 1 sectors, from 0x508000 ~ 0x509000
    CFG_ADDR_D_100G_QPSK_OpenZR_Plus = 0x509000 +0x3000    # Deneb_100G_QPSK_OpenZR+, 1 sectors, from 0x509000 ~ 0x50A000
    CFG_ADDR_D_200G_QPSK_OpenZR_Plus = 0x50A000 +0x3000
    CFG_ADDR_D_300G_8QAM_OpenZR_Plus = 0x50B000 +0x3000
    CFG_ADDR_D_400G_16QAM_OpenZR_Plus = 0x50C000 +0x3000
    CFG_ADDR_D_100G_QPSK_OpenRoadm = 0x50D000 +0x3000
    CFG_ADDR_D_200G_16QAM_OpenRoadm = 0x50E000 +0x3000
    CFG_ADDR_D_200G_QPSK_OpenRoadm = 0x50F000 +0x3000
    CFG_ADDR_D_300G_8QAM_OpenRoadm = 0x510000 +0x3000
    CFG_ADDR_D_400G_16QAM_OpenRoadm = 0x511000 +0x3000

    LOG_DATA_BASE = 0x00780000
    LOG_DATA_SIZE = 0x80000
    LOG_INDEX_BASE = 0x00788000
    LOG_BOOT_COUNT = 0x00789000

    # availModes = [
    #     # ('200G-16QAM-PS', CFG_START_ADDR_16QAM_PS, Canopus.DSP_MODE_16QAM_PS),
    #     ('16QAM-PS', CFG_START_ADDR_16QAM_PS, Canopus.DSP_MODE_16QAM_PS),      #   200G-16QAM-PS
    #     ('200G-QPSK', CFG_START_ADDR_200G_QPSK, Canopus.DSP_MODE_200G_QPSK),
    #     # ('100G-QPSK', CFG_START_ADDR_100G_QPSK, Canopus.DSP_MODE_100G_QPSK),
    #     # ('400G-16QAM', CFG_START_ADDR_400G_16QAM, Canopus.DSP_MODE_400G_16QAM),
    #     # ('400ZR', CFG_START_ADDR_400ZR, Canopus.DSP_MODE_400ZR),
    #     # ('200G-16QAM', CFG_START_ADDR_200G_16QAM, Canopus.DSP_MODE_200G_16QAM),
    # ]
    availModes = [
        #old format
        # ('16QAM-PS', CFG_START_ADDR_16QAM_PS, Canopus.DSP_MODE_16QAM_PS),      #   200G-16QAM-PS
        # ('200G-QPSK', CFG_START_ADDR_200G_QPSK, Canopus.DSP_MODE_200G_QPSK),
        #new format
        ('C_200G_QPSK_HP',              CFG_ADDR_C_200G_QPSK,               Canopus.CANOPUS_MODE_200G_QPSK),
        ('C_16QAM_PS',                  CFG_ADDR_C_16QAM_PS,                Canopus.CANOPUS_MODE_16QAM_PS),      #   200G-16QAM-PS
        # ('C_400G_16QAM_SDFEC',          CFG_ADDR_C_400G_16QAM_SDFEC,        Canopus.CANOPUS_MODE_400G_16QAM_SDFEC),
        # ('C_400G_16QAMps_67G',          CFG_ADDR_C_400G_16QAMps_67Gbd,      Canopus.CANOPUS_MODE_400G_16QAMps_67Gbd),
        # ('C_400G_16QAMps_69G',          CFG_ADDR_C_400G_16QAMps_69Gbd,      Canopus.CANOPUS_MODE_400G_16QAMps_69Gbd),
        # ('C_400G_16QAM_ZR',             CFG_ADDR_C_400G_16QAM_ZR,           Canopus.CANOPUS_MODE_400G_16QAM_ZR),
        # ('C_400G_16QAM_ZR_Plus',        CFG_ADDR_C_400G_16QAM_ZR_Plus,      Canopus.CANOPUS_MODE_400G_16QAM_ZR_Plus),
        #
        # ('D_400G_16QAM_ZR',             CFG_ADDR_D_400G_16QAM_ZR,           Canopus.DENEB_MODE_400G_16QAM_ZR),
        # ('D_100G_QPSK_OpenZR_Plus',     CFG_ADDR_D_100G_QPSK_OpenZR_Plus,   Canopus.DENEB_MODE_100G_QPSK_OpenZR_Plus),
        # ('D_200G_QPSK_OpenZR_Plus',     CFG_ADDR_D_200G_QPSK_OpenZR_Plus,   Canopus.DENEB_MODE_200G_QPSK_OpenZR_Plus),
        # ('D_300G_8QAM_OpenZR_Plus',     CFG_ADDR_D_300G_8QAM_OpenZR_Plus,   Canopus.DENEB_MODE_300G_8QAM_OpenZR_Plus),
        # ('D_400G_16QAM_OpenZR_Plus',    CFG_ADDR_D_400G_16QAM_OpenZR_Plus,  Canopus.DENEB_MODE_400G_16QAM_OpenZR_Plus),
        # ('D_100G_QPSK_OpenRoadm',       CFG_ADDR_D_100G_QPSK_OpenRoadm,     Canopus.DENEB_MODE_100G_QPSK_OpenRoadm),
        # ('D_200G_16QAM_OpenRoadm',      CFG_ADDR_D_200G_16QAM_OpenRoadm,    Canopus.DENEB_MODE_200G_16QAM_OpenRoadm),
        # ('D_200G_QPSK_OpenRoadm',       CFG_ADDR_D_200G_QPSK_OpenRoadm,     Canopus.DENEB_MODE_200G_QPSK_OpenRoadm),
        # ('D_300G_8QAM_OpenRoadm',       CFG_ADDR_D_300G_8QAM_OpenRoadm,     Canopus.DENEB_MODE_300G_8QAM_OpenRoadm),
        # ('D_400G_16QAM_OpenRoadm',      CFG_ADDR_D_400G_16QAM_OpenRoadm,    Canopus.DENEB_MODE_400G_16QAM_OpenRoadm),

    ]
    def __init__(self, broker):
        self._b = broker

    @property
    def id(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.append(self._b.mdio_read(0x9c02 + i))
        return ''.join(format(b, '02x') for b in data)

    # flash.erase_sector(startAddr // self.SECTOR_SIZE)
    # flash.erase_sector(0x304) # clear user NVR password
    # flash.erase_sector(0) # erase dsp image A
    # flash.erase_sector(0x600) erase dsp image B
    def erase_sector(self, sec):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, sec)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def read(self, addr, len):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr//self.PAGE_SIZE)
        self._b.mdio_write(0x9c04, len)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        data = ''
        for i in range(len):
            r = self._b.mdio_read(0x9c02 + i)
            data +=''.join(format(b, '02x') for b in struct.pack('<H', r))
            # data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data

    def rb(self, addr, len):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr//self.PAGE_SIZE)
        self._b.mdio_write(0x9c04, len)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        data = bytearray()
        for i in range(len):
            r = self._b.mdio_read(0x9c02 + i)
            data += struct.pack('<H', r) 
            # data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data


    def program(self, addr, data, bw = False):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, addr//self.PAGE_SIZE)
        length = int(len(data) / 2)
        for i in range(length):
            self._b.mdio_write(0x9c04 + i, (data[2*i + 1] << 8) | data[2*i])
        if len(data) % 2:
            self._b.mdio_write(0x9c04 + length,  data[2*length])
            length += 1
        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def program_from_host(self, addr, length, bw = False):
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, addr//self.PAGE_SIZE)
        # the data from 9c04 is already prepared by outer dcpy function
        length = int(length / 2)
        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0f06)

    def check_dsp_crc(self, image = 0): # 0: Image A, 1: Image B
        while not self._b.ddb_idle():
            pass
        
        run_ver = Version(self._b)        
        print('running FW version = {}\n'.format(hex(run_ver.val['A_image'])))   
        if run_ver.val['A_image'] < 0x20b00:        
            self._b.mdio_write(0x9c02, 0x0d)
            self._b.mdio_write(0x9c01, 1)        
        else:
            self._b.mdio_write(0x9c02, 0x0d)
            self._b.mdio_write(0x9c03, image)
            self._b.mdio_write(0x9c01, 2)   
             
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        
        len = self._b.mdio_read(0x9c01)
        is_ok = self._b.mdio_read(0x9c02)

        val1 = self._b.mdio_read(0x9c03)
        val2 = self._b.mdio_read(0x9c04)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        crc_in_header = struct.unpack('<I', b)[0]

        val1 = self._b.mdio_read(0x9c05)
        val2 = self._b.mdio_read(0x9c06)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        crcAccum = struct.unpack('<I', b)[0]

        if is_ok == 1:
            print('Verification CRC OK, {:08x}'.format(crc_in_header))
        else:
            print('Verification CRC failed, {:08x} {:08x}'.format(crc_in_header, crcAccum))
        return is_ok

    def command(self, cmd, rlen = 0):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c03, len(cmd))
        self._b.mdio_write(0x9c04, rlen)
        if len(cmd) % 2:
            cmd = cmd + b'\x00'
        length = int(len(cmd) / 2)
        for i in range(length):
            self._b.mdio_write(0x9c05 + i, (cmd[2*i + 1] << 8) | cmd[2*i])
        self._b.mdio_write(0x9c01, length + 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        length = self._b.mdio_read(0x9c01)
        data = ''
        for i in range(length):
            data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data

    def task_suspend(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def task_resume(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0A)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    # def nvr_crccal_flgaset(self, val):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c03, val)
    #     self._b.mdio_write(0x9c02, 0x0B)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f06)
    #     while self._b.ddb_cip():
    #         pass

    def nvr_crccal_flgaset(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0B)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def cfg_table_crccal_flgaset(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0c)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def cfg_new_table_crccal_flgaset(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0a)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def wren(self):
        self.command(b'\x06')

    def wrdi(self):
        self.command(b'\x04')

    def ce(self):
        self.command(b'\x60')

    def rst(self):
        self.command(b'\x66\x99')

    @property
    def status(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.append(self._b.mdio_read(0x9c02 + i))
        return ''.join(format(b, '02x') for b in data)

    def mem_erase(self, addr): # erase mcu_flash
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x10)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_write(self, addr, data): # write mcu_flash
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x11)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        for i in range(len(data)//2):
            self._b.mdio_write(0x9c05 + i, struct.unpack('<H', data[i*2:i*2+2])[0])
        self._b.mdio_write(0x9c01, 3 + len(data)//2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_copy(self): # copy active image to inactive image
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x12)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_read(self, addr, len): # read mcu_flash len(uint16) = sizeof BYTE/2
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x13)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, len)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.extend(struct.pack('<H', self._b.mdio_read(0x9c02 + i)))
        return data

    def mem_reset(self): # reset main mcu
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x14)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
    
    def mem_crc32(self, addr, len):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x15)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, len & 0xffff)
        self._b.mdio_write(0x9c06, len >> 16)
        self._b.mdio_write(0x9c01, 5)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02) | self._b.mdio_read(0x9c03) << 16
    
    def erase_sector_16k(self, startAddr):
        i = 0
        while i < 4:
            self.erase_sector(int(startAddr / self.SECTOR_SIZE) + i)
            i += 1

    def erase_sector_4k(self, startAddr):
        self.erase_sector(int(startAddr / self.SECTOR_SIZE))

    def erase_sector_x(self, startAddr, len):
        start_sector = startAddr // self.SECTOR_SIZE
        siz_sectors = (len + self.SECTOR_SIZE - 1) // self.SECTOR_SIZE
        for i in range(0, siz_sectors):    
            print('erase_sector_x', i)            
            self.erase_sector(start_sector + i)
    
    def get_dsp_header(self, image_start_addr):    
        dsp_header_arr = self.rb(image_start_addr, 0x100) 
        dsp_header = {}
        dsp_header['revision'] = struct.unpack('<I', dsp_header_arr[8:12])[0]        
        if dsp_header['revision'] == 0x0 or dsp_header['revision'] == 0x1: 
            # dsp_header['length'] = struct.unpack('>I', dsp_header_arr[0:4])[0]
            # dsp_header['crc'] = struct.unpack('>I', dsp_header_arr[4:8])[0]  
            dsp_header['length'] = struct.unpack('<I', dsp_header_arr[0:4])[0]
            dsp_header['crc'] = struct.unpack('<I', dsp_header_arr[4:8])[0]  
            # dsp_header['is_new_format'] = 0                      
        else:        
            dsp_header['length'] = struct.unpack('<I', dsp_header_arr[0:4])[0]
            dsp_header['crc'] = struct.unpack('<I', dsp_header_arr[4:8])[0]
            # dsp_header['is_new_format'] = 1                                  
        return dsp_header

    def copy_x(self, src, dst, len):
        for i in range(0, (len + self.PAGE_SIZE - 1) // self.PAGE_SIZE):
            print('copy_x', i)
            data = self.rb(src + i * self.PAGE_SIZE, self.PAGE_SIZE)
            self.program(dst + i * self.PAGE_SIZE, data)        
        
    def writeConfigStreamToFlash(self, startAddr, stream):
        totalLen = len(stream)
        # erase config data sector
        # self.erase_sector_4k(startAddr)
        cfgdataSector = int(startAddr/ self.SECTOR_SIZE)
        self.erase_sector(cfgdataSector)
        print("erased CfgData_sector:{:#x}".format(cfgdataSector))
        # erase config data flag sector
        cfgflagSector = int(self.CFG_FLAGS_ADDR / self.SECTOR_SIZE)
        self.erase_sector(cfgflagSector)
        print("erased CfgFlag_sector:{:#x}".format(cfgflagSector))
        addr = startAddr
        i = 0
        while totalLen >= self.PAGE_SIZE:
            sendStream = stream[i * self.PAGE_SIZE : (i+1) * self.PAGE_SIZE]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            i += 1
            totalLen -= self.PAGE_SIZE
            addr += self.PAGE_SIZE
            print("totalLen left %d\r\n" % totalLen)

        if totalLen > 0:
            sendStream = stream[i * self.PAGE_SIZE : (i * self.PAGE_SIZE + totalLen)]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            print("final send %d\r\n" % totalLen)    
        return 0

    def writeNewConfigStreamToFlash(self, startAddr, stream):
        totalLen = len(stream)
        # erase config data sector
        cfgdataSector = int(startAddr/ self.SECTOR_SIZE)
        self.erase_sector(cfgdataSector)
        print("erased CfgData_sector:{:#x}".format(cfgdataSector))
        # erase config data flag sector, disable for debug
        # cfgflagSector = int(self.CFG_FLAGS_ADDR / self.SECTOR_SIZE)
        # self.erase_sector(cfgflagSector)
        # print("erased CfgFlag_sector:{:#x}".format(cfgflagSector))
        addr = startAddr
        i = 0
        while totalLen >= self.PAGE_SIZE:
            sendStream = stream[i * self.PAGE_SIZE : (i+1) * self.PAGE_SIZE]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            i += 1
            totalLen -= self.PAGE_SIZE
            addr += self.PAGE_SIZE
            print("totalLen left %d\r\n" % totalLen)

        if totalLen > 0:
            sendStream = stream[i * self.PAGE_SIZE : (i * self.PAGE_SIZE + totalLen)]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            print("final send %d\r\n" % totalLen)
        return 0

    def mem_mass_erase(self, bank_id = 1):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x16)
        self._b.mdio_write(0x9c03, bank_id)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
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