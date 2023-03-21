'''
usage:
elog.enable                                         #get/set eventlog enable
elog.level                                          #get/set eventlog level
elog.dispAll()                                      #disp all logs
elog.disp(10)                                       #disp latest 10 logs
elog.exportAll(log_dir="../../Release/EventLog")    #export all logs
elog.export(10,log_dir="../../Release/EventLog")    #export latest 10 logs
elog.exportAll()                                    #export all logs
elog.export(10)                                     #export latest 10 logs

elog.export_via_900a(log_dir='../Release/EventLog') # export latest 100 logs, supported version>=0x01010B00
elog.export_new(10,log_dir='../Release/EventLog')   # export latest 10 logs, supported version>=0x01010B00
elog.exportAll_new(log_dir='../Release/EventLog')   # #export all logs, supported version>=0x01010B00
'''

import struct
import sys
import os
import time
from .broker import Broker
from .flash import Flash
from .ain import Ain
from .aout import Aout
from .dpin import DPin
from .version import Version



def logIndexToAddr(log_index): # log start addr
    log_addr = Flash.LOG_DATA_BASE + \
               ((log_index // EventLog.LOG_NUM_1SECTOR) % 8) * Flash.SECTOR_SIZE + \
               (log_index % EventLog.LOG_NUM_1SECTOR) * EventLog.LOG_SIZE
    if log_addr > Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE - EventLog.LOG_SIZE:
        log_addr = Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE - EventLog.LOG_SIZE
    return log_addr

def logIndexToOffsetInSector(log_index):
    return log_index % EventLog.LOG_NUM_1SECTOR


class EventLog:
    MAX_COUNT_1CYCLE = 100
    LOG_SIZE = 16                                           # bytes
    LOG_NUM_1SECTOR = Flash.SECTOR_SIZE//LOG_SIZE           # 256 = 4096/16
    LOG_SECTOR_NUM = Flash.LOG_DATA_SIZE//Flash.SECTOR_SIZE # 8 sectors in total
    LOG_MAX_NUM = LOG_NUM_1SECTOR * LOG_SECTOR_NUM          # 2048
    INDEX_SIZE = 4                                          # bytes
    INDEX_NUM_1SECTOR = Flash.SECTOR_SIZE//INDEX_SIZE       # 1024 = 4096/4

    # 0: ASSERT ,1: ERROR, 2:WARNING ,3:INFO, 4: DEBUG, 5: VERBOSE
    LEVEL = '''
        LEVEL_ASSERT
        LEVEL_ERROR
        LEVEL_WARNING
        LEVEL_INFO
        LEVEL_DEBUG
        LEVEL_VERBOSE
        '''.split()

    TYPES = '''
        FAULT
        FSM
        MSA
        CDM
        DSP
        ITLA
        HTP
        CTRL
        AIN
        AOUT
        DIO
        OTHER
        '''.split()

    FAULT_ID = '''
        RSVD0
        FAULT_CRC_CHECKSUM
        RSVD2
        RSVD3
        RSVD4
        FAULT_POWER_SUPPLY
        FAULT_FLASH_INIT
        FAULT_DSP_JUN_TEMP
        FAULT_LASER_TEMP
        FAULT_CASE_TEMP
        FAULT_DSP_VCC
        FAULT_CDM_TEC
        RSVD12
        RSVD13
        RSVD14
        FAULT_OTHER
        '''.split()

    FAULT_INFO = '''
        NONE
        FAULT_OTHER_I2C
        FAULT_OTHER_SPI
        FAULT_OTHER_UART
        FAULT_OTHER_LTC_RW
        FAULT_OTHER_RSVD5
        FAULT_OTHER_SET_MAIN_5272_R
        FAULT_OTHER_SET_ABC_VGA_R
        FAULT_OTHER_UART_ITLA
        FAULT_OTHER_CDM_REGW
        FAULT_OTHER_RSVD10
        FAULT_OTHER_IMC
        FAULT_OTHER_INVALID_DSP_FW
        '''.split()

    FSM_ID = '''
        state_Reset
        state_Initialize
        state_LowPower
        state_HighPowerUp
        state_TxOff
        state_TxTurnOn
        state_Ready
        state_TxTurnOff
        state_HighPowerDown 
        state_Fault
        '''.split()

    FSM_INFO = '''
        ENTER
        EXIT
        '''.split()

    HTP_ID = '''
        HTP_CASE
        HTP_ITLA_CASE
        HTP_ITLA_TEC
        HTP_DSP
        HTP_CDM_DRV
        HTP_CDM_TEC
        HTP_MCU_MAIN
        HTP_MCU_SLAVE
        HTP_AD5592_1
        HTP_AD5592_2
        '''.split()

    CTRL_ID = '''
        ABC
        APC
        APC_SOA
        CDM_TEC
        '''.split()

    # lock info unsupported
    CTRL_INFO = '''
        SERVICE
        LOCK
        '''.split()

    def __init__(self, broker):
        self._b = broker
        self._f = Flash(broker)
        self._boot_count = 0
        self._log_max_index = 0
        self._log_min_index = 0
        self._max_index_log_addr = 0
        self._min_index_log_addr = 0
        self._index_list = []
        self._log_len = 0
        self.raw_data_log = bytearray()
        self.raw_data_log_idx_list =[]
        self._initialized = False
        # ver = Version(self._b)
        # self.supported_fsm_state = ver.active_fw_version()>=0x01010B00

    def initialize(self):
        ver = Version(self._b)
        self.supported_fsm_state = ver.active_fw_version()>=0x01010B00
        self._initialized = True

    @property
    def level(self):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        level_idx = self._b.mdio_read(0xd816) &0xff
        print(self.LEVEL[level_idx])
        return level_idx

    @level.setter
    def level(self, v):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        self._b.mdio_write_bitx(0xd816, 7, 0, v)

    @property
    def enable(self):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        val = (self._b.mdio_read(0xd816) >> 8) &0b1
        return val==0

    @enable.setter
    def enable(self, v):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        self._b.mdio_write_bit(0xd816, 8, 0 if v else 1)

    def eraseAll(self):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        self._b.mdio_write_bit(0xd816, 15, 1)
        # print("Erasing Event Log Index Sector ... ", end='', flush=True)
        # self._f.erase_sector(Flash.LOG_INDEX_BASE // Flash.SECTOR_SIZE)
        # print('Done.')
        # print("Erasing Event Log boot count ... ", end='', flush=True)
        # self._f.erase_sector(Flash.LOG_BOOT_COUNT // Flash.SECTOR_SIZE)
        # print('Done.')
        # sector_number = Flash.LOG_DATA_SIZE // Flash.SECTOR_SIZE  # sector_number = 8
        # for i in range(sector_number):
        #     self._f.erase_sector(Flash.LOG_DATA_BASE // Flash.SECTOR_SIZE + i)
        #     print("\rErase Log Record Sector {}/{} ...".format(i, sector_number-1), end='', flush=True)
        # print("\nErase Log Record Sectors Done")

    # elog.export_via_900a(log_dir='../Release/EventLog'), supported version>=0x01010B00
    # export max 100 lateset elogs via 0x900a.bit2
    def export_via_900a(self, log_dir=None):
        time_start = time.time()
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        self._b.mdio_write_bit(0x900a,2,1)
        time.sleep(1)
        result = {}
        data_len = self._b.mdio_read(0xac01)
        if data_len < 1:
            print("command error")
            return
        log_count = (data_len - 1) // 10    # 1 log record using 20bytes(10 regs) = 16bytes(log) + 4byte(index)
        remain_count = self._b.mdio_read(0xac02)
        print("log_count={}, remain_count={}".format(log_count, remain_count))
        result_list = []
        for i in range(log_count):
            data = self._b.mdio_read_bytearray(0xac03 + i * 10, 10) # 1 log record using 20bytes(10 regs)
            result_list.append(self.get_log_info(data))

        if log_dir == None:
            log_dir = "../../Release/EventLog"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        run_ver = Version(self._b)
        log_file = open(os.path.join(log_dir, "elog_SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                                 hex(run_ver.active_fw_version()),
                                                                                 time.strftime("%Y%m%d-%H-%M-%S"))),
                        'w')
        log_file.write('index, level, bootcount, timestamp, type, id, info, fsm\n')
        for result in result_list:
            log_file.write('{},{},{},{},{},{},{},{}\n'.format(
                result["Index"],
                result["Level"],
                result["bootcount"],
                result["timestamp"],
                result["type"],
                result["id"],
                result["info"],
                result["fsm"]
            ))
            log_file.flush()
        log_file.close()
        print("Export finished, time used = {:.3f} s".format(time.time() - time_start))

    # elog.export_new(10,log_dir='../Release/EventLog'), supported version>=0x01010B00
    def export_new(self, latest_num=1,log_dir=None):
        time_start = time.time()
        result_list = self.read_count_log(latest_num)
        if log_dir==None:
            log_dir = "../../Release/EventLog"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        run_ver = Version(self._b)
        log_file = open(os.path.join(log_dir, "elog_SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                                 hex(run_ver.active_fw_version()),
                                                                                 time.strftime("%Y%m%d-%H-%M-%S"))), 'w')
        log_file.write('index, level, bootcount, timestamp, type, id, info, fsm\n')
        for result in result_list:
            log_file.write('{},{},{},{},{},{},{},{}\n'.format(
                result["Index"],
                result["Level"],
                result["bootcount"],
                result["timestamp"],
                result["type"],
                result["id"],
                result["info"],
                result["fsm"]
            ))
            log_file.flush()
        log_file.close()
        print("Export finished, time used = {:.3f} s".format(time.time() - time_start))

    # elog.exportAll_new(log_dir='../Release/EventLog'), supported version>=0x01010B00
    def exportAll_new(self, log_dir=None):
        time_start=time.time()
        result_list = self.read_all_log()
        if log_dir == None:
            log_dir = "../../Release/EventLog"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        run_ver = Version(self._b)
        log_file = open(os.path.join(log_dir, "elog_SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                                 hex(run_ver.active_fw_version()),
                                                                                 time.strftime("%Y%m%d-%H-%M-%S"))),
                        'w')
        log_file.write('index, level, bootcount, timestamp, type, id, info, fsm\n')
        for result in result_list:
            log_file.write('{},{},{},{},{},{},{},{}\n'.format(
                result["Index"],
                result["Level"],
                result["bootcount"],
                result["timestamp"],
                result["type"],
                result["id"],
                result["info"],
                result["fsm"]
            ))
            log_file.flush()
        log_file.close()
        print("Export finished, time used = {:.3f} s".format(time.time()-time_start))

    # supported version>=0x01010B00
    def read_all_log(self):
        log_info = []
        log_idx = 0
        log_count = self.MAX_COUNT_1CYCLE
        ret = self.read_log(log_idx,log_count)
        remain_count = ret["remain_count"]
        log_count = ret["log_count"]
        log_info += (ret["log_info"])
        print("remain_count:{} ".format(remain_count))
        while remain_count>0:
            log_idx += log_count
            ret = self.read_log(log_idx, log_count)
            remain_count = ret["remain_count"]
            log_info += (ret["log_info"])
            print("remain_count:{} ".format(remain_count))
        return log_info

    # supported version>=0x01010B00
    def read_count_log(self,count):
        log_info = []
        log_idx = 0
        log_count = self.MAX_COUNT_1CYCLE if count>self.MAX_COUNT_1CYCLE else count
        ret = self.read_log(log_idx, log_count)
        remain_count = ret["remain_count"]
        log_count = ret["log_count"]
        log_info +=(ret["log_info"])
        count -= log_count
        print("left:{},remain_count:{} ".format(count,remain_count))
        while remain_count > 0 and count>0:
            log_idx += log_count
            log_count = self.MAX_COUNT_1CYCLE if count > self.MAX_COUNT_1CYCLE else count
            ret = self.read_log(log_idx, log_count)
            remain_count = ret["remain_count"]
            log_count = ret["log_count"]
            log_info +=(ret["log_info"])
            count -= log_count
            print("left:{},remain_count:{} ".format(count, remain_count))

        return log_info

    # supported version>=0x01010B00
    # count: max 100
    def read_log(self, idx_offset, count):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac02, 0x1)
        self._b.mdio_write(0xac03, idx_offset)
        self._b.mdio_write(0xac04, count)
        self._b.mdio_write(0xac01, 3)
        self._b.mdio_write(0xac00, 0x1e07)
        while self._b.cdb_cip():
            pass
        result = {}
        data_len = self._b.mdio_read(0xac01)
        if data_len<1:
            print("command error")
            return
        log_count = (data_len -1)//10 # 1 log record using 20bytes(10 regs) = 16bytes(log) + 4byte(index)
        result["log_count"] = log_count
        result["remain_count"] = self._b.mdio_read(0xac02)
        ret = []
        for i in range(log_count):
            data = self._b.mdio_read_bytearray(0xac03 + i * 10, 10) # 1 log record using 20bytes(10 regs)
            ret.append(self.get_log_info(data))
        # for item in ret:
        #     print(item)
        result["log_info"] = ret
        return result

    def get_log_info(self,data): # data: bytearray(),len = 20
        if not self._initialized:
            self.initialize()
        result = {}
        elog_index = struct.unpack('<I', data[0:4])[0]
        elog_raw = data[4: 20]
        # print("raw_data_start={}, idx={}, elog_raw={}".format(raw_data_start, log_idx, elog_raw))
        elog_level = (struct.unpack('<H', elog_raw[0:2])[0] >> 0) & 0x7
        elog_type = (struct.unpack('<H', elog_raw[0:2])[0] >> 3) & 0x1f
        elog_id = (struct.unpack('<H', elog_raw[0:2])[0] >> 8) & 0xff
        elog_bootcount = struct.unpack('<H', elog_raw[2:4])[0]
        elog_timestamp = struct.unpack('<f', elog_raw[4:8])[0]
        elog_recordraw = elog_raw[8:16]
        result["Index"] = elog_index
        result["Level"] = self.LEVEL[elog_level]
        result["bootcount"] = elog_bootcount
        result["timestamp"] = round(elog_timestamp, 2)
        result["type"] = self.TYPES[elog_type]
        if 'FAULT' == result["type"]:
            result["id"] = self.FAULT_ID[elog_id]
            result["info"] = self.FAULT_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
        elif 'FSM' == result["type"]:
            result["id"] = self.FSM_ID[elog_id]
            result["info"] = self.FSM_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
        elif 'MSA' == result["type"]:
            result["id"] = 0
            addr = (struct.unpack('<H', elog_recordraw[0:2])[0])
            val = (struct.unpack('<H', elog_recordraw[2:4])[0])
            oldval = (struct.unpack('<H', elog_recordraw[4:6])[0])
            result["info"] = "addr = {:#x}; val = {:#x}; oldval = {:#x}".format(addr,val,oldval)
            # result["info"] = {}
            # result["info"]["addr"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[0:2])[0])
            # result["info"]["val"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[2:4])[0])
            # result["info"]["oldval"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[4:6])[0])
        elif 'HTP' == result["type"]:
            result["id"] = self.HTP_ID[elog_id]
            temp = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
            count = struct.unpack('<H', elog_recordraw[4:6])[0]
            result["info"] = "temp = {:.02f}; count = {};".format(temp,count)
        elif 'CTRL' == result["type"]:
            result["id"] = self.CTRL_ID[elog_id]
            action_type = self.CTRL_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
            action_val = struct.unpack('<H', elog_recordraw[2:4])[0]
            result["info"] = "action_type = {}; action_val={}".format(action_type,action_val)
            # result["info"] = {}
            # result["info"]["action_type"] = self.CTRL_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
            # result["info"]["action_val"] = struct.unpack('<H', elog_recordraw[2:4])[0]
        elif 'AIN' == result["type"]:
            result["id"] = Ain.IDS[elog_id]
            result["info"] = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
        elif 'AOUT' == result["type"]:
            result["id"] = Aout.IDS[elog_id]
            result["info"] = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
        elif 'DIO' == result["type"]:
            result["id"] = DPin.IDS[elog_id]
            result["info"] = struct.unpack('<H', elog_recordraw[0:2])[0]
        elif 'ITLA' == result["type"]:
            result["id"] = 0
            result["info"] = struct.unpack('<H', elog_recordraw[0:2])[0]
            itla_command=[]
            itla_response=[]
            for i in range(4):
                itla_command.append(struct.unpack('<B', elog_recordraw[i: i+1])[0])
                itla_response.append(struct.unpack('<B', elog_recordraw[i+4: i + 1 +4])[0])
            result["info"] = "cmd=[{} {} {} {}]; resp=[{} {} {} {}]".format(
                itla_command[0], itla_command[1], itla_command[2], itla_command[3],
                itla_response[0], itla_response[1], itla_response[2], itla_response[3],)
            # print(result["info"])
        else:
            result["id"] = 0
            result["info"] = "unknown"
        if self.supported_fsm_state and 'ITLA' != result["type"]: # type_itla has no fsm info
            fsm_id = struct.unpack('<B', elog_recordraw[7:8])[0]
            if fsm_id < 10 and fsm_id > 0: # reset state has no event log
                result["fsm"] = self.FSM_ID[fsm_id]
            else:
                result["fsm"] = 'UNKOWN'
        else:
            result["fsm"] = 'UNKOWN'
        # print(result)
        return result

    def get_boot_count(self):
        self._boot_count = struct.unpack('<I', self._f.rb(Flash.LOG_BOOT_COUNT, 4))[0]
        return self._boot_count

    # Below are old implement of load/export
    def load_index_list(self):
        self.get_boot_count()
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
                self._log_max_index = 0
                self._log_min_index = 0
                self._max_index_log_addr = 0
                self._min_index_log_addr = 0
                self._index_list = []
                self._log_len = 0
                print('No logs.')
                return
            elif 0 < last_index:
                self._log_max_index = index_list_raw[last_index - 1]
        else:
            self._log_max_index = max(index_list_raw)

        if self._log_max_index >= EventLog.LOG_MAX_NUM: # latest sector is erased, so min_index_addr is the first addr of next sector
            self._log_len = EventLog.LOG_NUM_1SECTOR*(EventLog.LOG_SECTOR_NUM-1) + (self._log_max_index + 1) % EventLog.LOG_NUM_1SECTOR
            self._log_min_index = self._log_max_index - self._log_len + 1
        else:
            self._log_len = self._log_max_index + 1
            self._log_min_index = self._log_max_index - self._log_len + 1
        self._index_list =[]
        for i in range(self._log_min_index, self._log_max_index+1, 1):
            self._index_list.append(i)
        # print("index_list:{}, len = {}".format(self._index_list, self._log_len))
        print("log_len = {}".format(self._log_len))
        assert len(self._index_list) == self._log_len
        self._min_index_log_addr = logIndexToAddr(self._log_min_index)
        self._max_index_log_addr = logIndexToAddr(self._log_max_index)
        print("log_min_index:{}".format(self._log_min_index), flush=True)
        print("log_max_index:{}".format(self._log_max_index), flush=True)
        print("min_index_log_addr:{:#x}".format(self._min_index_log_addr), flush=True)
        print("max_index_log_addr:{:#x}".format(self._max_index_log_addr), flush=True)

    def load(self, latest_num=1, reload_index=True):
        if reload_index:
            self.load_index_list()
        if self._log_len == 0:
            print('No logs.')
            return
        if latest_num > self._log_len:
            latest_num = self._log_len
        if latest_num < 1:
            latest_num = 1
        print("Get resent {} valid log...".format(latest_num))
        if self._min_index_log_addr <= self._max_index_log_addr:
            start_addr = self._max_index_log_addr - (latest_num-1)*EventLog.LOG_SIZE
            end_addr = self._max_index_log_addr + EventLog.LOG_SIZE
            print("start_addr:{:#x}, end_addr:{:#x}".format(start_addr, end_addr))
            # return
            self.raw_data_log = self._f.rb2_bulk(start_addr, end_addr - start_addr)

        else:
            len1 = (self._max_index_log_addr + EventLog.LOG_SIZE - Flash.LOG_DATA_BASE) // EventLog.LOG_SIZE
            len2 = (Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE - self._min_index_log_addr) // EventLog.LOG_SIZE
            assert (len1+len2) == self._log_len
            if latest_num <= len1:
                start_addr = self._max_index_log_addr - (latest_num-1)*EventLog.LOG_SIZE
                end_addr = self._max_index_log_addr + EventLog.LOG_SIZE
                print("start_addr:{:#x}, end_addr:{:#x}".format(start_addr, end_addr))
                # return
                self.raw_data_log = self._f.rb2_bulk(start_addr, end_addr - start_addr)

            elif latest_num > len1:
                start_addr1 = self._max_index_log_addr - (len1-1)*EventLog.LOG_SIZE
                end_addr1 = self._max_index_log_addr + EventLog.LOG_SIZE
                assert (start_addr1 == Flash.LOG_DATA_BASE)
                print("start_addr1:{:#x}, end_addr1:{:#x}, len={}".format(start_addr1, end_addr1, len1))

                start_addr2 = Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE - (latest_num-len1)*EventLog.LOG_SIZE
                end_addr2 = Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE
                print("start_addr2:{:#x}, end_addr2:{:#x}, len={}".format(start_addr2, end_addr2,latest_num-len1))
                # return
                self.raw_data_log = self._f.rb2_bulk(start_addr2, end_addr2 - start_addr2)
                self.raw_data_log += self._f.rb2_bulk(start_addr1, end_addr1 - start_addr1)


        self.raw_data_log_idx_list = self._index_list[(-1 * latest_num):]
        # print("raw_data_log_idx_list:{}".format(self.raw_data_log_idx_list))
        # print("raw_data_log len is {}".format(len(self.raw_data_log)))
        print("Done")

    def disp_one(self, log_idx):
        if not self._initialized:
            self.initialize()
        if len(self._index_list) == 0:
            print('No logs.')
            return
        if log_idx > len(self._index_list) -1 or log_idx < 0:
            print("exceed max log index")
            return
        result = {}
        elog_index = self._index_list[log_idx]
        raw_data_start = self.raw_data_log_idx_list.index(elog_index)
        elog_raw = self.raw_data_log[raw_data_start*16 : (raw_data_start+1)*16]
        # print("raw_data_start={}, idx={}, elog_raw={}".format(raw_data_start, log_idx, elog_raw))
        elog_level = (struct.unpack('<H',elog_raw[0:2])[0] >> 0) &0x7
        elog_type = (struct.unpack('<H',elog_raw[0:2])[0] >> 3 ) &0x1f
        elog_id = (struct.unpack('<H', elog_raw[0:2])[0] >> 8) & 0xff
        elog_bootcount = struct.unpack('<H', elog_raw[2:4])[0]
        elog_timestamp = struct.unpack('<f', elog_raw[4:8])[0] # unit: s
        elog_recordraw = elog_raw[8:16]
        result["Index"] = elog_index
        result["Level"] = self.LEVEL[elog_level]
        result["bootcount"] = elog_bootcount
        result["timestamp"] = round(elog_timestamp,2)
        result["type"] = self.TYPES[elog_type]
        if 'FAULT' == result["type"]:
            result["id"] = self.FAULT_ID[elog_id]
            result["info"] = self.FAULT_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
        elif 'FSM' == result["type"]:
            result["id"] = self.FSM_ID[elog_id]
            result["info"] = self.FSM_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
        elif 'MSA' == result["type"]:
            result["id"] = 0
            addr = (struct.unpack('<H', elog_recordraw[0:2])[0])
            val = (struct.unpack('<H', elog_recordraw[2:4])[0])
            oldval = (struct.unpack('<H', elog_recordraw[4:6])[0])
            result["info"] = "addr = {:#x}; val = {:#x}; oldval = {:#x}".format(addr, val, oldval)
            # result["info"] = {}
            # result["info"]["addr"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[0:2])[0])
            # result["info"]["val"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[2:4])[0])
            # result["info"]["oldval"] = "{:#x}".format(struct.unpack('<H', elog_recordraw[4:6])[0])
        elif 'HTP' == result["type"]:
            result["id"] = self.HTP_ID[elog_id]
            temp = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
            count = struct.unpack('<H', elog_recordraw[4:6])[0]
            result["info"] = "temp = {:.02f}; count = {};".format(temp, count)
        elif 'CTRL' == result["type"]:
            result["id"] = self.CTRL_ID[elog_id]
            action_type = self.CTRL_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
            action_val = struct.unpack('<H', elog_recordraw[2:4])[0]
            result["info"] = "action_type = {}; action_val={}".format(action_type, action_val)
            # result["info"] = {}
            # result["info"]["action_type"] = self.CTRL_INFO[struct.unpack('<H', elog_recordraw[0:2])[0]]
            # result["info"]["action_val"] = struct.unpack('<H', elog_recordraw[2:4])[0]
        elif 'AIN' == result["type"]:
            result["id"] = Ain.IDS[elog_id]
            result["info"] = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
        elif 'AOUT' == result["type"]:
            result["id"] = Aout.IDS[elog_id]
            result["info"] = round(struct.unpack('<f', elog_recordraw[0:4])[0], 2)
        elif 'DIO' == result["type"]:
            result["id"] = DPin.IDS[elog_id]
            result["info"] = struct.unpack('<H', elog_recordraw[0:2])[0]
        else:
            result["info"] = "unknown"
        if self.supported_fsm_state:
            fsm_id = struct.unpack('<B', elog_recordraw[7:8])[0]
            if fsm_id < 10 and fsm_id > 0:  # reset state has no event log
                result["fsm"] = self.FSM_ID[fsm_id]
            else:
                result["fsm"] = 'UNKOWN'
        else:
            result["fsm"] = 'UNKOWN'
        # print(result)
        return result

    def disp(self, latest_num=1, reload=True, reload_index=True):
        if reload_index:
            self.load_index_list()
        if reload:
            self.load(latest_num=latest_num, reload_index=False)
        if len(self._index_list) == 0:
            print('No logs.')
            return
        if latest_num < 1:
            latest_num = 1
        if latest_num > self._log_len:
            latest_num = self._log_len
        for idx in range(self._log_len - 1, self._log_len - 1- latest_num, -1):
            self.disp_one(idx)

    def dispAll(self, reload=True):
        self.load_index_list()
        self.disp(self._log_len, reload=reload, reload_index=False)

    def export(self, latest_num=1,log_dir=None, reload=True, reload_index=True):
        if reload_index:
            self.load_index_list()
        if reload:
            self.load(latest_num=latest_num, reload_index=False)
        if len(self._index_list) == 0:
            print('No logs.')
            return
        if latest_num < 1:
            latest_num = 1
        if latest_num > self._log_len:
            latest_num = self._log_len
        result_list = []
        for idx in range(self._log_len - 1, self._log_len - 1 - latest_num, -1):
            result_list.append(self.disp_one(idx))

        if log_dir==None:
            log_dir = "../../Release/EventLog"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        run_ver = Version(self._b)
        log_file = open(os.path.join(log_dir, "elog_SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                                 hex(run_ver.active_fw_version()),
                                                                                 time.strftime("%Y%m%d-%H-%M-%S"))), 'w')
        log_file.write('index, level, bootcount, timestamp, type, id, info, fsm\n')
        for result in result_list:
            log_file.write('{},{},{},{},{},{},{},{}\n'.format(
                result["Index"],
                result["Level"],
                result["bootcount"],
                result["timestamp"],
                result["type"],
                result["id"],
                result["info"],
                result["fsm"]
            ))
            log_file.flush()
        log_file.close()

    def exportAll(self, log_dir=None, reload=True):
        self.load_index_list()
        self.export(latest_num=self._log_len, log_dir=log_dir, reload=reload, reload_index=False)

    # for debug, generate elog,
    def debug_gen_log(self,num):
        self.level = 5
        for i in range(num//4):
            print("cycle:{}".format(i))
            self._b.MOD_LOPWR = 0
            time.sleep(0.1)
            self._b.MOD_LOPWR = 1
            time.sleep(0.1)






