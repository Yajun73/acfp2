import struct
import sys
from .broker import Broker
from .flash import Flash

LEVEL = '''
    LEVEL_ASSERT = 0
    LEVEL_ERROR
    LEVEL_WARNING
    LEVEL_INFO
    LEVEL_DEBUG
    LEVEL_VERBOSE
    '''.split()

TYPES = '''
    FSM
    MSA
    CDM
    DSP
    HTP
    DDB
    RXLOS
    LATCH
    IMC
    ITLA
    AIN
    LTC
    AD5592
    DIO
    AOUT
    OTHER
    '''.split()

def logIndexToAddr(log_index):
    log_addr = Flash.LOG_DATA_BASE + \
               ((log_index // EventLog.LOG_NUM_1SECTOR) % 8) * Flash.SECTOR_SIZE + \
               (log_index % EventLog.LOG_NUM_1SECTOR) * EventLog.LOG_SIZE
    if log_addr > Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE:
        log_addr = Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE
    return log_addr

def logIndexToOffsetInSector(log_index):
    return log_index % EventLog.LOG_NUM_1SECTOR


class EventLog:
    LOG_SIZE = 16  # bytes
    LOG_NUM_1SECTOR = 256  # 256 = 4096/16
    LOG_MAX_NUM = 256 * 8  # 2048
    INDEX_SIZE = 4  # bytes
    INDEX_NUM_1SECTOR = 1024  # 1024 = 4096/4

    def __init__(self, broker):
        self._b = broker
        self._f = Flash(broker)
        self._boot_count = 0
        self._log_max_index = 0
        self._index_list = []
        self.raw_data_log = bytearray()

    def eraseAll(self):
        print("Erasing Event Log Index Sector ... ", end='', flush=True)
        self._f.erase_sector(Flash.LOG_INDEX_BASE // Flash.SECTOR_SIZE)
        print('Done.')
        print("Erasing Event Log boot count ... ", end='', flush=True)
        self._f.erase_sector(Flash.LOG_BOOT_COUNT // Flash.SECTOR_SIZE)
        print('Done.')
        sector_number = Flash.LOG_DATA_SIZE // Flash.SECTOR_SIZE  # sector_number = 8
        for i in range(sector_number):
            self._f.erase_sector(Flash.LOG_DATA_BASE // Flash.SECTOR_SIZE + i)
            print("\rErase Log Record Sector {}/{} ...".format(i, sector_number-1), end='', flush=True)
        print("\nErase Log Record Sectors Done")

    def load(self):
        self._boot_count = struct.unpack('<I', self._f.rb(Flash.LOG_BOOT_COUNT, 4))[0]
        self._log_max_index = 0
        print("Get log index...")
        raw_data_index = self._f.rb_bulk(Flash.LOG_INDEX_BASE, Flash.SECTOR_SIZE)
        index_list_raw = []
        for i in range(EventLog.INDEX_NUM_1SECTOR):
            item = struct.unpack('<I', raw_data_index[i * 4: (i + 1) * 4])[0]
            index_list_raw.append(item)
        if 0xffffffff in index_list_raw:
            last_index = index_list_raw.index(0xffffffff)
            if 0 == last_index:
                self._index_list = index_list_raw[:last_index]
                self._log_max_index = -1
                print('No logs.')
                return
            elif 0 < last_index:
                self._log_max_index = index_list_raw[last_index - 1]
                self._index_list = index_list_raw[:last_index]
        else:
            self._index_list = index_list_raw
            self._log_max_index = index_list_raw[-1]

        print("log_max_index:{}".format(self._log_max_index),flush=True)
        print("index_list:{}".format(self._index_list),flush=True)
        print("Get valid log...")
        self.raw_data_log = self._f.rb_bulk(Flash.LOG_DATA_BASE, logIndexToAddr(self._log_max_index) + EventLog.LOG_SIZE - Flash.LOG_DATA_BASE)
        print("Done")

    def disp_one(self, log_idx):
        if len(self._index_list) == 0:
            print('No logs.')
            return
        if log_idx > self._log_max_index:
            print("exceed max log index")
            return
        elog_raw = self.raw_data_log[log_idx*16 : log_idx*16+16]
        elog_level = (struct.unpack('<H',elog_raw[0:2])[0] >> 0) &0x7
        elog_type = (struct.unpack('<H',elog_raw[0:2])[0] >> 3 ) &0x1f
        elog_id = (struct.unpack('<H', elog_raw[0:2])[0] >> 8) & 0xff
        elog_bootcount = struct.unpack('<H', elog_raw[2:4])[0]
        elog_timestamp = struct.unpack('<f', elog_raw[4:8])[0]
        elog_recordraw = elog_raw[8:16]
        print("{}\t"
              "{}\t"
              "{}\t"
              "id:{}\t"
              "bootcount:{}\t"
              "time:{:.1f}\t"
              "record_raw:{}".format(log_idx,
                                    LEVEL[elog_level],
                                    TYPES[elog_type],
                                    elog_id,
                                    elog_bootcount,
                                    elog_timestamp,
                                    elog_recordraw))

    def disp(self, len_log=1):
        if len(self._index_list) == 0:
            print('No logs.')
            return
        if len_log < 1:
            len_log = 1
        if len_log > self._log_max_index + 1:
            len_log = self._log_max_index + 1
        for i in range(len_log):
            self.disp_one(self._log_max_index - i)

    def dispAll(self):
        if len(self._index_list) == 0:
            print('No logs.')
            return
        len_log = self._log_max_index + 1
        for i in range(len_log):
            self.disp_one(self._log_max_index - i)


