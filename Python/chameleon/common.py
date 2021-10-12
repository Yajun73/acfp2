'''
    import struct
    from openpyxl import load_workbook
    from chameleon.flash import Flash
    from chameleon.common import getSheetDataStream
    wb = load_workbook('test/aCFP2 DCO ConfigTab_v1.xlsx', data_only=True)
    streams = {}
    streams['Common'] = [Flash.CFG_START_ADDR_COMMON, getSheetDataStream(wb, 'Common')]
'''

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
from .crc32 import CRC16
from .crc32 import DEFAULT_CRC16_INIT_VALUE
#SHEET collumn definition
COL_API = 'A'
COL_ItemName = 'B'
COL_ByteLen = 'C'
COL_StoredVal = 'D'
COL_ValType = 'E'
COL_Notes = 'F'
COL_Regs = 'G'

IS_INT = 0
IS_FLOAT32 = 1
IS_DOUBLE = 2
TYPE_STR = {IS_INT : 'INT',IS_FLOAT32 : 'FLOAT32', IS_DOUBLE :'DOUBLE'}

def getSheetDataStreamNew(wb, sheetName):
    sheet_collumns = wb[sheetName]
    itemsValList = []

    # print("itemsValList")
    for index,item in enumerate(sheet_collumns[COL_StoredVal]):
        if None != item.value and index > 0:  # except header
            # print(index,item.value)
            itemsValList.append(item.value)

    itemsByteLenList = []
    # print("itemsByteLenList")
    for index,item in enumerate(sheet_collumns[COL_ByteLen]):
        if None != item.value and index > 0:  # except header
            # print(index, item.value)
            itemsByteLenList.append(item.value)

    itemsValTypeList = []
    # print("itemsValTypeList")
    for index,item in enumerate(sheet_collumns[COL_ValType]):
        if None != item.value and index > 0:  # except header
            # print(index, item.value)
            itemsValTypeList.append(item.value)

    #check data_list
    if len(itemsValList) != len(itemsByteLenList) or len(itemsValList) != len(itemsValTypeList):
        print("error, bytesLenList={}, typeList={}, valueList={}, do not match!".format(len(itemsByteLenList),
                                                                                        len(itemsValTypeList),
                                                                                        len(itemsValList)))
        sys.exit(1)

    for index,item in enumerate(itemsValTypeList):
        if item == IS_INT and itemsByteLenList[index] == 8:
            print("error,item in row[{}] len = {}, type={}, do not match".format(index+2,itemsByteLenList[index],TYPE_STR[item]))
            sys.exit(1)
        if item == IS_FLOAT32 and itemsByteLenList[index] != 4:
            print("error,item in row[{}]len = {}, type={}, do not match".format(index+2,itemsByteLenList[index],TYPE_STR[item]))
            sys.exit(1)
        if item == IS_DOUBLE and itemsByteLenList[index] != 8:
            print("error,item in row[{}] len = {}, type={}, do not match".format(index+2,itemsByteLenList[index],TYPE_STR[item]))
            sys.exit(1)
    print("{}: data format check passed".format(sheetName))

    sheetDataStream = bytearray()

    for i,value in enumerate(itemsValList):
        if IS_INT == itemsValTypeList[i] and 2 == itemsByteLenList[i]:  # int16(short)
            sheetDataStream.extend(struct.pack('<h', value))
        elif IS_INT == itemsValTypeList[i] and 4 == itemsByteLenList[i]:    # int32
            sheetDataStream.extend(struct.pack('<i', value))
        elif IS_FLOAT32 == itemsValTypeList[i]:
            sheetDataStream.extend(struct.pack('<f', value))        # float32
        elif IS_DOUBLE == itemsValTypeList[i]:
            sheetDataStream.extend(struct.pack('<d', value))        # double
        else:
            print("error,unsupported data type")
            sys.exit(1)
    sheetDataStream = insertCrc32Ahead(sheetDataStream)  # insert crc32 ahead

    return sheetDataStream

  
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

# def downloadConfigFile(flash, filename):
#     from openpyxl import load_workbook
#     wb = load_workbook(filename, data_only=True)
#     streams = {}
#     streams['Common'] = [Flash.CFG_START_ADDR_COMMON, getSheetDataStream(wb, 'Common')]
#     # streams['Common'] = [Flash.CFG_START_ADDR_COMMON, getSheetDataStreamNew(wb, 'Common')]
#     # print(streams['Common'])
#     # sys.exit(0)
#     for row in Flash.availModes:
#         if row[0] in wb.sheetnames:
#             streams[row[0]] = [row[1], getSheetDataStream(wb, row[0])] # [cfg_addr, datastream]
#             # streams[row[0]] = [row[1], getSheetDataStreamNew(wb, row[0])]  # [cfg_addr, datastream]
#     for title in streams: # one sheet per cycle
#         print(title, hex(streams[title][0]))
#         # print(streams[title])
#         addr = streams[title][0]
#         data = streams[title][1]
#         flash.writeConfigStreamToFlash(addr, data)
#     print("write download flag to flash \r\n")
#     flash.cfg_table_crccal_flg_set()

def downloadNewConfigFile(flash, filename):
    from openpyxl import load_workbook
    wb = load_workbook(filename, data_only=True)
    streams = {}
    streams['Common'] = [Flash.CFG_ADDR_COMMON, getSheetDataStreamNew(wb, 'Common')]
    # print(streams['Common'])
    # sys.exit(0)
    for row in Flash.availModes:
        if row[0] in wb.sheetnames:
            streams[row[0]] = [row[1], getSheetDataStreamNew(wb, row[0])]  # [cfg_addr, datastream]
    for title in streams: # one sheet per cycle
        print(title, hex(streams[title][0]))
        # print(streams[title])
        addr = streams[title][0]
        data = streams[title][1]
        flash.writeNewConfigStreamToFlash(addr, data)
    print("write download flag to flash")
    flash.cfg_new_table_crccal_flg_set()
    print("download config-tab completed")

def downloadNVRFile(flash, filename):
    from openpyxl import load_workbook
    wb = load_workbook(filename, data_only=True)
    nvr1 = wb['Sheet1']
    nvr2 = wb['Sheet2']
    nvr3 = wb['Sheet3']
    nvr4 = wb['Sheet4']
    nvr_sheet = [nvr1, nvr2, nvr3, nvr4]
    NVR = []

    for idx, sheet in enumerate(nvr_sheet):
        i = 0
        while i < 0x80:
            NVR.append(sheet['D%d' % (4 + i)].value)
            i += 1

    print("NVR:", NVR)
    crcAccum_nvr = CRC32(DEFAULT_CRC32_INIT_VALUE, NVR, 0x200)

    print('crcAccum_nvr=', hex(crcAccum_nvr))
    # sys.exit(0)
    sheetDataStream_nvr = bytearray()
    for i, value in enumerate(NVR):
        sheetDataStream_nvr.extend(struct.pack('<B', value))

    nvrdataSector = int(Flash.NVR1_2_TABLE_START_ADDR / Flash.SECTOR_SIZE)
    print("erased nvr sector:{:#x}".format(nvrdataSector))
    flash.erase_sector(nvrdataSector)
    print("clear nvr download flag and crc val")
    flash.nvr_crccal_flg_clear()

    print("programed nvr")
    flash.program_bulk(Flash.NVR1_2_TABLE_START_ADDR, sheetDataStream_nvr)

    print("programed nvr crc32 and set download flag")
    flash.nvr_crccal_flg_write(Flash.NVR_DLD_FLAG_VAL, crcAccum_nvr)

    time.sleep(3)
    stream = flash.rb(Flash.NVR_FLAGS_ADDR, 0x100)
    # print(stream)
    rsp = {}
    rsp['crcAccum_nvr'] = struct.unpack('<I', stream[0x0:0x4])[0]
    rsp['flag_nvr'] = struct.unpack('B', stream[0x4:0x5])[0]
    # rsp['crcAccum_usernvr'] = struct.unpack('<H', stream[0x5:0x7])[0]
    # rsp['crcAccum_usernvr_len'] = struct.unpack('<H', stream[0x7:0x9])[0]
    # rsp['flag_usernvr'] = struct.unpack('B', stream[0x9:0xa])[0]
    print("crcAccum_nvr = {:#x}, flag_nvr = {:#x}".format(rsp['crcAccum_nvr'], rsp['flag_nvr']))
    # print("crcAccum_usernvr = {:#x}, flag_usernvr = {:#x}".format(rsp['crcAccum_usernvr'], rsp['flag_usernvr']))

    if (rsp['crcAccum_nvr'] == crcAccum_nvr and rsp['flag_nvr'] == Flash.NVR_DLD_FLAG_VAL):
        print("NVR CRC OK")
    else:
        print("NVR CRC failed, please download again.")

def downloadUserNVRFile(flash, filename):
    from openpyxl import load_workbook
    wb = load_workbook(filename, data_only=True)
    user_nvr1 = wb['Sheet5']
    user_nvr2 = wb['Sheet6']
    usernvr_sheet = [user_nvr1,user_nvr2]
    User_NVR = []
    len_user_nvr = 118

    for idx, sheet in enumerate(usernvr_sheet):
        i = 0
        while i < 0x80:
            User_NVR.append(sheet['D%d' % (4 + i)].value)
            # if i == 0xA and idx == 0:
            #     len_user_nvr = user_nvr1['D%d' % (4 + i)].value
            i += 1

    print("len_user_nvr:", len_user_nvr)
    User_NVR = User_NVR[:len_user_nvr]
    print("User_NVR:{}, len:{}".format(User_NVR, len(User_NVR)))
    if len_user_nvr > 128:
        print("invalid len:{}".format(len_user_nvr))
        sys.exit(1)
    crcAccum_user = CRC16(DEFAULT_CRC16_INIT_VALUE, User_NVR, len_user_nvr)

    print('crcAccum_user=', hex(crcAccum_user))
    # sys.exit(0)

    sheetDataStream_user = bytearray()
    for i,value in enumerate(User_NVR):
        sheetDataStream_user.extend(struct.pack('<B', value))
    sheetDataStream_user.extend(struct.pack('<B', (crcAccum_user >> 0) & 0xff))
    sheetDataStream_user.extend(struct.pack('<B', (crcAccum_user >> 8) & 0xff))

    user_nvr_data_sector = int(Flash.USER_NVR_ADDR / Flash.SECTOR_SIZE)
    print("erased user_nvr_data_sector:{:#x}".format(user_nvr_data_sector))
    flash.erase_sector(user_nvr_data_sector)
    print("clear user nvr download flag")
    flash.user_nvr_crccal_flg_clear()

    print("programed user nvr")
    flash.program_bulk(Flash.USER_NVR_ADDR, sheetDataStream_user)

    print("programed user nvr crc16 and set download flag")
    flash.user_nvr_crccal_flg_write(Flash.USERNVR_DLD_FLAG_VAL, len_user_nvr, crcAccum_user)

    time.sleep(3)
    stream = flash.rb(Flash.NVR_FLAGS_ADDR, 0x100)
    # print(stream)
    rsp = {}
    # rsp['crcAccum_nvr'] = struct.unpack('<I', stream[0x0:0x4])[0]
    # rsp['flag_nvr'] = struct.unpack('B', stream[0x4:0x5])[0]
    rsp['crcAccum_usernvr'] = struct.unpack('<H', stream[0x5:0x7])[0]
    rsp['crcAccum_usernvr_len'] = struct.unpack('<H', stream[0x7:0x9])[0]
    rsp['flag_usernvr'] = struct.unpack('B', stream[0x9:0xa])[0]
    # print("crcAccum_nvr = {:#x}, flag_nvr = {:#x}".format(rsp['crcAccum_nvr'], rsp['flag_nvr']))
    print("crcAccum_usernvr = {:#x}, flag_usernvr = {:#x}".format(rsp['crcAccum_usernvr'], rsp['flag_usernvr']))

    if (rsp['crcAccum_usernvr'] == crcAccum_user and rsp['flag_usernvr'] == Flash.USERNVR_DLD_FLAG_VAL):
        print("USER NVR CRC OK")
    else:
        print("USER NVR CRC failed, please download again.")

def downloadAllNVRFile(flash, filename):
    from openpyxl import load_workbook
    wb = load_workbook(filename, data_only=True)
    nvr1 = wb['Sheet1']
    nvr2 = wb['Sheet2']
    nvr3 = wb['Sheet3']
    nvr4 = wb['Sheet4']
    user_nvr1 = wb['Sheet5']
    user_nvr2 = wb['Sheet6']
    nvr_sheet = [nvr1,nvr2,nvr3,nvr4]
    usernvr_sheet = [user_nvr1,user_nvr2]
    NVR = []
    User_NVR = []
    len_user_nvr = 0
    for idx, sheet in enumerate(nvr_sheet):
        i = 0
        while i < 0x80:
            NVR.append(sheet['D%d' % (4 + i)].value)
            i += 1
    for idx, sheet in enumerate(usernvr_sheet):
        i = 0
        while i < 0x80:
            User_NVR.append(sheet['D%d' % (4 + i)].value)
            # if i == 0xA and idx == 0:
            #     len_user_nvr = user_nvr1['D%d' % (4 + i)].value
            i += 1
    len_user_nvr = 118
    print("NVR:", NVR)
    print("len_user_nvr:", len_user_nvr)
    User_NVR = User_NVR[:len_user_nvr]
    print("User_NVR:{}, len:{}".format(User_NVR, len(User_NVR)))
    if len_user_nvr > 128:
        print("invalid len:{}".format(len_user_nvr))
        sys.exit(1)
    crcAccum_nvr = CRC32(DEFAULT_CRC32_INIT_VALUE, NVR, 0x200)
    crcAccum_user = CRC16(DEFAULT_CRC16_INIT_VALUE, User_NVR, len_user_nvr)

    print('crcAccum_nvr=', hex(crcAccum_nvr))
    print('crcAccum_user=', hex(crcAccum_user))
    # sys.exit(0)
    sheetDataStream_nvr = bytearray()
    for i,value in enumerate(NVR):
        sheetDataStream_nvr.extend(struct.pack('<B', value))

    sheetDataStream_user = bytearray()
    for i,value in enumerate(User_NVR):
        sheetDataStream_user.extend(struct.pack('<B', value))
    sheetDataStream_user.extend(struct.pack('<B', (crcAccum_user >> 0) & 0xff))
    sheetDataStream_user.extend(struct.pack('<B', (crcAccum_user >> 8) & 0xff))

    nvrdataSector = int(Flash.NVR1_2_TABLE_START_ADDR / Flash.SECTOR_SIZE)
    print("erased nvr sector:{:#x}".format(nvrdataSector))
    flash.erase_sector(nvrdataSector)
    print("clear nvr download flag and crc val")
    flash.nvr_crccal_flg_clear()

    user_nvr_data_sector = int(Flash.USER_NVR_ADDR / Flash.SECTOR_SIZE)
    print("erased user_nvr_data_sector:{:#x}".format(user_nvr_data_sector))
    flash.erase_sector(user_nvr_data_sector)
    print("clear user nvr download flag")
    flash.user_nvr_crccal_flg_clear()

    print("programed nvr")
    flash.program_bulk(Flash.NVR1_2_TABLE_START_ADDR, sheetDataStream_nvr)
    print("programed user nvr")
    flash.program_bulk(Flash.USER_NVR_ADDR, sheetDataStream_user)

    print("programed nvr crc32 and set download flag")
    flash.nvr_crccal_flg_write(Flash.NVR_DLD_FLAG_VAL, crcAccum_nvr)
    print("programed user nvr crc16 and set download flag")
    flash.user_nvr_crccal_flg_write(Flash.USERNVR_DLD_FLAG_VAL, len_user_nvr, crcAccum_user)

    time.sleep(3)
    stream = flash.rb(Flash.NVR_FLAGS_ADDR, 0x100)
    # print(stream)
    rsp = {}
    rsp['crcAccum_nvr'] = struct.unpack('<I', stream[0x0:0x4])[0]
    rsp['flag_nvr'] = struct.unpack('B', stream[0x4:0x5])[0]
    rsp['crcAccum_usernvr'] = struct.unpack('<H', stream[0x5:0x7])[0]
    rsp['crcAccum_usernvr_len'] = struct.unpack('<H', stream[0x7:0x9])[0]
    rsp['flag_usernvr'] = struct.unpack('B', stream[0x9:0xa])[0]
    print("crcAccum_nvr = {:#x}, flag_nvr = {:#x}".format(rsp['crcAccum_nvr'], rsp['flag_nvr']))
    print("crcAccum_usernvr = {:#x}, flag_usernvr = {:#x}".format(rsp['crcAccum_usernvr'], rsp['flag_usernvr']))

    if (rsp['crcAccum_nvr'] == crcAccum_nvr and rsp['flag_nvr'] == Flash.NVR_DLD_FLAG_VAL):
        print("NVR CRC OK")
    else:
        print("NVR CRC failed, please download again.")

    if (rsp['crcAccum_usernvr'] == crcAccum_user and rsp['flag_usernvr'] == Flash.USERNVR_DLD_FLAG_VAL):
        print("USER NVR CRC OK")
    else:
        print("USER NVR CRC failed, please download again.")

def eraseAllNVR(flash):
    eraseModuleNVR(flash)
    eraseUserNVR(flash)

def eraseModuleNVR(flash):
    flash.nvr_crccal_flg_clear()
    flash.erase_sector(int(flash.NVR1_2_TABLE_START_ADDR / flash.SECTOR_SIZE))

def eraseUserNVR(flash):
    flash.user_nvr_crccal_flg_clear()
    flash.erase_sector(int(flash.USER_NVR_ADDR / flash.SECTOR_SIZE))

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
