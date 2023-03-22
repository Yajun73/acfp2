from .broker import Broker
from .dpin import DPin
import ctypes
import time
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE

class ITLA:
    CMD_WIP = 0x0
    CMD_STATUS_F = 0x20
    CMD_CHANNEL = 0x30
    CMD_CHANNEL_H = 0x65
    CMD_FTF = 0x62
    CMD_PWR = 0x31
    CMD_RESET_ENABLE = 0x32
    CMD_GRID = 0x34
    CMD_GRID2 = 0x66
    CMD_FINE_TUNE_FREQUENCY = 0x62
    CMD_FCF1_R = 0x35
    CMD_FCF2_R = 0x36
    CMD_FCF3_R = 0x67
    CMD_LF1_R = 0x40
    CMD_LF2_R = 0x41
    CMD_LF3_R = 0x68
    CMD_OOP_R = 0x42
    CMD_CTEMP_R = 0x43
    CMD_CURRENTS_R = 0x57
    CMD_Module_Temperatures_R = 0x58
    
    def __init__(self, broker):
        self._b = broker

    def read(self, regAddr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 1) # sub cmd
        self._b.mdio_write(0x9c01, 2) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        print(hex((self._b.mdio_read(0x9c02) << 16) | self._b.mdio_read(0x9c03))) #return result

        return self._b.mdio_read(0x9c03) #return result

    def write(self, regAddr, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 2) #sub cmd
        self._b.mdio_write(0x9c01, 3) #payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        return (self._b.mdio_read(0x9c02) << 16) | self._b.mdio_read(0x9c03) #return result

    @property
    def dis_n(self):
        pin_dis_n = DPin(self._b, 'ITLA_OIF_DIS_N')
        return pin_dis_n.state

    @dis_n.setter
    def dis_n(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c02, 3)#sub cmd
        self._b.mdio_write(0x9c01, 2)#payload
        self._b.mdio_write(0x9c00, 0x0f09)

    @property
    def rst_n(self):
        pin_rst_n = DPin(self._b, 'ITLA_OIF_RST_N')
        return pin_rst_n.state

    @rst_n.setter
    def rst_n(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c02, 4) #sub cmd
        self._b.mdio_write(0x9c01, 2) #payload
        self._b.mdio_write(0x9c00, 0x0f09)

    @property
    def modsel_n(self):
        pin_modsel_n = DPin(self._b, 'ITLA_OIF_MODSEL')
        return pin_modsel_n.state

    @modsel_n.setter
    def modsel_n(self, val):
        pin_modsel_n = DPin(self._b, 'ITLA_OIF_MODSEL')
        pin_modsel_n.state = val

    @property
    def frequency(self):
        freq_T = self.read(0x40)
        freq_10G = self.read(0x41)
        freq_M = self.read(0x68)
        # print((freq, freq_T, freq_G, freq_M))
        freq = freq_T + freq_10G * 0.0001 + freq_M * 0.000001
        # print((freq, freq_T, freq_10G, freq_M))
        return freq

    @frequency.setter
    def frequency(self, freq):
        freq_T = int(freq)
        freq_G = int((freq - freq_T) * 10000)
        freq_M = int(((freq - freq_T) * 10000 - freq_G) * 100)
        # print((freq, freq_T, freq_G, freq_M))
        self.write(0x35, freq_T)
        self.write(0x36, freq_G)
        self.write(0x62, freq_M)

    @property
    def grid(self):
        grid1 = self.read(0x34)
        grid2 = self.read(0x66)
        return grid1/10 + grid2/1000

    @grid.setter
    def grid(self, grid):
        grid1 = int(grid*10)
        grid2 = int((grid*10 - grid1) * 100)
        # print((grid, grid1, grid2))
        self.write(0x34, grid1)
        self.write(0x66, grid2)

    @property
    def channel(self):
        channel_h = self.read(0x65)
        channel_l = self.read(0x30)
        return channel_h << 16 | channel_l

    @channel.setter
    def channel(self, channel):
        channel_h = channel >> 16
        channel_l = channel & 0xffff
        # print((channel, channel_h, channel_l))
        self.write(0x30, channel_l)
        self.write(0x65, channel_h)

    @property
    def power(self):
        dbm = self.read(0x42)
        dbm = ctypes.c_short(dbm).value
        return dbm / 100

    @power.setter
    def power(self, pwr):
        pwr_100dbm = int(pwr * 100)
        # print((pwr, pwr_100dbm))
        self.write(0x31, pwr_100dbm)

    @property
    def temperature(self):
        temp = self.read(0x43)
        temp = ctypes.c_short(temp).value
        return temp / 100

    @property
    def tec_temperature(self):
        return self.temperature

    @property
    def case_temperature(self):
        len = self.read(0x58)
        temp_diode = self.read(0xB) & 0xffff
        temp_case = self.read(0xB) & 0xffff      
        temp = ctypes.c_short(temp_case).value
        return temp / 100

    def get_currents(self):
        _ = self.read(0x57)
        tec_current = self.read(0xB) & 0xffff
        diode_current = self.read(0xB) & 0xffff      
        tec_current_ma = ctypes.c_short(tec_current).value / 10
        diode_current_ma = ctypes.c_short(diode_current).value / 10
        return tec_current_ma, diode_current_ma

    @property
    def release(self):
        self._b.disable_polling(True)
        time.sleep(1)
        res = self.read(0x6)
        byteslen = res
        recv = bytearray(byteslen)
        i = 0
        while i < byteslen:
            regval = self.read(0x0B)
            recv[i] = regval >> 8
            if i+1 < byteslen :
                recv[i + 1] = regval & 0xFF
            i += 2
            
        print(recv.decode().strip())    
        self._b.disable_polling(False)
        return recv

    @property
    def SN(self):
        self._b.disable_polling(True)
        time.sleep(1)
        res = self.read(0x4)
        byteslen = res
        recv = bytearray(byteslen)
        i = 0
        while i < byteslen:
            regval = self.read(0x0B)
            recv[i] = regval >> 8
            if i+1 < byteslen :
                recv[i + 1] = regval & 0xFF
            i += 2
            
        print(recv.decode().strip())  
        self._b.disable_polling(False)
        return recv

    @property
    def min_frequency(self):        
        min_frequency_part_thz = self._b.mdio_read(0x818A) << 8 | self._b.mdio_read(0x818B)
        min_frequency_part_ghz = (self._b.mdio_read(0x818C) << 8 | self._b.mdio_read(0x818D)) / 20
        min_frequency_mhz = min_frequency_part_thz * 1000000 + min_frequency_part_ghz * 1000
        return min_frequency_mhz

    def min_freq_real_ghz(self):
        fcf1 = self.read(0x35)
        fcf2 = self.read(0x36)
        fcf3 = self.read(0x67)
        return fcf1 * 1e3 + fcf2*1e-1 + fcf3*1e-3

    def fine_tune_real_ghz(self):
        return self.read(0x62)*1e-3

    def frequency_calc(self):
        return (self.channel - 1)*self.grid + self.min_freq_real_ghz() + self.fine_tune_real_ghz()

    def getMSA_MinLaserFrequency_mhz(self):
        thz = self._b.mdio_read_nvr_uint16(0x818a)
        ghz = self._b.mdio_read_nvr_uint16(0x818c)
        return thz * 1000 * 1000 + ghz * 50

    def getMSA_MaxLaserFrequency_mhz(self):
        thz = self._b.mdio_read_nvr_uint16(0x818e)
        ghz = self._b.mdio_read_nvr_uint16(0x8190)
        return thz * 1000 * 1000 + ghz * 50

    def get_itla_grid(self):
        msa_grid_spacing = (self._b.mdio_read(0xb400) >> 13) & 0b111
        msa_grid = 100.0
        itla_grid_100mhz = 1000
        if 0 == msa_grid_spacing:
            itla_grid_100mhz = 1000
            msa_grid = 100.0
        elif 1 == msa_grid_spacing:
            itla_grid_100mhz = 500
            msa_grid = 50.0
        elif 2 == msa_grid_spacing:
            itla_grid_100mhz = 330
            msa_grid = 33.0
        elif 3 == msa_grid_spacing:
            itla_grid_100mhz = 250
            msa_grid = 25.0
        elif 4 == msa_grid_spacing:
            itla_grid_100mhz = 125
            msa_grid = 12.5
        elif 5 == msa_grid_spacing:
            itla_grid_100mhz = 1
            msa_grid = 6.25
        return itla_grid_100mhz, msa_grid

    @property
    def max_frequency(self):        
        max_frequency_part_thz = self._b.mdio_read(0x818E) << 8 | self._b.mdio_read(0x818F)
        max_frequency_part_ghz = (self._b.mdio_read(0x8190) << 8 | self._b.mdio_read(0x8191)) / 20
        max_frequency_mhz = max_frequency_part_thz * 1000000 + max_frequency_part_ghz * 1000
        return max_frequency_mhz

    @property
    def channels_count(self, grid_mhz = 6250):   
        # 16qam, 8(step) * 6.25 = 50G, for C band the limit is 760, channel id is from 1 - 761, 0xa001 ~ 0xa001 + 8 * 95(760)
        # qpsk, 12(step) * 6.25 = 75G, for C+ band the limit is 960, channel id is from 1 - 761, 0xa001 ~ 0xa001 + 12 * 80(960)
        limit = (self.max_frequency - self.min_frequency) / grid_mhz
        return int(limit)

    def get_channel_no_by_frequency(self, frequency_thz, grid_mhz = 6250):
        channel_no = (frequency_thz * 1000000 - self.min_frequency) / grid_mhz + 1
        return int(channel_no) 

    def initialize(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 5) # sub cmd
        self._b.mdio_write(0x9c01, 1) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass

    def download_start(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 6) # sub cmd
        self._b.mdio_write(0x9c01, 1) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass

    def download_block(self, data): # len should be double
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x07)
        length = int(len(data) / 2)
        # High speed
        self._b.mdio_sw(0x9c03, data)  # send in big order
        # slow speed
        # for i in range(length):
        #     # big order, MSA standard
        #     self._b.mdio_write_nowait(0x9c03 + i, (data[2 * i] << 8) | data[2 * i + 1]) #big order

        stream = []
        stream = data
        crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))
        self._b.mdio_write_nowait(0x9c03 + length, crc32 >> 16)  # big-endian
        self._b.mdio_write_nowait(0x9c03 + length + 1, crc32 & 0xffff)  # big-endian

        self._b.mdio_write(0x9c01, length + 3)
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        ret = self._b.mdio_read(0x9c01)
        return ret

    def download_complete(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 8) # sub cmd
        self._b.mdio_write(0x9c01, 1) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass


    def get_release(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 9) # sub cmd
        self._b.mdio_write(0x9c01, 1) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        ver = self._b.mdio_read(0x9c02) << 24 | self._b.mdio_read(0x9c03)<<16 | self._b.mdio_read(0x9c04) << 8 | self._b.mdio_read(0x9c05) << 0
        print("{:02d}.{:02d}.{:02d}.{:02d}".format(self._b.mdio_read(0x9c02),
                                                   self._b.mdio_read(0x9c03),
                                                   self._b.mdio_read(0x9c04),
                                                   self._b.mdio_read(0x9c05)))
        return ver

    @property
    def baud_rate(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0xA) # sub cmd
        self._b.mdio_write(0x9c01, 1) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        len = self._b.mdio_read(0x9c01)
        ret = self._b.mdio_read(0x9c02) | (self._b.mdio_read(0x9c03) << 16)
        return ret

    @baud_rate.setter
    def baud_rate(self, baud):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0xA)
        self._b.mdio_write(0x9c03, baud & 0xffff)
        self._b.mdio_write(0x9c04, (baud >> 16) & 0xffff)
        self._b.mdio_write(0x9c01, 3) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass

    # usage: itla.upgrade('../Release/itla_fw/ECL_nITLA_V10.03-2.ray')
    def upgrade(self, data_file):
        bin_itla = bytearray()
        # self.baud_rate = 115200
        # print("baud_rate:{}".format(self.baud_rate))
        timeStartTick = time.time()
        with open(data_file, 'rb') as fs:
            bin = fs.read()
            bin_itla.extend(bin)
            byte_left = len(bin) % 2  # pad to double-byte
            if byte_left:
                bin_itla.extend(b'\xff')
            self.download_start()
            time.sleep(1)
            len_data = len(bin_itla)
            block_size = 0x100  # test
            i = 0
            while len_data > block_size:  # 768 =3*self.PAGE_SIZE
                data_send = bin_itla[block_size*i : block_size*(i+1)]
                while 0!=self.download_block(data_send):
                    print("block err ,retry..")
                    time.sleep(1)
                len_data -= block_size
                print("\rUpgrade itla data block({}/{})... ".format(i, len(bin_itla)//block_size), end='', flush=True)
                i += 1
            if len_data > 0:
                data_send = bin_itla[block_size * i: block_size * i + len_data]
                while 0 != self.download_block(data_send):
                    print("block err ,retry..")
                    time.sleep(1)
                print("\rUpgrade itla data block({}/{})... ".format(i, len(bin_itla)//block_size))
                # print("Upgrade itla data  complete")
            print("Download done, time: {:.1f}s".format(time.time() - timeStartTick))
            self.download_complete()

            print("Itla upgrade complete, release = {:#010x}".format(self.get_release()))

    def bip4(self, cmd, insert=False):
        command =[0]*4
        command[0] = cmd >> 24 & 0xff
        command[1] = cmd >> 16 & 0xff
        command[2] = cmd >> 8 & 0xff
        command[3] = cmd >> 0 & 0xff

        bip_8 = (command[0] & 0x0f) ^ command[1] ^ command[2] ^ command[3]
        bip_4 = bip_8 ^ (bip_8 << 4)
        if insert:
            command[0] = (command[0] & 0x0f) | (bip_4 & 0xf0)
            print(command)

        if (command[0] & 0xf0) == (bip_4 & 0xf0):
            return True
        else:
            return False

    def read_withClr(self, regAddr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 11) # sub cmd
        self._b.mdio_write(0x9c01, 2) # payload size
        self._b.mdio_write(0x9c00, 0x0f09)
        while self._b.ddb_cip():
            pass
        print(hex((self._b.mdio_read(0x9c02) << 16) | self._b.mdio_read(0x9c03))) #return result
        return self._b.mdio_read(0x9c03) #return result
