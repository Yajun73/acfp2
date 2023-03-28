import serial
import time
import sys
import struct
import ctypes


class Broker(serial.Serial):
    DDB_BASEADDR = 0x9C00
    DDB_SIZE = 0x200
    CDB_BASEADDR = 0xAC00
    CDB_SIZE = 0x400
    BULK_DATA_VR_BASEADDR = 0xBC00
    BULK_DATA_SIZE = 0x200
    BULK1_DATA_VR_BASEADDR = 0xBE00
    BULK1_DATA_SIZE = 0x200

    LITTLE_ENDIAN = 0
    BIG_ENDIAN = 1

    WAIT_REGISTER_TIMEOUT = 0xFFFFFFFF

    DDB_STATUS_IDLE = 0x00
    DDB_STATUS_CMD_COMPLETED_SUCCEED = 0x01
    DDB_STATUS_CMD_IN_PROGRESS = 0x02

    DDB_IDLE_MESSAGE_READY_FOR_HOST_CMD = 0x01
    DDB_CCS_MESSAGE_NO_SPECIFIC_MSG = 0x01
    DDB_CIP_MESSAGE_CMD_EXEC = 0x03

    FORWARD_DDB_FLAG = (1 << 15)
    HOST_EG_POLARITY_V1 = 251 #decided by hardware -version 0b11111011
    HOST_ING_POLARITY_V1 = 153 #decided by hardware - version 0b10011001
    HOST_EG_DSP2CON_V1 = [0, 1, 2, 3, 5, 4, 7, 6] #idx: dsp_TXDATA_PIN_NUM, val: con_TX_PIN_NUM
    HOST_EG_CON2DSP_V1 = [0, 1, 2, 3, 5, 4, 7, 6] # idx: con_TX_PIN_NUM, val: dsp_TXDATA_PIN_NUM
    HOST_ING_DSP2CON_V1 = [1, 0, 2, 3, 4, 5, 7, 6] # idx: dsp_RXDATA_PIN_NUM, val: con_RX_PIN_NUM
    HOST_ING_CON2DSP_V1 = [1, 0, 2, 3, 4, 5, 7, 6] # idx: con_RX_PIN_NUM, val: dsp_RXDATA_PIN_NUM
    FAULT_B01E_INFO = {
        1: "FAULT_CRC_CHECKSUM",
        5: "FAULT_POWER_SUPPLY",
        6: "FAULT_FLASH_INIT",
        7:"FAULT_DSP_JUN_TEMP",
        8: "FAULT_LASER_TEMP",
        9: "FAULT_CASE_TEMP",
        10:"FAULT_DSP_VCC",
        11: "FAULT_CDM_TEC",
        15:"FAULT_OTHER",
    }
    FAULT_OTHER_INFO = {
        1: "FAULT_OTHER_I2C",
        2: "FAULT_OTHER_SPI",
        3: "FAULT_OTHER_UART",
        4: "FAULT_OTHER_LTC_RW",
        5: "FAULT_OTHER_RSVD5",
        6: "FAULT_OTHER_RSVD6",
        7: "FAULT_OTHER_RSVD7",
        8: "FAULT_OTHER_UART_ITLA",
        9: "FAULT_OTHER_CDM_REGW",
        10: "FAULT_OTHER_RSVD10",
        11: "FAULT_OTHER_IMC",
        12: "FAULT_OTHER_INVALID_DSP_FW",
    }

    def is_ddb(self, addr):
        return (addr >= self.DDB_BASEADDR) and (addr < self.DDB_BASEADDR + self.DDB_SIZE)

    def is_cdb(self, addr):
        return (addr >= self.CDB_BASEADDR) and (addr < self.CDB_BASEADDR + self.CDB_SIZE)

    def is_bulk_data(self, addr):
        return (addr >= self.BULK_DATA_VR_BASEADDR) and (addr < self.BULK_DATA_VR_BASEADDR + self.BULK_DATA_SIZE)

    def __init__(self):
        super(Broker, self).__init__()
        self.baudrate = 115200
        # self.baudrate = 2000000        
        # self.writeTimeout = 0         # kzeng 0602, maybe make module become brick ? hehbtestx

    def b2s(self, bstream):
        return ''.join(format(b, '02x') for b in bstream)

    def s2b(self, string):
        b = bytearray()
        slen = len(string) // 2
        for i in range(slen):
            b.append(int(string[i * 2:i * 2 + 2], 16))
        return b

    def b2le(self, data):
        b = bytearray()
        blen = len(data) // 2
        for i in range(blen):
            b.append(data[i * 2 + 1])
            b.append(data[i * 2])
        return b

    def s2d(self, string):
        data_list=[]
        reg_num = len(string) // 4
        for i in range(reg_num):
            data_list.append(int(string[i * 4:i * 4 + 4], 16))
        return data_list

    def timeout_set(self, time):
        self.timeout = time

    @property
    def mdio_speed(self):
        self.open()
        tx = "*MDS -g\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    @mdio_speed.setter
    def mdio_speed(self, val):
        self.open()
        tx = ("*MDS -s %d\r\n" % val).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # return int(str(rx).split('>')[1].split('\\')[0], 16)

    @property
    def voltage(self):
        self.open()
        tx = "*CFPV -g\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return float(str(rx).split('>')[1].split('\\')[0])

    @voltage.setter
    def voltage(self, vol):
        self.open()
        tx = ("*CFPV -s %s \r\n" % (vol)).encode()
        self.write(tx)
        self.readline()
        self.readline()
        self.close()

    @property
    def current(self):
        self.open()
        tx = "*CFPI -g\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return float(str(rx).split('>')[1].split('\\')[0])

    def mdio_read(self, addr):
        self.open()
        tx = ("*MDIO -g %s\r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    def mdio_read_bit(self, addr, idx):  # idx: 0~15
        return (self.mdio_read(addr) >> idx) & 0b1

    def mdio_read_hex(self, addr):
        self.open()
        tx = ("*MDIO -g %s\r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return hex(int(str(rx).split('>')[1].split('\\')[0], 16))

    def mdio_read_bitx(self,addr, bit_end, bit_start):
        val = self.mdio_read(addr)
        mask = self.get_mask(bit_end, bit_start)
        return val & mask

    def mdio_read_bin(self, addr):
        self.open()
        tx = ("*MDIO -g %s\r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return bin(int(str(rx).split('>')[1].split('\\')[0], 16))

    def mdio_sr(self, addr, len):
        self.open()
        tx = ("*MDIR -g %s %d\r\n" % (hex(addr), len)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # status = int(str(rx).split('>')[0].split(';')[0].split('$')[1], 16)
        data = str(rx).split('>')[1].split('\\')[0]
        # return status, self.s2b(data), self.s2d(data)
        return self.s2d(data)

    def mdio_sw(self, addr, data):
        self.open()
        blen = len(data) // 2
        tx = ("*MDIR -s %s %d %s\r\n" % (hex(addr), blen, self.b2s(data))).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        status = int(str(rx).split('>')[0].split(';')[0].split('$')[1], 16)
        return status

    def mdio_sr_loop(self,start_addr, reg_len, loopnum=1, delay=0):
        self.open()
        tx = ("*MDIO1 -g %s %d %d %d\r\n" % (hex(start_addr), reg_len, loopnum, delay)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # status = int(str(rx).split('>')[0].split(';')[0].split('$')[1], 16)
        data = str(rx).split('>')[1].split('\\')[0].split(',')
        # print(data)
        return self.s2d(data[0]), self.s2d(data[1])

    def mdio_sr_multiword_loop(self,start_addr, reg_len, loopnum=1, delay=0, endian=1):
        self.open()
        tx = ("*MDIO1 -g %s %d %d %d\r\n" % (hex(start_addr), reg_len, loopnum, delay)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # status = int(str(rx).split('>')[0].split(';')[0].split('$')[1], 16)
        data = str(rx).split('>')[1].split('\\')[0].split(',')
        # print(data)
        data_list = self.s2d(data[0]), self.s2d(data[1])
        multiword_fisrt = 0
        multiword_last = 0
        if endian == self.BIG_ENDIAN:
            for i in range(reg_len):
                multiword_fisrt |= data_list[0][i] << 16*(reg_len -i - 1)
                multiword_last |= data_list[1][i] << 16*(reg_len -i - 1)
        else:
            for i in range(reg_len):
                multiword_fisrt |= data_list[0][i] << 16*i
                multiword_last |= data_list[1][i] << 16*i

        return multiword_fisrt, multiword_last

    def mdio_wait_test(self, addr, target, timeout, loop_delay):
        print("mdio wait test, wait for addr({:#x}) == {}, timeout ={}".format(addr,target,timeout))

        self.open()
        tx = ("*MDIO2 -t %s %d %d %d\r\n" % (hex(addr), target, timeout, loop_delay)).encode()
        self.write(tx)
        self.close()
        # self.readline()
        # self.readline()
        time.sleep(timeout)
        return self.mdio_wait_time()

    def mdio_wait_time(self):
        # print("mdio_wait_time")
        self.open()
        tx = ("*MDIO2 -g\r\n").encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16) # unit:s, timeout=0xffff,

    def mdio_write_nowait(self, addr, val):
        # print("mdio_write_nowait:addr={:#x} val={:#x}".format(addr, val))
        self.open()
        tx = ("*MDIO -s %s %s\r\n" % (hex(addr), hex(val))).encode()
        self.write(tx)
        self.readline()
        self.readline()
        self.close()

    def mdio_write(self, addr, val, timeout=120):
        # print("mdio_write:addr={:#x} val={:#x}".format(addr,val))
        epoch = time.time()
        epoch1 = time.time()
        if not (self.is_ddb(addr) or self.is_cdb(addr)):
            while not self.mdio_write_is_ready():
                if time.time() - epoch > 3:
                    print('mdio_write({}, {}), waiting...'.format(hex(addr), hex(val)))
                    epoch = time.time()
                if time.time() - epoch1 > timeout:
                    print('mdio_write({}, {}), timeout...'.format(hex(addr), hex(val)))
                    # return False
                    sys.exit(0)
                pass
        self.mdio_write_nowait(addr, val)

    # def mdio_write_bitx(self, addr, start, len, val):
    #     mask = 0
    #     for i in range(len):
    #         mask = mask << 1 | 1
    #     self.mdio_write_bits(addr, mask << start, val << start)        

    def mdio_write_bitx(self, addr, bit_end, bit_start, data):
        read = self.mdio_read(addr)
        mask = self.get_mask(bit_end, bit_start)
        read &= ~mask
        read |= (data << bit_start) & mask
        self.mdio_write(addr, read)

    def mdio_write_bits(self, addr, bits, val):
        self.mdio_write(addr, ((self.mdio_read(addr) & ~bits) | val))

        # b.mdio_write(0xbd50, (b.mdio_read(0xbd50) & ~(1 << 4)) | 1 << 4)

    def mdio_write_bit(self, addr, idx, bool):  # idx: 0~15, bool: 0~1
        self.mdio_write_bits(addr, 1 << idx, bool << idx)

    def mdio_write_is_ready(self):
        return (self.mdio_read(0xb050) & (1 << 15)) != 0

    def mdio_write_set_ready(self):
        pass
        # return self.mdio_write_nowait(0x9010, self.mdio_read(0x9010))  # for FW version < v0.2.6.2

    def mdio_write_wait_ready(self, timeout):
        epoch = time.time()
        while not self.mdio_write_is_ready():
            time.sleep(1)
            print('mdio_write_wait_ready...')
            if time.time() - epoch > timeout:
                print('timeout=', timeout)
                return False
        return True

    # def ddb_idle_old(self):
    #     val = self.mdio_read(0x9c00)
    #     return val == 0x0001

    # def ddb_cip_old(self):
    #     time.sleep(0.001)
    #     val = self.mdio_read(0x9c00)
    #     return val & 0xff00 == 0x0200 or val == 0x0001

    # def HAS_IMC_PIN(self):
    #     return True
    #     # return self.mdio_read(0x90B7) >> 3 & 1
    #
    # def HAS_FORWARD_DDB(self):
    #     return True
    #     # return self.mdio_read(0x90B7) >> 4 & 1

    def ddb_idle(self):
        return not self.ddb_cip()

    def ddb_cip(self):
        time.sleep(0.001)
        val = self.mdio_read(0x9c00)
        return val == (self.DDB_STATUS_CMD_IN_PROGRESS << 8 | self.DDB_CIP_MESSAGE_CMD_EXEC)  # 0x0203


    def ddb_success(self):
        val = self.mdio_read(0x9c00)
        # print('ddb success val %04x\n' % val)
        return val & 0xff00 == 0x0100

    def cdb_idle(self):
        return not self.ddb_cip()

    def cdb_cip(self):
        time.sleep(0.001)
        val = self.mdio_read(0xac00)
        return val == (0x02 << 8 | 0x03)  # 0x0203

    def cdb_success(self):
        val = self.mdio_read(0xac00)
        # print('ddb success val %04x\n' % val)
        return val & 0xff00 == 0x0100
    
    @property
    def PRG_CNTL1(self):
        return self.pin_get("PCNTL1")

    @PRG_CNTL1.setter
    def PRG_CNTL1(self, state):
        self.pin_set("PCNTL1", state)

    @property
    def PRG_CNTL2(self):
        return self.pin_get("PCNTL2")

    @PRG_CNTL2.setter
    def PRG_CNTL2(self, state):
        self.pin_set("PCNTL2", state)

    @property
    def PRG_CNTL3(self):
        return self.pin_get("PCNTL3")

    @PRG_CNTL3.setter
    def PRG_CNTL3(self, state):
        self.pin_set("PCNTL3", state)

    @property
    def TX_DIS(self):
        return self.pin_get('TXD')

    @TX_DIS.setter
    def TX_DIS(self, state):
        self.pin_set('TXD', state)

    @property
    def MOD_LOPWR(self):
        return self.pin_get('LPW')

    @MOD_LOPWR.setter
    def MOD_LOPWR(self, state):
        self.pin_set('LPW', state)

    @property
    def MOD_RSTn(self):
        return self.pin_get('MRST')

    @MOD_RSTn.setter
    def MOD_RSTn(self, state):
        self.pin_set('MRST', state)

    @property
    def PRG_ALRM1(self):
        return self.pin_get('PALRM1')

    @property
    def PRG_ALRM2(self):
        return self.pin_get('PALRM2')

    @property
    def PRG_ALRM3(self):
        return self.pin_get('PALRM3')

    @property
    def RX_LOS(self):
        return self.pin_get('RXLOS')

    @property
    def MOD_ABS(self):
        return self.pin_get('MABS')

    @property
    def GLB_ALRMn(self):
        return self.pin_get('GALRM')

    def pin_get(self, pin):
        self.open()
        tx = "*{} -g\r\n".format(pin).encode()
        # print(tx)
        self.write(tx)
        self.readline()
        rx = self.readline()
        # print(rx)
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    def pin_set(self, pin, state):
        self.open()
        self.write("*{} -s {}\r\n".format(pin, state).encode())
        self.readline()
        self.readline()
        self.close()

    def parse_cmdstr(self, buffer_string):
        s1 = str(buffer_string)
        s2 = s1.split(";")
        s3 = s2[0].split("'")
        buffer_string = s3[1]
        return buffer_string

    def dcpy(self, src, dst, len):
        self.open()
        tx = ("*dcpy -c %d %d %d\r\n" % (src, dst, len)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        if self.parse_cmdstr(rx) == '$0000':
            return 1
        else:
            return 0

    def dcpy_v(self, src, dst, len):
        self.open()
        tx = ("*dcpy -v %d %d %d\r\n" % (src, dst, len)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        if self.parse_cmdstr(rx) == '$0000':
            return 1
        else:
            return 0

    def dcpy_block(self, src, dst, len):
        self.open()
        tx = ("*dcpy -b %d %d %d\r\n" % (src, dst, len)).encode()
        self.write(tx)
        while (1):
            rx = self.readline()
            print(rx)
            if self.parse_cmdstr(rx) == '$0000':
                self.close()
                return 1
            elif self.parse_cmdstr(rx) == '$0008':
                self.close()
                return 0
        self.close()
        return 0

    def get_dsp_len(self):  # get dsp len from host
        self.open()
        tx = "*s25fl -r 0x10000 4\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        # print(rx)
        self.close()
        ret = int(str(rx).split('>')[1].split('\\')[0], 16)
        return struct.unpack('<I', struct.pack('>I', ret))[0]

    def get_dsp_crc(self):
        self.open()
        tx = "*s25fl -r 0x10004 4\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # print(rx)
        ret = int(str(rx).split('>')[1].split('\\')[0], 16)
        return struct.unpack('<I', struct.pack('>I', ret))[0]

    def get_dsp_revision(self):
        self.open()
        tx = "*s25fl -r 0x10008 4\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        # print(rx)
        ret = int(str(rx).split('>')[1].split('\\')[0], 16)
        return struct.unpack('<I', struct.pack('>I', ret))[0]

    def get_dsp_crc_header(self):
        self.open()
        tx = "*s25fl -r 0x10000 0x100\r\n".encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        print(rx)
        self.close()
        return str(rx).split('>')[1].split('\\')[0]

    # def get_FW_crc(self, addr):
    #     self.open()
    #     tx = ("*s25fl -r %d 4 \r\n" % dst).encode()
    #     self.write(tx)
    #     self.readline()
    #     rx = self.readline()
    #     self.close()
    #     print(rx)
    #     return int(str(rx).split('>')[1].split('\\')[0], 16)

    def get_FW_len(self):
        self.open()
        tx = ("*param -g\r\n").encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0].split(' ')[2], 16)

    def dcpy_fw(self, src, dst, len):
        self.open()
        tx = ("*dcpy -fb %d %d %d\r\n" % (src, dst, len)).encode()
        self.write(tx)
        self.readline()
        while (1):
            rx = self.readline()
            print(rx)
            if self.parse_cmdstr(rx) == '$0000':
                self.close()
                return 1
            elif self.parse_cmdstr(rx) == '$0008':
                self.close()
                return 0
        self.close()
        return 0

    def btn_set_cfpwroff(self, cfpwroff_set_p1):
        self.open()
        tx1 = ("*CFPWROFF " + "-s " + str(cfpwroff_set_p1) + "\r\n").encode()
        self.write(tx1)
        time.sleep(0.1)
        buffer_string = ''
        while True:
            buffer_string = buffer_string + str(self.read(self.inWaiting()))
            if str(self.read(self.inWaiting())) == 'b\'\'':
                break

        self.close()
        return "OK"

    def btn_get_cfppwr(self):
        self.open()
        tx1 = ("*CFPPWR -g" + "\r\n").encode()
        self.write(tx1)
        self.readline()
        rx = self.readline()
        rx = str(rx).split(';')[1][:-5].replace("<", "").replace(">", " ")
        rxlist = str(rx).split(' ')
        # return rx
        mdcur = float(rxlist[2])
        self.close()
        return mdcur

    def btn_get_cfpv(self):
        self.open()
        tx1 = ("*CFPV -gvcc" + "\r\n").encode()
        self.write(tx1)
        self.readline()
        rx = self.readline()
        rx = str(rx).split(';')[1][:-5].replace("<", "").replace(">", " ")
        rxlist = str(rx).split(' ')
        # return rx
        mdvol = float(rxlist[2])
        self.close()
        return mdvol

    def btn_get_cfpi(self):
        self.open()
        tx1 = ("*CFPI -g" + "\r\n").encode()
        self.write(tx1)
        self.readline()
        rx = self.readline()
        rx = str(rx).split(';')[1][:-5].replace("<", "").replace(">", " ")
        rxlist = str(rx).split(' ')
        # return rx
        mdcur = float(rxlist[2])
        self.close()
        return mdcur

    def get_host_fw_version(self):
        self.open()
        tx1 = ("*fw_version -g\r\n").encode()
        self.write(tx1)

        time.sleep(0.1)
        buffer_string = ''
        while True:
            buffer_string = buffer_string + str(self.read(self.inWaiting()))
            if str(self.read(self.inWaiting())) == 'b\'\'':
                break

        self.close()

        s1 = str(buffer_string)
        s2 = s1.split(">")
        s3 = s2[1].split('\\')
        buffer_string = s3[0]
        vals = buffer_string.split('.')
        return int(vals[0]) << 16 | int(vals[1]) << 8 | int(vals[2])

    def mdiox_stress_test(self, addr, times):
        self.open()
        tx = ("*MDIOX -s %s %d \r\n" % (hex(addr), times)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return str(rx).split('>')[1].split('\\')[0]  # pass, error; 42 !=41

    def mdioy_stress_test(self, addr, count, start_value):
        self.open()
        tx = ("*MDIOY -s %s %d %d \r\n" % (hex(addr), count, start_value)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return str(rx).split('>')[1].split('\\')[0]  # pass, error; 42 !=41

    def mdio_read_nvr_uint16(self, start_addr):
        return self.mdio_read(start_addr) << 8 | self.mdio_read(start_addr + 1)

    def mdio_read_nvr_int16(self, start_addr):
        return ctypes.c_int16(self.mdio_read_nvr_uint16(start_addr)).value

    def mdio_read_nvr(self, start_addr):
        return self.mdio_read_nvr_uint16(start_addr)

    # return bytearray()
    def mdio_read_multiword(self, start_addr, endian, reg_num, step=1):
        # note multi word read need lower addr firstly, refer to MSA
        data = [0] * reg_num
        if endian == self.BIG_ENDIAN:
            for i in range(reg_num):
                data[reg_num - 1 - i] = self.mdio_read(start_addr + i*step)
        else:
            for i in range(reg_num):
                data[i] = self.mdio_read(start_addr + i*step)
        bs = bytearray()
        for i in range(reg_num):
            bs.extend(struct.pack('<H', data[i]))
        return bs

    # bs: bytearray
    def mdio_write_multiword(self, start_addr, endian, bs, step=1):
        # multi word write lower addr firstly, consistent with read
        reg_num = len(bs)//2 # each reg 2 bytes
        data = [0] * reg_num
        if endian == self.BIG_ENDIAN:
            for i in range(reg_num):
                data[reg_num - 1 - i] = struct.unpack('<H', bs[2 * i:2 * (i + 1)])[0]
        else:
            for i in range(reg_num):
                data[i] = struct.unpack('<H', bs[2 * i:2 * (i + 1)])[0]
        for i in range(reg_num):
            self.mdio_write(start_addr + i*step, data[i])

    def mdio_read_float(self, start_addr, endian, step=1):
        bs = self.mdio_read_multiword(start_addr, endian, 2, step)
        # print(bs)
        return struct.unpack('<f', bs)[0]

    def mdio_write_float(self, start_addr, val,endian, step=1):  # write float32
        bs = struct.pack('<f', val)
        self.mdio_write_multiword(start_addr,endian, bs, step)

    def mdio_read_double(self, start_addr, endian, step=1):
        bs = self.mdio_read_multiword(start_addr, endian, 4, step)
        return struct.unpack('<d', bs)[0]

    def mdio_write_double(self, start_addr, val, endian, step=1):
        bs = struct.pack('<d', val)
        self.mdio_write_multiword(start_addr, endian, bs, step)

    def mdio_read_int16(self, start_addr):
        return ctypes.c_int16(self.mdio_read(start_addr)).value

    def mdio_read_int32(self, start_addr, endian, step=1):
        return ctypes.c_int32(self.mdio_read_uint32(start_addr, endian, step)).value

    def mdio_read_uint32(self, start_addr, endian, step=1):
        bs = self.mdio_read_multiword(start_addr, endian, 2, step)
        return struct.unpack('<I', bs)[0]

    def mdio_read_uint48(self, start_addr, endian, step=1):
        bs = self.mdio_read_multiword(start_addr, endian, 3, step)
        for i in range(2):
            bs.append(0)  # padding 0 to 8bytes
        return struct.unpack('<Q', bs)[0]

    def mdio_read_uint64(self, start_addr, endian, step=1):
        bs = self.mdio_read_multiword(start_addr, endian, 4, step)
        return struct.unpack('<Q', bs)[0]

    def mdio_write_uint32(self, start_addr, value, endian, step=1):
        bs = struct.pack('<I', value)
        self.mdio_write_multiword(start_addr, endian, bs, step)
        # if endian == self.LITTLE_ENDIAN:
        #     self.mdio_write(start_addr, value & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value >> 16 & 0xffff)
        # else:
        #     self.mdio_write(start_addr, value >> 16 & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value & 0xffff)

    def mdio_write_int32(self, start_addr, value, endian, step=1):
        bs = struct.pack('<i', value)
        self.mdio_write_multiword(start_addr, endian, bs, step)

    def mdio_write_uint48(self, start_addr, value, endian, step=1):
        bs = struct.pack('<Q', value)
        self.mdio_write_multiword(start_addr, endian, bs[0:6], step)
        # if endian == self.LITTLE_ENDIAN:
        #     self.mdio_write(start_addr + step * 0, value & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value >> 16 & 0xffff)
        #     self.mdio_write(start_addr + step * 2, value >> 32 & 0xffff)
        # else:
        #     self.mdio_write(start_addr + step * 0, value >> 32 & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value >> 16 & 0xffff)
        #     self.mdio_write(start_addr + step * 2, value & 0xffff)

    def mdio_write_uint64(self, start_addr, value, endian, step=1):
        bs = struct.pack('<Q', value)
        self.mdio_write_multiword(start_addr, endian, bs, step)

        # if endian == self.LITTLE_ENDIAN:
        #     self.mdio_write(start_addr + step * 0, value & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value >> 16 & 0xffff)
        #     self.mdio_write(start_addr + step * 2, value >> 32 & 0xffff)
        #     self.mdio_write(start_addr + step * 3, value >> 48 & 0xffff)
        # else:
        #     self.mdio_write(start_addr + step * 0, value >> 48 & 0xffff)
        #     self.mdio_write(start_addr + step * 1, value >> 32 & 0xffff)
        #     self.mdio_write(start_addr + step * 2, value >> 16 & 0xffff)
        #     self.mdio_write(start_addr + step * 3, value & 0xffff)

    def mdio_read_double_cfg(self, start_addr):  # read double in cfg, little_endian
        return self.mdio_read_double(start_addr, self.LITTLE_ENDIAN)

    def mdio_write_double_cfg(self, start_addr, val):  # write double in cfg, little_endian
        self.mdio_write_double(start_addr,val,self.LITTLE_ENDIAN)

    def mdio_read_float_cfg(self, start_addr):  # read float32 in cfg, little_endian
        return self.mdio_read_float(start_addr, self.LITTLE_ENDIAN)

    def mdio_write_float_cfg(self, start_addr, val):  # write float32 in cfg, little_endian
        self.mdio_write_float(start_addr, val, self.LITTLE_ENDIAN)

    def mdio_read_int16_cfg(self, start_addr):  # read int16 in cfg, little_endian
        return self.mdio_read(start_addr)

    def mdio_write_int16_cfg(self, start_addr, val):  # write int16 in cfg, little_endian
        self.mdio_write(start_addr, val)

    def mdio_read_int32_cfg(self, start_addr):  # read int32 in cfg, little_endian
        return self.mdio_read_int32(start_addr, self.LITTLE_ENDIAN)

    def mdio_write_int32_cfg(self, start_addr, val):  # write int32 in cfg, little_endian
        self.mdio_write_int32(start_addr, val, self.LITTLE_ENDIAN)

    def mdio_read_uint32_cfg(self, start_addr):  # read uint32 in cfg, little_endian
        return self.mdio_read_uint32(start_addr, self.LITTLE_ENDIAN)

    def mdio_write_uint32_cfg(self, start_addr, val):  # write uint32 in cfg, little_endian
        self.mdio_write_uint32(start_addr, val, self.LITTLE_ENDIAN)

    def reload_common_cfg_regs_from_exflash(self):
        self.enter_vendor_password()
        self.mdio_write_bit(0xd800, 1, 1)

    def store_common_cfg_regs_to_exflash(self):
        self.enter_vendor_password()
        self.mdio_write_bit(0xd800, 2, 1)

    def reload_other_cfg_regs_from_exflash(self):
        self.enter_vendor_password()
        self.mdio_write_bit(0xd800, 3, 1)

    def store_other_cfg_regs_to_exflash(self):
        self.enter_vendor_password()
        self.mdio_write_bit(0xd800, 4, 1)

    def mdio_hex(self, start_addr, len=1, step=1, width=0x10):
        arr = []
        for i in range(len):
            arr.append(self.mdio_read(start_addr + i * step))
        row = len // width
        rest = len % width
        for i in range(row):
            print(' '.join(format(num, '04x') for num in arr[i * width: (i + 1) * width]))
        if rest != 0:
            print(' '.join(format(b, '04x') for b in arr[row * width: row * width + rest]))

    def h(self, start_addr, len = 1, step = 1, width = 0x10):
        return self.mdio_hex(start_addr, len, step, width)

    def mdio_read_exponent_mantissa(self, addr, exponent_base=2):
        val = self.mdio_read(addr)
        exponent = val >> 10 & 0x3f  # bit 15-10
        mantissa = val & 0x3ff  # bit 9-0
        float_val = mantissa * pow(exponent_base, exponent)
        # print('mantissa=', mantissa, 'exponent=', exponent, 'float_val=', float_val)
        return float_val

    def mdio_read_string(self,start_addr, reg_len, endian): # reg_len is len of 16bits-regs(len(1byte element)/2)
        data = []
        for i in range(reg_len):
            reg_val = self.mdio_read(start_addr)
            if endian == self.LITTLE_ENDIAN:
                data.append(reg_val&0xff)
                data.append(reg_val>>8 &0xff)
            else:
                data.append(reg_val>>8 &0xff)
                data.append(reg_val&0xff)
            start_addr += 1
        return data

    def mdio_write_string(self,start_addr, data, endian): # data is list of 1byte element
        val = 0
        reg_len = len(data)//2
        for i in range(reg_len):
            if endian == self.LITTLE_ENDIAN:
                val = data[2 * i + 1] << 8 | data[2 * i]
            else:
                val = data[2 * i] << 8 | data[2 * i + 1]
            self.mdio_write(start_addr, val)
            start_addr += 1

    def mdio_read_bytearray(self,start_addr, reg_len, endian=LITTLE_ENDIAN): # every reg in LITTLE_ENDIAN
        data = bytearray()

        for i in range(reg_len):
            reg_val = self.mdio_read(start_addr)
            if endian == self.LITTLE_ENDIAN:
                data += struct.pack('<H', reg_val)
            else:
                data += struct.pack('>H', reg_val)
            start_addr += 1
        return data

    @property
    def cfppwr(self):
        return self.btn_get_cfppwr()

    @property
    def cfpv(self):
        return self.btn_get_cfpv()

    @property
    def cfpi(self):
        return self.btn_get_cfpi()

    def disp_fw_running_ver(self):
        # print(hex(self.mdio_read_uint32(0x9001, 0)))
        # print(hex(~self.mdio_read_uint32(0x9001, 0) & 0xffffffff))
        # print(hex(~self.mdio_read_uint32(0x90FE, 1) & 0xffffffff))
        running_image = self.mdio_read(0xb051) >> 12 & 1
        if running_image == 0:  # image A
            big = self.mdio_read(0x806c) << 8 | self.mdio_read(0x806d)
            small = self.mdio_read(0x900e) >> 8
            little = self.mdio_read(0x90de) >> 8
        else:
            big = self.mdio_read(0x807b) << 8 | self.mdio_read(0x807c)
            small = self.mdio_read(0x900e) & 0xff
            little = self.mdio_read(0x90de) & 0xff
        ver = big << 16 | small << 8 | little
        print("module version = {:#08x}({}.{}.{}.{})".format(ver, big>>8, big&0xff, small, little))
        if self.mdio_read(0xB016) == 0x20:
            dsp_ver = self.mdio_read_uint32(0x900C, 1)
            print('dsp version={:#08x}({}.{}.{}.{})'.format(dsp_ver,
                                                            dsp_ver >> 24 & 0xff,
                                                            dsp_ver >> 16 & 0xff,
                                                            dsp_ver >> 8 & 0xff,
                                                            dsp_ver & 0xff,))

    def mdio_read_swap(self, addr):
        tmp = self.mdio_read(addr)
        return ((tmp & 0xff) << 8) | ((tmp >> 8) & 0xff)

    def wait_register(self, addr, value, timeout, sleep_time=1):
        epoch = time.time()
        while self.mdio_read(addr) != value:
            if time.time() - epoch > timeout:
                return self.WAIT_REGISTER_TIMEOUT
            time.sleep(sleep_time)
        print('wait register OK, addr=', hex(addr), 'value=', hex(value), 'time=', time.time() - epoch)
        return time.time() - epoch

    def wait_register_sr_loop(self, addr, value, timeout, sleep_time=1, reg_num=1, loop_times=512, loop_delay=0):
        epoch = time.time()
        val_list = self.mdio_sr_loop(addr, reg_num, loop_times, loop_delay)
        # if val_list[0][0] != val_list[1][0]:
        #     return self.WAIT_REGISTER_TIMEOUT
        while val_list[0][0] != value:
            if time.time() - epoch > timeout:
                return self.WAIT_REGISTER_TIMEOUT
            val_list = self.mdio_sr_loop(addr, reg_num, loop_times, loop_delay)
            time.sleep(sleep_time)
        print('wait register OK, addr=', hex(addr), 'value=', hex(value), 'time=', time.time() - epoch)
        return time.time() - epoch

    def wait_register_over(self, addr, value, timeout, sleep_time=1):
        epoch = time.time()
        reg_value = self.mdio_read(addr)
        while reg_value <= value or reg_value == 0xffff:
            if time.time() - epoch > timeout:
                return self.WAIT_REGISTER_TIMEOUT
            time.sleep(sleep_time)
            reg_value = self.mdio_read(addr)
        print('wait register OK, addr=', hex(addr), 'value=', reg_value, 'time=', time.time() - epoch)
        return time.time() - epoch

    def wait_register_bits(self, addr, bit_index_end, bit_index_start, value, timeout, sleep_time=1,print_en=True):
        mask = self.get_mask(bit_index_end, bit_index_start)
        epoch = time.time()
        if type(value) == int:
            values = [value]
        elif type(value) == list:
            values = value
        else:
            print('invalid value!')
            sys.exit(0)        
        while ((self.mdio_read(addr) & mask) >> bit_index_start) not in values:
            if time.time() - epoch > timeout:
                return self.WAIT_REGISTER_TIMEOUT
            time.sleep(sleep_time)
        if print_en:
            print('wait register bits OK, addr=', hex(addr), 'bit_index_end=', bit_index_end, 'bit_index_start=',
                  bit_index_start, 'value=', hex(value), 'time=', time.time() - epoch)
        return time.time() - epoch

    def wait_register_bit(self, addr, bit_index, value, timeout, sleep_time=1,print_en=True):
        return self.wait_register_bits(addr, bit_index, bit_index, value, timeout, sleep_time, print_en)

    def get_mask(self, bit_end, bit_start):
        mask = ((0xffffffff >> (31 - bit_end)) & ~(0xffffffff >> (31 - bit_start + 1)))
        return mask

    def enter_vendor_password(self):
        self.mdio_write(0xb000, 0x8765)
        self.mdio_write(0xb001, 0x4321)

    def enter_user_password(self,pwd):
        password = pwd & 0xffffffff
        self.mdio_write(0xb000, (password >> 16)&0xffff)
        self.mdio_write(0xb001, password & 0xffff)

    def change_user_password(self,new_pwd):
        password = new_pwd & 0xffffffff
        if not self.is_vendor_verified():
            self.enter_vendor_password()
        self.mdio_write(0xb002, (password >> 16)&0xffff )
        self.mdio_write(0xb003, password & 0xffff)
        self.mdio_write(0xb004, 0b100010)

    def restore_usernvr(self):
        if not self.is_vendor_verified():
            self.enter_vendor_password()
        self.mdio_write(0xB004, 0x3)

    def store_usernvr(self):
        if not self.is_vendor_verified():
            self.enter_vendor_password()
        self.mdio_write(0xB004, 0x23)

    def disable_pm(self, disable):
        if not self.is_vendor_verified():
            self.enter_vendor_password()
        self.mdio_write_bit(0xD801, 10, disable)
        time.sleep(1)

    def disable_polling(self, disable):
        if not self.is_vendor_verified():
            self.enter_vendor_password()
        self.mdio_write_bit(0xD801, 12, disable)
        time.sleep(1)


    # def reset_ddb(self):
    #     self.enter_vendor_password()
    #     self.mdio_write_bit(0x900a, 8, 1)
    #     time.sleep(1)
    #     self.mdio_write_bit(0x900a, 8, 0)
    #     time.sleep(1)

    def mdio_set_phyaddr(self, addr):
        self.open()
        tx = ("*MDP -s %s \r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        self.readline()
        self.close()

    def mdio_get_phyaddr(self):
        self.open()
        tx = ("*MDP -g \r\n").encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    def mdio_set_devaddr(self, addr):
        self.open()
        tx = ("*MDD -s %s \r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        self.readline()
        self.close()

    def mdio_get_devaddr(self):
        self.open()
        tx = ("*MDD -g \r\n").encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    def get_module_sn(self):
        module_sn_str = ''
        for reg in range(0x8044, 0x8044 + 16):
            ret = self.mdio_read(reg)
            module_sn_str = module_sn_str + chr(ret)
        return module_sn_str.split(' ')[0]

    def boot_master(self):
        print("Make Sure the BM-pin IS LOW")
        self.mdio_set_phyaddr(5)
        time.sleep(1)
        print("enter Mdio_download MODE:{}".format(self.mdio_read(0x1410)))
        time.sleep(1)
        self.mdio_read(0x4000)
        time.sleep(1)
        self.mdio_read(0x3000)
        time.sleep(1)
        self.mdio_set_phyaddr(6)
        print("set BM-pin to HIGH, then reboot")

    def mdio_read_odcc_exponent(self, addr):
        reg_val = self.mdio_read(addr)
        mantissa = (reg_val & 0x3ff)/10
        exp_polarity = 1
        if reg_val >> 15 &0b1:
            exp_polarity = -1
        exp = exp_polarity * ((reg_val >> 10) & 0x1f)
        # print("{}e{}".format(mantissa, exp))
        return mantissa * (10 ** exp)

    def mdio_write_odcc_exponent(self, addr, val):
        reg_val = 0
        mantissa = float("{:e}".format(val).split('e')[0])
        reg_val |= int(mantissa*10)
        exp = int("{:e}".format(val).split('e')[1])
        reg_val |= abs(exp)<< 10
        if exp < 0:
            reg_val |= 1<<15
        # print("{:e}, {:#x}".format(val, reg_val))
        self.mdio_write(addr, reg_val)

    def get_current_dsp_mode(self):
        from .flash import Flash
        return Flash.availModes[self.mdio_read(0x900b) & 0xff][0]

    def is_user_verified(self):
        return self.mdio_read(0x9000)&0b1 ==1

    def is_vendor_verified(self):
        return self.mdio_read(0xd800)&0b1 ==1 and self.mdio_read(0xd800) !=0xffff

    def FaultInfo(self,val_b01e=None,val_90df=None):
        # if self.mdio_read(0xb016) != 0x40:
        #     print("not fault state")
        #     return
        if val_b01e is None:
            val_b01e = self.mdio_read(0xb01e)
        if val_90df is None:
            val_90df = self.mdio_read(0x90df) # supported in fw >= 0x01010C00. pre-version is 0xD808
        b01e_bit_high_list = []
        for bit in range(16):
            if (1 << bit) & val_b01e:
                b01e_bit_high_list.append(bit)
        if 0 == len(b01e_bit_high_list):
            print("no fault info in 0xb01e")
            return
        ret_info = []
        for bit_High in b01e_bit_high_list:
            if bit_High in self.FAULT_B01E_INFO.keys():
                ret_info.append(self.FAULT_B01E_INFO[bit_High])
                # print(self.FAULT_B01E_INFO[bit_High])
                if 15 == bit_High:
                    if val_90df in self.FAULT_OTHER_INFO.keys():
                        ret_info.append(self.FAULT_OTHER_INFO[val_90df])
                        # print(self.FAULT_OTHER_INFO[val_90df])
        return ret_info

    def HostLaneInfo(self):
        signal_type = [0] * 4
        htx_mapping = [0] * 4
        hrx_mapping = [0] * 4
        host_ingress_lane_used_flag =[0]*8
        host_egress_lane_used_flag = [0] * 8
        val_9003 = self.mdio_read(0x9003)
        val_9002 = self.mdio_read(0x9002)
        framer_used_flag = [0] *4
        for i in range(4):
            signal_type[i] = val_9003>>(4*i) & 0xf
            htx_mapping[i] = val_9002>>(2*i) & 0b11
            hrx_mapping[i] = val_9002 >> (8+2 * i) & 0b11
            framer_used_flag[i] = 1 if 0 != signal_type[i] else 0

        for i in range(4):
            host_ingress_lane_used_flag[htx_mapping[i]*2] = framer_used_flag[i]
            host_ingress_lane_used_flag[htx_mapping[i] * 2 + 1] = framer_used_flag[i]
            host_egress_lane_used_flag[hrx_mapping[i]*2] = framer_used_flag[i]
            host_egress_lane_used_flag[hrx_mapping[i] * 2 + 1] = framer_used_flag[i]
        host_ingresslane_avail =0
        host_egresslane_avail = 0
        for i in range(8):
            host_ingresslane_avail |= host_ingress_lane_used_flag[i]<<i
            host_egresslane_avail |= host_egress_lane_used_flag[i] << i
        ret={}
        ret['signal_type'] = signal_type
        ret['htx_mapping'] = htx_mapping
        ret['hrx_mapping'] = hrx_mapping
        ret['framer_used_flag'] = framer_used_flag
        ret['host_ingress_lane_used_flag'] = host_ingress_lane_used_flag
        ret['host_egress_lane_used_flag'] = host_egress_lane_used_flag
        ret['host_ingresslane_avail'] = host_ingresslane_avail
        ret['host_egresslane_avail'] = host_egresslane_avail
        return ret

    def ad5592_temp_test(self,timeout=600):
        min_temp = self.mdio_read(0x9221)/256
        max_temp = min_temp
        time_start = time.time()
        while 1:
            temp = self.mdio_read(0x9221)/256
            if temp < min_temp:
                min_temp = temp
            if temp > max_temp:
                max_temp = temp
            print("\rCurrent={:.2f}, \tmin= {:.2f}, \t max={:.2f}, \tPeaktoPeak={:.2f}".format(temp,
                                                                                               min_temp,
                                                                                               max_temp,
                                                                                               max_temp-min_temp),
                  end='          ')
            if (time.time() - time_start) > timeout:
                print()
                break
            time.sleep(0.5)


# def sort_array(arr, length):
#     for i in range(length -1):
#         for j in range(length -1 -i):
#             if arr[j] > arr[j+1]:
#                 temp = arr[j]
#                 arr[j] = arr[j+1]
#                 arr[j+1] = temp
#     return arr

def BinarySearch(arr, len_arr, target):
    low = 0
    high = len_arr -1
    mid = 0
    while low <= high:
        mid = int((low + high) / 2)
        if target < arr[mid]:
            high = mid -1
        elif target > arr[mid]:
            low = mid + 1
        else:
            return mid
    return -1
