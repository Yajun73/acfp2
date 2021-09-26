'''
usage:
python event_log.py -p COM3
python event_log.py --show -p COM3
python event_log.py --erase -p COM3

'''
import time
import struct
import argparse
import sys
import math
sys.path.append("..")

from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.ain import Ain

# static constexpr uint8_t FAULT_POWER_SUPPLY = 5;
# static constexpr uint8_t FAULT_DSP_JUN_TEMP = 7;
# static constexpr uint8_t FAULT_LASER_TEMP = 8;
# static constexpr uint8_t FAULT_CASE_TEMP = 9;
# static constexpr uint8_t FAULT_DSP_VCC = 10;
# static constexpr uint8_t FAULT_CDM_TEC = 11;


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

HTP_IDS = '''
    NONE
    ITLA_TEMP
    CASE_TEMP
    PCBA_TEMP
    DSP_TEMP
    DSP_LRX_TEMP
    '''.split()

RXLOS_IDS = '''
    RX_DELOS
    RX_LOS
    RX_LOS_HYST
    Trigger_LOS
    Trigger_DELOS
    RX_LOS_ADC
    RX_DELOS_ADC
    RX_LOS_HYST_ADC
    RX_LOS_INFO
    RX_LOS_QUICK
    RX_DELOS_QUICK
    '''.split()

LATCH_IDS = '''
    CDB1_COMPLETED       
    MODULE_STATE_CHANGED  
    CASE_TEMP_HIGH_ALARM  
    CASE_TEMP_LOW_ALARM
    CASE_TEMP_HIGH_WARNING
    CASE_TEMP_LOW_WARNING
    VCC33_HIGH_ALARM
    VCC33_LOW_ALARM

    VCC33_HIGH_WARNING
    VCC33_LOW_WARNING
    LASER_TEMP_HIGH_ALARM  
    LASER_TEMP_LOW_ALARM
    LASER_TEMP_HIGH_WARNING
    LASER_TEMP_LOW_WARNING
    VENDOR_MON_HIGH_ALARM  
    VENDOR_MON_LOW_ALARM

    VENDOR_MON_HIGH_WARNING
    VENDOR_MON_LOW_WARNING
    DATAPATH_STATE_CHANGED_LANE1  
    DATAPATH_STATE_CHANGED_LANE2
    DATAPATH_STATE_CHANGED_LANE3
    DATAPATH_STATE_CHANGED_LANE4
    DATAPATH_STATE_CHANGED_LANE5
    DATAPATH_STATE_CHANGED_LANE6

    DATAPATH_STATE_CHANGED_LANE7
    DATAPATH_STATE_CHANGED_LANE8
    MEDIA_LANE1_TX_FAULT  
    HOST_LANE1_TX_LOS     
    HOST_LANE2_TX_LOS
    HOST_LANE3_TX_LOS
    HOST_LANE4_TX_LOS
    HOST_LANE5_TX_LOS

    HOST_LANE6_TX_LOS
    HOST_LANE7_TX_LOS
    HOST_LANE8_TX_LOS
    HOST_LANE1_TX_CDR_LOL  
    HOST_LANE2_TX_CDR_LOL
    HOST_LANE3_TX_CDR_LOL
    HOST_LANE4_TX_CDR_LOL
    HOST_LANE5_TX_CDR_LOL

    HOST_LANE6_TX_CDR_LOL
    HOST_LANE7_TX_CDR_LOL
    HOST_LANE8_TX_CDR_LOL
    HOST_LANE1_TX_ADAPTIVE_EQ_FAULT 
    HOST_LANE2_TX_ADAPTIVE_EQ_FAULT
    HOST_LANE3_TX_ADAPTIVE_EQ_FAULT
    HOST_LANE4_TX_ADAPTIVE_EQ_FAULT
    HOST_LANE5_TX_ADAPTIVE_EQ_FAULT

    HOST_LANE6_TX_ADAPTIVE_EQ_FAULT
    HOST_LANE7_TX_ADAPTIVE_EQ_FAULT
    HOST_LANE8_TX_ADAPTIVE_EQ_FAULT
    MEDIA_LANE1_TX_POWER_HIGH_ALARM    
    MEDIA_LANE1_TX_POWER_LOW_ALARM     
    MEDIA_LANE1_TX_POWER_HIGH_WARNING  
    MEDIA_LANE1_TX_POWER_LOW_WARNING   
    MEDIA_LANE1_RX_LOS                 

    MEDIA_LANE1_RX_CDR_LOL            
    MEDIA_LANE1_RX_POWER_HIGH_ALARM    
    MEDIA_LANE1_RX_POWER_LOW_ALARM     
    MEDIA_LANE1_RX_POWER_HIGH_WARNING  
    MEDIA_LANE1_RX_POWER_LOW_WARNING   
    MEDIA_LANE1_LASER_TUNING_COMPLETED 
    MEDIA_LANE1_LASER_WAVELENGTH_UNLOCKED
    MEDIA_LANE1_LASER_INVALID_CHANNEL

    MEDIA_LANE1_LASER_TUNING_BUSY      
    MODULE_LOSS_OF_REFERENCE_CLOCK              
    HOST_LANE1_PATTERN_CHECKER_GATING_COMPLETE  
    HOST_LANE2_PATTERN_CHECKER_GATING_COMPLETE
    HOST_LANE3_PATTERN_CHECKER_GATING_COMPLETE
    HOST_LANE4_PATTERN_CHECKER_GATING_COMPLETE
    HOST_LANE5_PATTERN_CHECKER_GATING_COMPLETE
    HOST_LANE6_PATTERN_CHECKER_GATING_COMPLETE

    HOST_LANE7_PATTERN_CHECKER_GATING_COMPLETE
    HOST_LANE8_PATTERN_CHECKER_GATING_COMPLETE
    MEDIA_LANE1_PATTERN_CHECKER_GATING_COMPLETE  
    HOST_LANE1_PATTERN_GENERATOR_LOL             
    HOST_LANE2_PATTERN_GENERATOR_LOL
    HOST_LANE3_PATTERN_GENERATOR_LOL
    HOST_LANE4_PATTERN_GENERATOR_LOL
    HOST_LANE5_PATTERN_GENERATOR_LOL

    HOST_LANE6_PATTERN_GENERATOR_LOL
    HOST_LANE7_PATTERN_GENERATOR_LOL
    HOST_LANE8_PATTERN_GENERATOR_LOL
    MEDIA_LANE1_PATTERN_GENERATOR_LOL  
    HOST_LANE1_PATTERN_CHECKER_LOL     
    HOST_LANE2_PATTERN_CHECKER_LOL
    HOST_LANE3_PATTERN_CHECKER_LOL
    HOST_LANE4_PATTERN_CHECKER_LOL

    HOST_LANE5_PATTERN_CHECKER_LOL
    HOST_LANE6_PATTERN_CHECKER_LOL
    HOST_LANE7_PATTERN_CHECKER_LOL
    HOST_LANE8_PATTERN_CHECKER_LOL
    MEDIA_LANE1_PATTERN_CHECKER_LOL  
    MEDIA_INTF1_TX_LOA              
    MEDIA_INTF1_TX_OOA
    MEDIA_INTF1_TX_CMU_LOL

    MEDIA_INTF1_TX_REFCLK_LOL
    MEDIA_INTF1_TX_DESCKEW_LOL
    MEDIA_INTF1_TX_FIFO_ERR
    MEDIA_INTF1_RX_DEMOD_LOL  
    MEDIA_INTF1_RX_CD_LOL
    MEDIA_INTF1_RX_LOA
    MEDIA_INTF1_RX_OOA
    MEDIA_INTF1_RX_DESKEW_LOL

    MEDIA_INTF1_RX_FIFO_ERR
    MEDIA_INTF1_RX_FED  
    MEDIA_INTF1_RX_FDD
    MEDIA_INTF1_LD 
    MEDIA_INTF1_RD
    HOST_INTF1_RX_FED  
    HOST_INTF3_RX_FED  
    HOST_INTF5_RX_FED  

    HOST_INTF7_RX_FED  
    HOST_INTF1_RX_FDD
    HOST_INTF3_RX_FDD
    HOST_INTF5_RX_FDD
    HOST_INTF7_RX_FDD
    HOST_INTF1_LD 
    HOST_INTF3_LD 
    HOST_INTF5_LD 

    HOST_INTF7_LD 
    HOST_INTF1_RD
    HOST_INTF3_RD
    HOST_INTF5_RD
    HOST_INTF7_RD
    HOST_LANE1_RX_OUTPUT_STATUS_CHANGED  
    HOST_LANE2_RX_OUTPUT_STATUS_CHANGED
    HOST_LANE3_RX_OUTPUT_STATUS_CHANGED

    HOST_LANE4_RX_OUTPUT_STATUS_CHANGED
    HOST_LANE5_RX_OUTPUT_STATUS_CHANGED
    HOST_LANE6_RX_OUTPUT_STATUS_CHANGED
    HOST_LANE7_RX_OUTPUT_STATUS_CHANGED
    HOST_LANE8_RX_OUTPUT_STATUS_CHANGED

    MAX_FLAGS_NUM
    '''.split()

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Event Logging Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM3',
                        help='COM Port name of host EVB')
    parser.add_argument('-o',
                        '--output',
                        action='store',
                        default='event-logs.csv',
                        help='Event log records output file name.')
    parser.add_argument('-e', '--erase', action='store_true', default=False, help='Erase event log records.')
    parser.add_argument('-s',
                        '--show',
                        action='store_true',
                        default=False,
                        help='Show event log to current standard output.')
    arguments = parser.parse_args()

    b = Broker()
    b.port = arguments.port
    f = Flash(b)

    if arguments.erase:
        print("Erasing Event Log Index Sector ... ", end='', flush=True)
        f.erase_sector(Flash.LOG_INDEX_BASE // Flash.SECTOR_SIZE)
        print('Done.')
        print("Erasing Event Log boot count ... ", end='', flush=True)
        f.erase_sector(Flash.LOG_BOOT_COUNT // Flash.SECTOR_SIZE)
        print('Done.')
        print("Erasing Event Log Record Sectors ... ", end='', flush=True)
        sector_number = Flash.LOG_DATA_SIZE // Flash.SECTOR_SIZE  # sector_number = 8
        for i in range(sector_number):
            f.erase_sector(Flash.LOG_DATA_BASE // Flash.SECTOR_SIZE + i)
        print('Done.')
        exit(0)

    last_value = 0
    log_index = 0
    for i in range(4096 // 256):
        raw_data = f.rb(Flash.LOG_INDEX_BASE + i * 256, 256)
        if 0xffffffff == struct.unpack('<I', raw_data[0:4])[0]:
            log_index = last_value
            break
        elif 0xffffffff == struct.unpack('<I', raw_data[252:256])[0]:
            for off in range(256 // 4 - 1):
                log_indexes = struct.unpack('<2I', raw_data[(off * 4):(off * 4 + 8)])
                if 0xffffffff == log_indexes[1]:
                    log_index = log_indexes[0]
                    break
            break

        last_value = struct.unpack('<I', raw_data[252:256])[0]
    print('Current event log index: {}'.format(log_index))

    if 0xffffffff == log_index:
        print('No logs.')
        exit(0)

    # log_entry_count = log_index
    MAX_LOG_SIZE = Flash.LOG_DATA_SIZE
    startAddr = Flash.LOG_DATA_BASE
    log_length = log_index * 16
    if log_length > MAX_LOG_SIZE:
        # log_entry_count = MAX_LOG_COUNT
        log_length = log_length % MAX_LOG_SIZE
        if log_length % 4096:
            startAddr = Flash.LOG_DATA_BASE + (log_length // 4096 + 1) * 4096
            log_length = MAX_LOG_SIZE - 4096 + log_length % 4096
        else:
            startAddr = Flash.LOG_DATA_BASE + log_length
            log_length = MAX_LOG_SIZE
    #print(log_length)

    flog = open(arguments.output, 'w')
    flog.write('{},{},{},{},{},{}\n'.format('boot_count', 'time_secs', 'level', 'type', 'id', 'content'))
    boot_count = 0
    while log_length > 0:
        # if log_length > 4096:
        #     bsiz = 4096
        # else:
        #     bsiz = log_length

        if log_length > 256:
            bsiz = 256
        else:
            bsiz = log_length

        print('Reading {} bytes at {} ...'.format(bsiz, hex(startAddr)), end='', flush=True)
        raw_logs = f.rb(startAddr, bsiz)
        log_length -= bsiz
        print('Done.')
        startAddr += bsiz
        if startAddr >= Flash.LOG_DATA_BASE + Flash.LOG_DATA_SIZE:
            startAddr = Flash.Flash.LOG_DATA_BASE
        # print(raw_logs)

        # print('bsiz=',bsiz)

        for idx in range(bsiz // 16):
            raw_log = raw_logs[idx * 16:(idx + 1) * 16]
            # print(idx, raw_log)
            boot_count = struct.unpack('<H', raw_log[2:4])[0]
            # print(boot_count)
            flags = struct.unpack('>H', raw_log[0:2])[0]
            id = flags & 0xff
            type = (flags >> 11)
            level = (flags >> 8) & 0x7
            # print(id, TYPES[type], level)
            time_secs = struct.unpack('<f', raw_log[4:8])[0]
            # print(time_secs)

            # print('type=',type)
            if 1 == type:  #FSM
                raw_event = struct.unpack('<Q', raw_log[8:16])[0]
                if 0 == raw_event & 0xffffffffffff0000:
                    content = 'Module Reset {}'.format(hex(raw_event))
                    boot_count = boot_count + 1
                elif 0x0100010500000000 == raw_event:
                    content = 'ModuleState_Fault Enter'
                elif 0x0100000500000000 == raw_event:
                    content = 'ModuleState_Fault Exit'
                # elif 0x0100020500000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_Fault process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100010000000000 == raw_event:
                #     content = 'ModuleState_Reset Enter'
                # elif 0x0100000000000000 == raw_event:
                #     content = 'ModuleState_Reset Exit'
                # elif 0x0100020000000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_Reset process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100010600000000 == raw_event:
                #     content = 'ModuleState_MgmtInit Enter'
                # elif 0x0100000600000000 == raw_event:
                #     content = 'ModuleState_MgmtInit Exit'
                # elif 0x0100020600000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_MgmtInit process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100000700000000 == raw_event:
                #     content = 'ModuleState_Resetting Enter'
                # elif 0x0100010700000000 == raw_event:
                #     content = 'ModuleState_Resetting Exit'
                # elif 0x0100020700000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_Resetting process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100000100000000 == raw_event:
                #     content = 'ModuleState_LowPwr Enter'
                # elif 0x0100010100000000 == raw_event:
                #     content = 'ModuleState_LowPwr Exit'
                # elif 0x0100020100000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_LowPwr process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100000200000000 == raw_event & (0xffffffffffffff00):
                #     content = 'ModuleState_PwrUp Enter {}'.format(raw_event & 0xff)
                # elif 0x0100010200000000 == raw_event:
                #     content = 'ModuleState_PwrUp Exit'
                # elif 0x0100020200000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_PwrUp process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100000400000000 == raw_event:
                #     content = 'ModuleState_PwrDn Enter'
                # elif 0x0100010400000000 == raw_event:
                #     content = 'ModuleState_PwrDn Exit'
                # elif 0x0100020400000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_PwrDn process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0100000300000000 == raw_event:
                #     content = 'ModuleState_Ready Enter'
                # elif 0x0100010300000000 == raw_event:
                #     content = 'ModuleState_Ready Exit'
                # elif 0x0100020300000000 == raw_event & (0xffffffff << 32):
                #     content = 'ModuleState_Ready process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000100000000 == raw_event:
                #     content = 'DataPathState_Deactivated Enter'
                # elif 0x0200010100000000 == raw_event:
                #     content = 'DataPathState_Deactivated Exit'
                # elif 0x0200020100000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_Deactivated process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000200000000 == raw_event & 0xffffffffffffff00:
                #     content = 'DataPathState_Init Enter {}'.format(raw_event & 0xff)
                # elif 0x0200010200000000 == raw_event:
                #     content = 'DataPathState_Init Exit'
                # elif 0x0200020200000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_Init process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000300000000 == raw_event & 0xffffffffffffff00:
                #     content = 'DataPathState_Deinit Enter {}'.format(raw_event & 0xff)
                # elif 0x0200010300000000 == raw_event:
                #     content = 'DataPathState_Deinit Exit'
                # elif 0x0200020300000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_Deinit process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000700000000 == raw_event:
                #     content = 'DataPathState_Initialized Enter'
                # elif 0x0200010700000000 == raw_event:
                #     content = 'DataPathState_Initialized Exit'
                # elif 0x0200020700000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_Initialized process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000500000000 == raw_event:
                #     content = 'DataPathState_TxTurnOn Enter'
                # elif 0x0200010500000000 == raw_event:
                #     content = 'DataPathState_TxTurnOn Exit'
                # elif 0x0200020500000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_TxTurnOn process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000600000000 == raw_event:
                #     content = 'DataPathState_TxTurnOff Enter'
                # elif 0x0200010600000000 == raw_event:
                #     content = 'DataPathState_TxTurnOff Exit'
                # elif 0x0200020600000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_TxTurnOff process events {}'.format(hex(raw_event & 0xffffffff))
                # elif 0x0200000400000000 == raw_event:
                #     content = 'DataPathState_Activated Enter'
                # elif 0x0200010400000000 == raw_event:
                #     content = 'DataPathState_Activated Exit'
                # elif 0x0200020400000000 == raw_event & (0xffffffff << 32):
                #     content = 'DataPathState_Activated process events {}'.format(hex(raw_event & 0xffffffff))
                elif 0x8000000000000000 == raw_event:
                    content = 'MOD_LPWn De-asserted.'
                elif 0x8000000000000001 == raw_event:
                    content = 'MOD_LPWn Asserted.'
                else:
                    content = hex(raw_event)
            elif 2 == type:  #COSA
                state = struct.unpack('<I', raw_log[8:12])[0]
                aval = struct.unpack('<f', raw_log[12:16])[0]
                content = 'Error Code: 0x{:02x}\tAval: {:0.6f}v'.format(state, aval)
                id = Ain.IDS[id]
            elif 3 == type:  #DSP
                if id == 0: # first frame
                    arg_length = struct.unpack('<H', raw_log[8:10])[0]
                    arg_command = struct.unpack('<H', raw_log[10:12])[0]
                    rsp_length = struct.unpack('<H', raw_log[12:14])[0]
                    rsp_status = struct.unpack('B', raw_log[14:15])[0]
                    rsp_info = struct.unpack('B', raw_log[15:16])[0]
                    content = '\t DSP command=0x{:04x}, rsp_length=0x{:04x}, rsp_status=0x{:02x}, rsp_info={:02x}'.format(arg_command, rsp_length, rsp_status, rsp_info)
                else:
                    content = raw_log[8:16]
                # state = struct.unpack('<I', raw_log[8:12])[0]
                # api_code = struct.unpack('<I', raw_log[12:16])[0]
                # content = '\tError Code: 0x{:02x}\tAPI Command: 0x{:04x}'.format(state, api_code)
            elif 4 == type:  #HTP(high temperature protect)
                count = struct.unpack('<I', raw_log[8:12])[0]
                aval = struct.unpack('<f', raw_log[12:16])[0]
                content = '\tCount: {}\tAval: {:0.6f}oC'.format(count, aval)
                # id = HTP_IDS[id]
            elif 5 == type:  #CDB
                cmd = struct.unpack('<I', raw_log[8:12])[0]
                ret = struct.unpack('<I', raw_log[12:16])[0]
                content = '\tCDB CMD: 0x{:04x}\tReturn Code: 0x{:04x}'.format(cmd, ret)
            elif 6 == type:  #RXLOS
                if id < 3:
                    siop = struct.unpack('<h', raw_log[8:10])[0]
                    totalPwr = struct.unpack('<h', raw_log[10:12])[0]
                    threshold = struct.unpack('<I', raw_log[12:16])[0]
                    content = '\tsiop: {:0.6f}dBm\t rxToPwr: {:0.6f}dBm\t threshold: {:0.6f}dBm'.format(
                        siop / 100, totalPwr / 100, 10 * math.log10(threshold / 10000))
                elif id < 5:
                    siop = struct.unpack('<h', raw_log[8:10])[0]
                    totalPwr = struct.unpack('<h', raw_log[10:12])[0]
                    threshold = struct.unpack('<I', raw_log[12:16])[0]
                    content = '\tsiop: {:0.6f}dBm\t rxToPwr: {:0.6f}dBm\t count: {}'.format(
                        siop / 100, totalPwr / 100, threshold)
                elif id < 8:
                    siop = struct.unpack('<h', raw_log[8:10])[0]
                    totalPwr = struct.unpack('<H', raw_log[10:12])[0]
                    threshold = struct.unpack('<I', raw_log[12:16])[0]
                    # content = '\tsiop voltage: {:0.6f}v\t rxToPwrADC: {}\t threshold: {:0.6f}dBm'.format(siop/1000, totalPwr, 10*math.log10(threshold/10000))
                    content = '\tsiop dBm: {:0.6f}dBm\t rxToPwrADC: {}\t threshold: {:0.6f}dBm'.format(
                        siop / 100, totalPwr, 10 * math.log10(threshold / 10000))
                elif id == 8:
                    adc1 = struct.unpack('<H', raw_log[8:10])[0]
                    adc2 = struct.unpack('<H', raw_log[10:12])[0]
                    adc3 = struct.unpack('<H', raw_log[12:14])[0]
                    adc4 = struct.unpack('<H', raw_log[14:16])[0]
                    content = '\tADC: {}\t {}\t {}\t {}'.format(adc1, adc2, adc3, adc4)
                elif id <= 10:
                    adc1 = struct.unpack('<H', raw_log[8:10])[0]
                    # adc2 = struct.unpack('<H', raw_log[10:12])[0]
                    adc3 = struct.unpack('<I', raw_log[12:16])[0]

                    content = '\tsiop ADC: {}\t LOS(DELOS) ADC: {}\t'.format(adc1, adc3)
                else:
                    siop = struct.unpack('<h', raw_log[8:10])[0]
                    totalPwr = struct.unpack('<h', raw_log[10:12])[0]
                    threshold = struct.unpack('<I', raw_log[12:16])[0]
                    content = '\tsiop: {:0.6f}dBm\t rxToPwr: {:0.6f}dBm\t count: {}'.format(
                        siop / 100, totalPwr / 100, threshold)
                try:
                    id = RXLOS_IDS[id]
                except Exception as e:
                    print('id {} out-of-range'.format(id))
            elif 7 == type:  #LATCH
                flag = struct.unpack('<I', raw_log[8:12])[0]
                # ret = struct.unpack('<I', raw_log[12:16])[0]
                if flag == 1:  # latch set
                    content = '\tLatch Set'
                else:  # latch clear
                    content = '\tLatch Clear'
                id = LATCH_IDS[id]
            elif 8 == type:  #IMC
                if id == 0:
                    cmd = struct.unpack('<H', raw_log[8:10])[0]
                    subcmd = struct.unpack('<H', raw_log[10:12])[0]

                    resLength = struct.unpack('B', raw_log[12:13])[0]
                    resChecksum = struct.unpack('B', raw_log[13:14])[0]
                    Length = struct.unpack('B', raw_log[14:15])[0]
                    Checksum = struct.unpack('B', raw_log[15:16])[0]

                    content = '\tCMD: 0x{:04x}\tSub CMD: 0x{:04x}\tRES Length: {}\tRES Checksum: 0x{:02x}\t  Length: {}\tChecksum: 0x{:02x}'.format(
                        cmd, subcmd, resLength, resChecksum, Length, Checksum)

                else:
                    content = raw_log[8:16]
                    # for i in range(8):
                    #     content.append(raw_log[8+i])
            elif 9 == type:  # 
                pass
            elif 10 == type:  # TYPE_AIN
                count = struct.unpack('<I', raw_log[8:12])[0]
                aval = struct.unpack('<f', raw_log[12:16])[0]
                content = '\tCount: {}\tAval: {:0.6f}oC'.format(count, aval)
            elif 11 == type:  # LTC
                count = struct.unpack('<H', raw_log[8:10])[0]
                dval = struct.unpack('<H', raw_log[10:12])[0]
                is_write = struct.unpack('B', raw_log[12:13])[0]
                content = '\tCount: 0x{:04x}\t dval: 0x{:04x} is_write:{:4d}'.format(count, dval, is_write)
                # content = ','.join([id, count, dval, is_write])
            elif 12 == type:  # AD5592
                pass
            elif 13 == type:  # DIO
                pass
            elif 14 == type:  # AOUT
                pass
            elif 15 == type:  # OTHER
                count = struct.unpack('<H', raw_log[8:10])[0]
                dval = struct.unpack('<H', raw_log[10:12])[0]
                content = '\tCount: {}\t dval: 0x{:04x}'.format(count, dval)    

            try:
                type_string = TYPES[type]
            except Exception as e:
                type_string = type
                content = raw_log[8:16]
                print('type {} out-of-range'.format(type))

            if arguments.show:
                print('({:05d}){:0.6f}s\t{}/{}/{}\t{}'.format(
                    boot_count,
                    time_secs,
                    level,
                    type_string,  #TYPES[type],
                    id,
                    content))

            flog.write('{},{},{},{},{},{}\n'.format(
                boot_count,
                time_secs,
                level,
                type_string,  # TYPES[type],
                id,
                content))
    flog.close()