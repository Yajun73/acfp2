import sys
#sys.path.append("..")
import argparse
import math
import os
import struct
import time
import json
#import pandas as pd

from .broker import Broker
from .flash import Flash
from .crc32 import insertCrc32Ahead
from .crc32 import CRC32
from .crc32 import DEFAULT_CRC32_INIT_VALUE

def getSheetDataStream(wb, sheetName):
    sheet_name = wb[sheetName]
    dspSrcDatas = []
    for i in sheet_name['E']:
        if(None != i.value):
            dspSrcDatas.append(i.value)
        # else:
        #     print('getSheetDataStream()', i.value, type(i), type(i.value)) 

    dspByteArr = []
    for i in sheet_name['C']:
        if(None != i.value and isinstance(i.value, int)):
            dspByteArr.append(i.value)
    if len(dspSrcDatas) != len(dspByteArr):
        print("error, bytes do not match value! \r\n", len(dspSrcDatas), len(dspByteArr))
        sys.exit(1)

    dspDataStream = []
    i = 0
    length = len(dspSrcDatas)
    while i < length:
        data = int(dspSrcDatas[i])
        if data < 0:
            print("data = {}".format(data))
            data = 256**dspByteArr[i] + data  # completment buma

        byteNum = 0
        while byteNum < dspByteArr[i]:
            dspDataStream.append((data >> (byteNum*8)) & 0xFF)  # little endian
            byteNum += 1
        i += 1
    dspDataStream = insertCrc32Ahead(dspDataStream)    
    # print(sheetName)
    # print("dataStream: ", dspDataStream)
    # print("dataStream len = ", len(dspDataStream), "\r\n")
    return dspDataStream

def downloadConfigFile(flash, filename):
    from openpyxl import load_workbook      
    wb = load_workbook(filename, data_only=True)
    streams = {}    
    streams['Common'] = [Flash.CFG_START_ADDR_COMMON, getSheetDataStream(wb, 'Common')]
    # print(streams['Common'])
    # sys.exit(0)
    for row in Flash.availModes:
        if row[0] in wb.sheetnames:
            streams[row[0]] = [row[1], getSheetDataStream(wb, row[0])]
    for title in streams:
        print(title, hex(streams[title][0]))
        # print(streams[title])   
        addr = streams[title][0]
        data = streams[title][1]                 
        flash.writeConfigStreamToFlash(addr, data)    
    print("write download flag to flash \r\n")
    flash.cfg_table_crccal_flgaset()

def downloadNVRFile(flash, filename):
    from openpyxl import load_workbook    
    wb = load_workbook(filename, data_only=True)
    nvr1 = wb['Sheet1']
    nvr2 = wb['Sheet2']
    nvr3 = wb['Sheet3']
    nvr4 = wb['Sheet4']

    NVR1 = []
    NVR2 = []
    NVR3 = []
    NVR4 = []
    i = 0
    while i < 0x80:
        NVR1.append(nvr1['D%d' % (4 + i)].value)
        NVR2.append(nvr2['D%d' % (4 + i)].value)
        NVR3.append(nvr3['D%d' % (4 + i)].value)
        NVR4.append(nvr4['D%d' % (4 + i)].value)
        i += 1

    print("NVR1:", NVR1)
    print("NVR2:", NVR2)
    print("NVR3:", NVR3)
    print("NVR4:", NVR4)
    crcAccum = DEFAULT_CRC32_INIT_VALUE
    crcAccum = CRC32(crcAccum, NVR1, 0x80)
    crcAccum = CRC32(crcAccum, NVR2, 0x80)
    crcAccum = CRC32(crcAccum, NVR3, 0x80)
    crcAccum = CRC32(crcAccum, NVR4, 0x80)
    print('crcAccum=', hex(crcAccum))
    crcBuf = bytearray()
    crcBuf.extend(struct.pack('<I', crcAccum))  
    
    nvrdataSector = int(Flash.NVR1_2_TABLE_START_ADDR / Flash.SECTOR_SIZE)
    print("nvrdataSector:{:#x}".format(nvrdataSector))
    nvrflagSector = int(Flash.NVR_FLAGS_ADDR / Flash.SECTOR_SIZE)
    print("nvrflagSector:{:#x}".format(nvrflagSector))
    flash.erase_sector(nvrdataSector)
    print("erased sector:{:#x}".format(nvrdataSector))
    flash.erase_sector(nvrflagSector)
    print("erased sector:{:#x}".format(nvrflagSector))

    flash.program(Flash.NVR1_2_TABLE_START_ADDR, bytearray(NVR1 + NVR2))
    print("programed page1 at flash address: ", hex(Flash.NVR1_2_TABLE_START_ADDR))
    flash.program(Flash.NVR3_4_TABLE_START_ADDR, bytearray(NVR3 + NVR4))
    print("programed page2 at flash address: ", hex(Flash.NVR3_4_TABLE_START_ADDR))
    flash.program(Flash.NVR_DATA_CRC, bytearray(crcBuf))
    print("programed crc at flash address:", hex(Flash.NVR_DATA_CRC))
    flash.nvr_crccal_flgaset()
    time.sleep(3)
    stream = flash.rb(Flash.NVR_DATA_CRC, 0x100)
    rsp = {}
    rsp['crcAccum'] = struct.unpack('<I', stream[0x0:0x4])[0]
    rsp['flag'] = struct.unpack('B', stream[0x4:0x5])[0]
    print("exflash: crcAccum = {:#x}, nvrFlag = {:#x}".format(rsp['crcAccum'], rsp['flag']))    
    if (rsp['crcAccum'] == crcAccum and rsp['flag'] == Flash.NVR_DLD_FLAG_VAL):
        print("NVR CRC OK")
    else:
        print("NVR CRC failed, please download again.")          

def eraseModuleNVR(flash):
    flash.erase_sector(int(flash.NVR1_2_TABLE_START_ADDR / flash.SECTOR_SIZE))

def dumpHexOld(prompt, arr):
    s = prompt + ' '.join(format(b, '02x') for b in arr)
    print(s)

# for i in range(0, 0x10): # 0x1e0
#     dumpHex(flash.mem_read(i * 0x100, 0x100 // 2), 0x10)
def dumpHex(arr, width = 0xffffffff):
    if width == 0xffffffff:
        s = ' '.join(format(b, '02x') for b in arr)
        print(s)
        return
    arr_len = len(arr)
    row = arr_len // width
    rest = arr_len % width
    for i in range(row):
        s = ' '.join(format(b, '02X') for b in arr[i * width : (i + 1) * width])
        print(s)
    if rest != 0:
        s =  ' '.join(format(b, '02X') for b in arr[row * width : row * width + rest])   
        print(s)

def serialize(data):
    _data = {}
    for k, v in data.items():
        if isinstance(v, int):
            _data[k] = hex(v)
        else:
            _data[k] = v
    return json.dumps(_data, indent = 4)

def dumpDict(dict):
    print(serialize(dict))
