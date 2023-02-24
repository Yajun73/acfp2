import struct
import time
from .broker import Broker
from .crc32 import CRC32
from .version import Version
from .canopus import Canopus


class Flash:
    # bin format
    NPSBF_HEADER_SIZE = 0x100  # 256
    NPSBF_BLOCK_SIZE = 0x100  # 256
    NPSBF_MAGIC_WORD = 0xACF22021

    # mcu-flash
    MCU_FLASH_PAGE_SIZE = 0x2000
    INACTIVE_IMAGE_BASE = 0x80000
    FW_CODE_PAGE_NUM = 60
    MAX_MAIN_CODE_SIZE = 0x78000  # 60*8k=480k=0x78000 the old is 0x1d800: 118k
    MAX_MAIN_CODE_ADDR = MAX_MAIN_CODE_SIZE + INACTIVE_IMAGE_BASE  # 0xf8000, the old is 0x3d800
    VERSION_BASE_ADDR = 0x1e4  # 0x1ec -0x8
    RESET_HANDLER_ADDR = 0x1ec  # 0x1ec Reset_Handler

    # Last 3rd page allocation in mcu-flash
    ACTIVE_LAST_3rd_PAGE_ADDRESS = 0x0007A000
    INACTIVE_LAST_3rd_PAGE_ADDRESS = 0x000FA000
    PAGE_L3rd_ID_IMAGE_USTATE = 0
    PAGE_L3rd_ID_ID_MAX = 1
    ACTIVE_IMAGE_USTATE_ADDRESS = 0x0007A000  # write addr
    INACTIVE_IMAGE_USTATE_ADDRESS = 0x000FA000  # write addr
    USTATE_ADDR = 0x0007A000 # read addr

    # Last 2nd page allocation in mcu-flash
    PAGE_L2nd_ID_IMAGE_SIZE = 0
    PAGE_L2nd_ID_IMAGE_CRC32 = 1
    PAGE_L2nd_ID_IMAGE_RUNNING = 2
    PAGE_L2nd_ID_IMAGE_COMMIT = 3
    PAGE_L2nd_ID_IMAGE_VALID = 4
    PAGE_L2nd_ID_HW_VERSION = 5
    PAGE_L2nd_ID_ID_MAX = 6

    ACTIVE_LAST_2nd_PAGE_ADDRESS = 0x7C000
    ACTIVE_RUN_FLAG_ADDR = 0x7C010
    ACTIVE_COMMIT_FLAG_ADDR = 0x7C018
    ACTIVE_VALID_FLAG_ADDR = 0x7C020
    ACTIVE_HW_VERSION_ADDRESS = 0x7C028
    ACTIVE_DSP_E_TYPE_ADDRESS = 0x7C030

    INACTIVE_LAST_2nd_PAGE_ADDRESS = 0xFC000
    INACTIVE_RUN_FLAG_ADDR = 0xFC010
    INACTIVE_COMMIT_FLAG_ADDR = 0xFC018
    INACTIVE_VALID_FLAG_ADDR = 0xFC020
    INACTIVE_HW_VERSION_ADDRESS = 0xFC028
    INACTIVE_DSP_E_TYPE_ADDRESS = 0xFC030

    # Last 1st page allocation in mcu-flash
    ACTIVE_LAST_1st_PAGE_ADDRESS = 0x7E000
    INACTIVE_LAST_1st_PAGE_ADDRESS = 0xFE000
    K1B0_ADDR = 0x0007FFC0
    K2B0_ADDR = 0x0007FFC8
    K1B1_ADDR = 0x000FFFC0
    K2B1_ADDR = 0x000FFFC8

    B0_KERNEL_DLD_TIMEOUT_ADDR = 0x000FFFD8
    B1_KERNEL_DLD_TIMEOUT_ADDR = 0x0007FFD8

    RUNNING_VALUE = 0x1234abcd
    COMMITED_VALUE = 0xabcd1234
    STA_VALID_VALUE = 0x5aa5cdef
    KERNEL_DLD_TIMEOUT = 200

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

    DSP_FW_START_ADDR = 0x0  # 0x0 - 0x200000
    DSP_FW_START_ADDR_2ND = 0x200000  # OLD is 0x600000 - 0x800000
    DSP_OHA_OFFSET = 0x183000
    DSP_HEADER_LEN = 0x100
    DSP_ENCRYPT_FLAG_VAL = 0xeeeeeeee

    MSA_UPGRADE_FLAGS_ADDR = 0x440000

    CFG_FLAGS_ADDR = 0x441000

    NVR1_2_TABLE_START_ADDR = 0x442000  # 0x307000
    NVR3_4_TABLE_START_ADDR = 0x442100  # 0x307100

    NVR_FLAGS_ADDR = 0x443000
    NVR_DATA_CRC = NVR_FLAGS_ADDR + 0  # CRC32, 4 BYTE
    NVR_DATA_FLAG = NVR_DATA_CRC + 4  # 1 BYTE
    USERNVR_DATA_CRC = NVR_DATA_FLAG + 1  # CRC16, 2 BYTE
    USERNVR_DATA_LEN = USERNVR_DATA_CRC + 2  # 2 BYTE
    USERNVR_DATA_FLAG = USERNVR_DATA_LEN + 2  # 1 BYTE

    NVR_DLD_FLAG_VAL = 0x5a
    USERNVR_DLD_FLAG_VAL = 0x6a

    VENDOR_NVR_ADDR = 0x444000
    USER_NVR_ADDR = 0x445000
    USER_NVR_PASSWORD_ADDR = 0x446000

    VENDOR_NVR_PASSWORD_VALUE = 0x87654321
    USER_NVR_PASSWORD_DEFAULT_VALUE = 0x01011100

    MODULE_STATUS_BASEADDR = 0x447000  # reserve 1 sector
    MODULE_OPERATION_TIME = MODULE_STATUS_BASEADDR + 0  # MODULE_OPERATION_TIME, offset = 0 len = 2
    MODULE_ALARM_TEMP_DAYS = MODULE_OPERATION_TIME + 2  # MODULE_ALARM_TEMP_DAYS, offset = 2 len = 2
    
    VGA_CALIB_STATUS_BASEADDR = 0x448000
    VGA_CALIB_STAT_BUF_NUM = 4     # total bytes
    VGA_CALIB_STATUS_CHILD_SUM = 0 + VGA_CALIB_STATUS_BASEADDR
    VGA_CALIB_STATUS_PARENT_SUM = VGA_CALIB_STATUS_CHILD_SUM + 2

    # new cfg-canopus
    CFG_ADDR_COMMON = 0x500000  # common parameters, 1 sectors, from 0x500000 ~ 0x501000
    CFG_ADDR_C_200G_QPSK = 0x501000  # Canopus_200G_QPSK, 1 sectors, from 0x501000 ~ 0x502000
    CFG_ADDR_C_200G_16QAM_PS = 0x502000  # Canopus_16QAM_PS, 1 sectors, from 0x502000 ~ 0x503000
    CFG_ADDR_C_400G_16QAM_SDFEC = 0x503000
    CFG_ADDR_C_400G_16QAMps_67Gbd = 0x504000
    CFG_ADDR_C_400G_16QAMps_69Gbd = 0x505000
    CFG_ADDR_C_400G_16QAM_ZR_400GE = 0x506000
    CFG_ADDR_C_400G_16QAM_ZR_4x100GE = 0x507000
    CFG_ADDR_C_300G_16QAMps = 0x512000
    # new cfg-deneb
    CFG_ADDR_D_400G_16QAM_ZR = 0x508000  # Deneb_400G_16QAM_ZR, 1 sectors, from 0x508000 ~ 0x509000
    CFG_ADDR_D_100G_QPSK_OpenZR_Plus = 0x509000  # Deneb_100G_QPSK_OpenZR+, 1 sectors, from 0x509000 ~ 0x50A000
    CFG_ADDR_D_200G_QPSK_OpenZR_Plus = 0x50A000
    CFG_ADDR_D_300G_8QAM_OpenZR_Plus = 0x50B000
    CFG_ADDR_D_400G_16QAM_OpenZR_Plus = 0x50C000
    CFG_ADDR_D_100G_QPSK_OpenRoadm = 0x50D000
    CFG_ADDR_D_200G_16QAM_OpenRoadm = 0x50E000
    CFG_ADDR_D_200G_QPSK_OpenRoadm = 0x50F000
    CFG_ADDR_D_300G_8QAM_OpenRoadm = 0x510000
    CFG_ADDR_D_400G_16QAM_OpenRoadm = 0x511000

    # event log
    LOG_INDEX_BASE = 0x00780000
    LOG_BOOT_COUNT = 0x00781000
    LOG_DATA_BASE = 0x00782000
    LOG_DATA_SIZE = 0x8000

    availModes = [
        # new format
        ('C_200G_QPSK_HP', CFG_ADDR_C_200G_QPSK, Canopus.CANOPUS_MODE_200G_QPSK),
        ('C_200G_16QAM_PS', CFG_ADDR_C_200G_16QAM_PS, Canopus.CANOPUS_MODE_200G_16QAM_PS),  # 200G-16QAM-PS
        ('C_400G_16QAM_SDFEC', CFG_ADDR_C_400G_16QAM_SDFEC, Canopus.CANOPUS_MODE_400G_16QAM_SDFEC),
        ('C_400G_16QAMps_67G', CFG_ADDR_C_400G_16QAMps_67Gbd, Canopus.CANOPUS_MODE_400G_16QAMps_67Gbd),
        ('C_400G_16QAMps_69G', CFG_ADDR_C_400G_16QAMps_69Gbd, Canopus.CANOPUS_MODE_400G_16QAMps_69Gbd),
        ('C_400G_16QAM_ZR_400GE', CFG_ADDR_C_400G_16QAM_ZR_400GE, Canopus.CANOPUS_MODE_400G_16QAM_ZR_400GE),
        ('C_400G_16QAM_ZR_4x100GE', CFG_ADDR_C_400G_16QAM_ZR_4x100GE, Canopus.CANOPUS_MODE_400G_16QAM_ZR_4x100GE),
        ('C_300G_16QAMps', CFG_ADDR_C_300G_16QAMps, Canopus.CANOPUS_MODE_300G_16QAMps),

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

    def erase_sector(self, sec):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, sec)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def read_byte(self, addr, len):  # byte read
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c03, addr >> 16)
        self._b.mdio_write(0x9c04, addr & 0xffff)
        self._b.mdio_write(0x9c05, len)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        data = ''
        for i in range(len):
            r = self._b.mdio_read(0x9c02 + i)
            data += ''.join(format(b, '02x') for b in struct.pack('<H', r))
            # data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data

    def rb2(self, addr, len): # byte read ,return bytearray
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c03, addr >> 16)
        self._b.mdio_write(0x9c04, addr & 0xffff)
        self._b.mdio_write(0x9c05, len)
        self._b.mdio_write(0x9c01, 4)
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

    def rb2_bulk(self, addr, len):
        data = bytearray()
        block_size = 3 * self.PAGE_SIZE
        while len > block_size:  # ddb length: 512, reg[2] ~reg[511]: 510(uint16_t), 1020(uint8_t)(max len),768 =3*self.PAGE_SIZE
            data += self.rb2(addr, block_size)
            # print(data)
            addr += block_size
            len -= block_size
            print("\rRead bulk data length left ({:#x})... ".format(len), end='', flush=True)
        if len > 0:
            data += self.rb2(addr, len)
            print("Read bulk data complete")
            # print(data)
        return data

    def read(self, addr, len):  # page read, addr should be n*256
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr // self.PAGE_SIZE)
        self._b.mdio_write(0x9c04, len)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        data = ''
        for i in range(len):
            r = self._b.mdio_read(0x9c02 + i)
            data += ''.join(format(b, '02x') for b in struct.pack('<H', r))
            # data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data

    def rb(self, addr, len):  # addr should be n*256
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, addr // self.PAGE_SIZE)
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

    def rb_bulk(self, addr, len):  # addr should be n*256
        data = bytearray()
        block_size = 3 * self.PAGE_SIZE
        while len > block_size:  # ddb length: 512, reg[2] ~reg[511]: 510(uint16_t), 1020(uint8_t)(max len),768 =3*self.PAGE_SIZE
            data += self.rb(addr, block_size)
            # print(data)
            addr += block_size
            len -= block_size
            print("\rRead bulk data length left ({:#x})... ".format(len), end='', flush=True)
        if len > 0:
            data += self.rb(addr, len)
            print("Read bulk data complete")
            # print(data)
        return data

    def program(self, addr, data, bw=False):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, addr // self.PAGE_SIZE)
        length = int(len(data) / 2)
        for i in range(length):
            self._b.mdio_write(0x9c04 + i, (data[2 * i + 1] << 8) | data[2 * i])
        if len(data) % 2:
            self._b.mdio_write(0x9c04 + length, data[2 * length])
            length += 1
        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def program_bulk(self, addr, data, bw=False):
        len_data = len(data)
        data_send = bytearray()
        block_size = 3 * self.PAGE_SIZE  # 768 =3*256
        # block_size = self.PAGE_SIZE  # test
        i = 0
        while len_data > block_size:  # 768 =3*self.PAGE_SIZE
            data_send = data[block_size * i: block_size * (i + 1)]
            self.program(addr, data_send)
            addr += block_size
            len_data -= block_size
            i += 1
            print("\rProgram bulk data length left ({:#x})... ".format(len_data), end='', flush=True)
        if len_data > 0:
            data_send = data[block_size * i: block_size * i + len_data]
            self.program(addr, data_send)
            print("Program bulk data complete")

    def program_sw(self, addr, block_data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, addr // self.PAGE_SIZE)
        length = len(block_data) // 2
        data_bigendian = []
        for i in range(length):
            data_bigendian.append(block_data[2 * i + 1])
            data_bigendian.append(block_data[2 * i])

        self._b.mdio_sw(0x9c04, data_bigendian)

        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def program_bulk_sw(self, addr, data):
        len_data = len(data)
        block_size = self.PAGE_SIZE  # sw only support 256 bytes block
        i = 0
        total_block_num = len_data // block_size
        while len_data > block_size:  # 768 =3*self.PAGE_SIZE
            data_send = data[block_size * i: block_size * (i + 1)]
            self.program_sw(addr, data_send)
            addr += block_size
            len_data -= block_size
            i += 1
            print("\rProgram bulk data ({:05d}/{:05d})... ".format(i, total_block_num), end='', flush=True)
        if len_data > 0:
            data_send = data[block_size * i: block_size * i + len_data]
            self.program_sw(addr, data_send)
            print("Program bulk data complete")

    def program_from_host(self, addr, length, bw=False):
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, addr // self.PAGE_SIZE)
        # the data from 9c04 is already prepared by outer dcpy function
        length = int(length / 2)
        self._b.mdio_write(0x9c01, length + 2)
        self._b.mdio_write(0x9c00, 0x0f06)

    def check_dsp_crc(self, image=0):  # 0: Image A, 1: Image B
        while not self._b.ddb_idle():
            pass

        # run_ver = Version(self._b)        
        # print('running FW version = {}\n'.format(hex(run_ver.val['A_image'])))   
        # if run_ver.val['A_image'] < 0x20b00:        
        #     self._b.mdio_write(0x9c02, 0x0d)
        #     self._b.mdio_write(0x9c01, 1)        
        # else:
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

    def command(self, cmd, rlen=0):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c03, len(cmd))
        self._b.mdio_write(0x9c04, rlen)
        if len(cmd) % 2:
            cmd = cmd + b'\x00'
        length = int(len(cmd) / 2)
        for i in range(length):
            self._b.mdio_write(0x9c05 + i, (cmd[2 * i + 1] << 8) | cmd[2 * i])
        self._b.mdio_write(0x9c01, length + 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass
        length = self._b.mdio_read(0x9c01)
        data = ''
        for i in range(length):
            data = data + format(self._b.mdio_read(0x9c02 + i), '04x')
        return data

    # def task_suspend(self):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x09)
    #     self._b.mdio_write(0x9c01, 1)
    #     self._b.mdio_write(0x9c00, 0x0f06)
    #     while self._b.ddb_cip():
    #         pass

    # def task_resume(self):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0A)
    #     self._b.mdio_write(0x9c01, 1)
    #     self._b.mdio_write(0x9c00, 0x0f06)
    #     while self._b.ddb_cip():
    #         pass

    # def nvr_crccal_flgaset(self):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0B)
    #     self._b.mdio_write(0x9c01, 1)
    #     self._b.mdio_write(0x9c00, 0x0f06)
    #     while self._b.ddb_cip():
    #         pass

    def cfg_new_table_crccal_flg_set(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0a)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def cfg_new_table_crccal_flg_clear(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0a)
        self._b.mdio_write(0x9c03, 0xff)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def nvr_dld_flg_set(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0B)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def nvr_crccal_flg_write(self, flag, crc):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0b)
        self._b.mdio_write(0x9c03, flag)
        self._b.mdio_write(0x9c04, crc & 0xffff)  # Little endian
        self._b.mdio_write(0x9c05, (crc >> 16) & 0xffff)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def nvr_crccal_flg_clear(self):
        self.nvr_crccal_flg_write(0xff, 0xffffffff)

    def usernvr_dld_flg_set(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0c)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def user_nvr_crccal_flg_write(self, flag, len_data, crc16):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0c)
        self._b.mdio_write(0x9c03, flag)
        self._b.mdio_write(0x9c04, len_data & 0xffff)  # Little endian
        self._b.mdio_write(0x9c05, crc16 & 0xffff)  # Little endian
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def user_nvr_crccal_flg_clear(self):
        self.user_nvr_crccal_flg_write(0xff, 0xff, 0xffffffff)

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

    def mem_erase(self, addr):  # erase mcu_flash
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x10)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_write(self, addr, data):  # write mcu_flash, note 410 only support 64bits write(8bytes)
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x11)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        for i in range(len(data) // 2):
            self._b.mdio_write(0x9c05 + i, struct.unpack('<H', data[i * 2:i * 2 + 2])[0])
        self._b.mdio_write(0x9c01, 3 + len(data) // 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_copy(self):  # copy active image to inactive image
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x12)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_read(self, addr, len):  # read mcu_flash len(uint16) = sizeof BYTE/2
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

    def mem_reset(self):  # reset main mcu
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
        dsp_header['length'] = struct.unpack('<I', dsp_header_arr[0:4])[0]
        dsp_header['crc'] = struct.unpack('<I', dsp_header_arr[4:8])[0]
        dsp_header['encrypt_flag'] = struct.unpack('<I', dsp_header_arr[12:16])[0]  # added in revision>=2
        # if dsp_header['revision'] >= 0x0 or dsp_header['revision'] == 0x1:
        #     # dsp_header['length'] = struct.unpack('>I', dsp_header_arr[0:4])[0]
        #     # dsp_header['crc'] = struct.unpack('>I', dsp_header_arr[4:8])[0]
        #     dsp_header['length'] = struct.unpack('<I', dsp_header_arr[0:4])[0]
        #     dsp_header['crc'] = struct.unpack('<I', dsp_header_arr[4:8])[0]
        #     # dsp_header['is_new_format'] = 0
        # else:
        #     dsp_header['length'] = struct.unpack('<I', dsp_header_arr[0:4])[0]
        #     dsp_header['crc'] = struct.unpack('<I', dsp_header_arr[4:8])[0]
        #     # dsp_header['is_new_format'] = 1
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
        cfgdataSector = int(startAddr / self.SECTOR_SIZE)
        self.erase_sector(cfgdataSector)
        print("erased CfgData_sector:{:#x}".format(cfgdataSector))
        # erase config data flag sector
        cfgflagSector = int(self.CFG_FLAGS_ADDR / self.SECTOR_SIZE)
        self.erase_sector(cfgflagSector)
        print("erased CfgFlag_sector:{:#x}".format(cfgflagSector))
        addr = startAddr
        i = 0
        while totalLen >= self.PAGE_SIZE:
            sendStream = stream[i * self.PAGE_SIZE: (i + 1) * self.PAGE_SIZE]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            i += 1
            totalLen -= self.PAGE_SIZE
            addr += self.PAGE_SIZE
            print("totalLen left %d\r\n" % totalLen)

        if totalLen > 0:
            sendStream = stream[i * self.PAGE_SIZE: (i * self.PAGE_SIZE + totalLen)]
            print("sendStream:", sendStream)
            self.program(addr, sendStream)
            print("final send %d\r\n" % totalLen)
        return 0

    def writeNewConfigStreamToFlash(self, startAddr, stream):
        totalLen = len(stream)
        # erase config data sector
        cfgdataSector = int(startAddr / self.SECTOR_SIZE)
        self.erase_sector(cfgdataSector)
        print("erased CfgData_sector:{:#x}".format(cfgdataSector))
        # erase config data flag sector, disable for debug
        # cfgflagSector = int(self.CFG_FLAGS_ADDR / self.SECTOR_SIZE)
        # self.erase_sector(cfgflagSector)
        # print("erased CfgFlag_sector:{:#x}".format(cfgflagSector))
        addr = startAddr
        i = 0
        while totalLen >= self.PAGE_SIZE:
            sendStream = stream[i * self.PAGE_SIZE: (i + 1) * self.PAGE_SIZE]
            # print("sendStream:", sendStream)
            self.program(addr, sendStream)
            i += 1
            totalLen -= self.PAGE_SIZE
            addr += self.PAGE_SIZE
            print("totalLen left {}".format(totalLen))

        if totalLen > 0:
            sendStream = stream[i * self.PAGE_SIZE: (i * self.PAGE_SIZE + totalLen)]
            # print("sendStream:", sendStream)
            self.program(addr, sendStream)
            print("final send {}".format(totalLen))
        return 0

    def mem_mass_erase(self, bank_id=1):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x16)
        self._b.mdio_write(0x9c03, bank_id)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def mem_mass_erase_bank_b(self):
        self.mem_mass_erase(1)  # 0:bank A (0x0 - 0x20000), 1:bank B (0x20000 - 0x40000)

    def mem_page_erase_bank_b(self):
        addr = Flash.INACTIVE_IMAGE_BASE
        for i in range(0, Flash.FW_CODE_PAGE_NUM):  # Image B: 0 - 59 page
            self.mem_erase(addr)
            addr += Flash.MCU_FLASH_PAGE_SIZE
            print('i=', i)
            time.sleep(0.01)

    def read_user_password(self):
        bs = self.rb(Flash.USER_NVR_PASSWORD_ADDR, 4)
        pwd_inflash = struct.unpack('<I', bs)[0]
        if 0xffffffff == pwd_inflash:
            return Flash.USER_NVR_PASSWORD_DEFAULT_VALUE
        return pwd_inflash

    def enter_usernvr_password(self):
        self._b.enter_user_password(self.read_user_password())
        time.sleep(2)
        if self._b.mdio_read(0x9000) & 0x1:
            print("user password verified successfully")
        else:
            print("password unknown error")

    @property
    def hw_version_id(self):
        id = struct.unpack('<q', self.mem_read(Flash.ACTIVE_HW_VERSION_ADDRESS, 4))[0]
        return id

    @hw_version_id.setter
    def hw_version_id(self, id):
        self.write_flash_page_item(Flash.ACTIVE_LAST_2nd_PAGE_ADDRESS, Flash.PAGE_L2nd_ID_HW_VERSION, id,
                                   Flash.PAGE_L2nd_ID_ID_MAX)

    def write_flash_page_item(self, page_base_addr, item_id, item_val, max_id):
        item_arr = []
        item_arr_bytearray = []
        for i in range(max_id):
            item_arr.append(struct.unpack('<q', self.mem_read(page_base_addr + i * 8, 4))[0])
            item_arr_bytearray.append(self.mem_read(page_base_addr + i * 8, 4))
        # print(item_arr)
        # print(item_arr_bytearray)
        self.mem_erase(page_base_addr)

        for i in range(max_id):
            if item_id == i:
                self.mem_write(page_base_addr + i * 8, struct.pack('<q', item_val))
            else:
                self.mem_write(page_base_addr + i * 8, item_arr_bytearray[i])

    def operation_days(self):
        operation_days = struct.unpack('<H', self.rb2(Flash.MODULE_OPERATION_TIME, 2))[0]
        return operation_days

    def overtemp_days(self):
        overtemp_days = struct.unpack('<H', self.rb2(Flash.MODULE_ALARM_TEMP_DAYS, 2))[0]
        return overtemp_days

    def record_vga_calib_log(self,status, vga_type, dsp_mode):  # status:1:Done, 0:none
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0xf)
        self._b.mdio_write(0x9c03, status)
        self._b.mdio_write(0x9c04, vga_type)
        self._b.mdio_write(0x9c05, dsp_mode)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f06)
        while self._b.ddb_cip():
            pass

    def clear_vga_calib_flag(self):
        self.erase_sector(self.VGA_CALIB_STATUS_BASEADDR//self.SECTOR_SIZE)

    def vga_status_child(self):
        status = struct.unpack('<H', self.rb2(Flash.VGA_CALIB_STATUS_CHILD_SUM, 2))[0]
        info={}
        if 0xffff == status:
            return status,"non-initialized"
        for mode in self.availModes:
            if 1<< mode[2] & status:
                info[mode[0]] = "Done"
            else:
                info[mode[0]] = "None"

        return status,info

    def vga_status_parent(self):
        status = struct.unpack('<H', self.rb2(Flash.VGA_CALIB_STATUS_PARENT_SUM, 2))[0]
        info={}
        if 0xffff == status:
            return status,"non-initialized"
        for mode in self.availModes:
            if 1<< mode[2] & status:
                info[mode[0]] = "Done"
            else:
                info[mode[0]] = "None"

        return status,info

    def vga_status(self):
        ret = {}
        ret['child'] = self.vga_status_child()
        ret['parent'] = self.vga_status_parent()
        return ret

