'''
usage:
nvr.load()
nvr.show()
nvr.show(0)
nvr.show(3)
nvr.data[0x1fb] = 0x11 #81fb
nvr.data[0x1fc] = 0x22 #81fc
nvr.data[0x4d] = ord('3') #804e 
nvr.data[0x4e] = ord('3') #804e
nvr.data[0x21] = ord('N') #8021
nvr.data[0x22] = ord('e') #8022
nvr.data[0x23] = ord('o') #8023
nvr.save()
nvr.erase()
'''
import sys
import os
import time
import json

sys.path.append("..")
import datetime
from .broker import Broker
from .flash import Flash
from .version import Version
from .canopus import Canopus
from .common import dumpDict

import struct
# from chameleon.crc32 import insertCrc32Ahead
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE


class NVR:
    def __init__(self, broker):
        self._b = broker
        self.flash = Flash(self._b)
        self.data = {}
        self.crcInfo = {}

    def load(self):
        self.data = self.flash.rb(Flash.NVR1_2_TABLE_START_ADDR, 0x200)
        self.crcInfo = self.readCrcInfo()

    def showOne(self, nvrIndex):
        print('NVR{:d}'.format(nvrIndex), end=' ')
        for i in range(0x10):
            print('{:0>2x}'.format(i), end=' ')
        print('')

        print('----', end='-')
        for i in range(0x10):
            print("--", end='-')
        print('')

        for row in range(8):
            print('{:0>4x}'.format(0x8000 + nvrIndex * 0x80 + row * 0x10), end=':')
            for col in range(0x10):
                print('{:0>2x}'.format(self.data[nvrIndex * 0x80 + row * 0x10 + col]), end=' ')
            print('')
        print('')
        print('')

    def show(self, nvrIndex=9):
        if len(self.data) == 0:
            self.load()
        if nvrIndex >= 0 and nvrIndex <= 3:
            self.showOne(nvrIndex)
        else:
            for i in range(4):
                self.showOne(i)
            dumpDict(self.crcInfo)

    def save(self):
        return self.saveData(self.data)

    def calc_sheet_nvr_checksum(self, start_addr, end_addr):
        sum = 0
        for i in range(start_addr, end_addr):
            sum += self.data[i]
        return sum % 0x100

    @property
    def SN(self):
        str = ''
        for i in range(0x10):
            str += chr(self._b.mdio_read(0x8044 + i))
        return str.strip()

    def readCrcInfo(self):
        stream = self.flash.rb(self.flash.NVR_DATA_CRC, 0x100)
        crcInfo = {}
        crcInfo['crcAccum'] = struct.unpack('<I', stream[0x0:0x4])[0]
        crcInfo['flag'] = struct.unpack('B', stream[0x4:0x5])[0]
        return crcInfo

    def saveData(self, data):
        data[0x7f] = self.calc_sheet_nvr_checksum(0x00, 0x7f)  # 0x807f
        data[0xff] = self.calc_sheet_nvr_checksum(0x80, 0xff)  # 0x80ff
        data[0x180] = self.calc_sheet_nvr_checksum(0x100, 0x180)  # 0x8180
        data[0x1ff] = self.calc_sheet_nvr_checksum(0x181, 0x1ff)  # 0x81ff

        NVR1 = data[0:0x80]
        NVR2 = data[0x80:0x100]
        NVR3 = data[0x100:0x180]
        NVR4 = data[0x180:0x200]

        startSector = int(Flash.NVR1_2_TABLE_START_ADDR / self.flash.SECTOR_SIZE)
        self.flash.erase_sector(startSector)
        self.flash.program(Flash.NVR1_2_TABLE_START_ADDR, bytearray(NVR1 + NVR2))
        print("write nvr1/nvr2 to flash address: ", hex(Flash.NVR1_2_TABLE_START_ADDR))
        self.flash.program(Flash.NVR3_4_TABLE_START_ADDR, bytearray(NVR3 + NVR4))
        print("write nvr1/nvr2 to flash address: ", hex(Flash.NVR3_4_TABLE_START_ADDR))

        crcAccum = CRC32(DEFAULT_CRC32_INIT_VALUE, data, 0x200)
        crcBuf = bytearray()
        crcBuf.extend(struct.pack('<I', crcAccum))
        # self.flash.program(self.flash.NVR_DATA_CRC, bytearray(crcBuf))
        # print("write CRC to flash address:", hex(self.flash.NVR_DATA_CRC))
        # self.flash.nvr_crccal_flgaset() # let mcu check flash data and CRC
        self.flash.nvr_crccal_flg_write(Flash.NVR_DLD_FLAG_VAL, crcBuf)
        time.sleep(3)

        self.crcInfo = self.readCrcInfo()
        if (self.crcInfo['crcAccum'] == crcAccum and self.crcInfo['flag'] == 0x5a):
            print("Save NVR OK")
            return True
        else:
            print("Save NVR failed for invalid CRC")
            return False

    def erase(self):
        self.flash.erase_sector(int(Flash.NVR1_2_TABLE_START_ADDR / Flash.SECTOR_SIZE))

    # def export(self, filename='nvr.xlsx'):
    #     print("not support!")
    #     pass

    def export(self, filename='nvr.xlsx'):
        from openpyxl import load_workbook
        # print('btn_export_nvr_file.............................')
        dt = datetime.datetime.now()
        dt_str = dt.strftime("%Y-%m-%d-%H-%M-%S")

        module_sn_str = self._b.get_module_sn()
        self._b.enter_vendor_password()
        wb = load_workbook('../../Python/utilities/NVR-chameleon-template.xlsx')
        print(wb.sheetnames)

        # sheet1~4
        for sheet in range(6):
            print('##' * 10 + "SHEET-" + str(sheet + 1) + "##" * 10)
            line = 0
            for row in wb.worksheets[sheet].rows:
                line = line + 1
                if line > 3 and row[0].value != None:
                    # print(row[0].value, '--->', row[2].value)
                    # row[2].value = 'CE'
                    row[2].value = hex(self._b.mdio_read(int('0x' + str(row[0].value), 16)))[2:].upper()
                    print(row[0].value, '--->', row[2].value)

        if "nvr.xlsx" == filename:
            file_dir = "../../Release/NVR/"
            if not (os.path.exists(file_dir)):
                os.makedirs(file_dir)
            filename = os.path.join(file_dir, 'ACFP2-' + str(module_sn_str).strip() + '-NVR-' + dt_str + '.xlsx')
        wb.save(filename=filename)

        print("export Nvr {}".format(filename))
        # because openpyxl does not evalute the formula, so just use MS EXCEL to calculate the formula(open and save)
        # https://groups.google.com/forum/#!topic/openpyxl-users/TWbBZjLj8Q0
        import win32com.client
        import pythoncom
        pythoncom.CoInitialize()
        xlApp = win32com.client.Dispatch('Excel.Application')
        # xlBook = xlApp.Workbooks.Open(r'C:\hbhe\project\zte\Python\xxx.xlsx', ReadOnly = False)
        xlBook = xlApp.Workbooks.Open(os.path.abspath(filename), ReadOnly=False)
        xlBook.Save()
        xlApp.quit()

        return filename
