import argparse
import ctypes
import struct
import time
import secrets
import numpy as np
import random
import unittest
import sys
import os
import datetime
import copy
import json
import msvcrt

sys.path.append('..')

from chameleon.upgrade import Upgrade
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_file, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.common import dumpHex
from chameleon.log import Log
from chameleon.itla import ITLA
from chameleon.ltc import LTC
from chameleon.apc import APC
from chameleon.ddm import DDM
from chameleon.cdm import CDM
from chameleon.abc import ABC
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.canopus_api import CanopusApi
from chameleon.canopus import Canopus
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.config import Config
from chameleon.configuration import Configuration
from chameleon.nvr import NVR
from chameleon.version import Version
from chameleon.canopus_enum import *


class cfpTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass

    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()
        # b.mdio_write_set_ready()
        # check_module_ready()

    def tearDown(self):
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))
        pass

    def CodeBeforeOneLoop(self):
        module_hardware_reset(1)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 0.01), b.WAIT_REGISTER_TIMEOUT)

    def check_module_ready(self, timeout=180):
        if (1 == b.MOD_LOPWR) or (1 == b.TX_DIS):
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
        if b.mdio_read(0xb010) != 0:
            b.mdio_write(0xb010, 0)
        self.assertNotEqual(b.wait_register(0xb016, 0x20, timeout, 0.01), b.WAIT_REGISTER_TIMEOUT)
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180), b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
        # self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to DSP locked

    def readInput(self, timeout=5.):
        time_start = time.time()
        input = ''
        while True:
            if msvcrt.kbhit():
                input = msvcrt.getche()
                if 0 != len(input):
                    break
            if time.time() - time_start > timeout:
                input = '\0'
                break
        return input

    def test_data_coherency(self):
        from collections import deque
        fec_bit_count_A_reg = deque(maxlen=5)
        fec_bit_count_A_api = deque(maxlen=5)
        maxloops=200
        print("max test loops={}".format(maxloops))
        for i in range(maxloops):
            fec_bit_count_A_reg_val = b.mdio_read_uint64(0x9800,1)
            fec_bit_count_A_api_val = ca.GetErrorCorrectionStatistics(0,1)['accum_bit_count']
            fec_bit_count_A_reg.append(fec_bit_count_A_reg_val)
            fec_bit_count_A_api.append(fec_bit_count_A_api_val)
            print("loop={}, \treg={}, \tapi={}".format(i,fec_bit_count_A_reg_val, fec_bit_count_A_api_val))
            if len(fec_bit_count_A_reg) <5:
                continue
            if fec_bit_count_A_reg[2] not in fec_bit_count_A_api:
                print("Error: regs={},api={}".format(fec_bit_count_A_reg,fec_bit_count_A_api))
                raise ValueError("multi word do not match")

    # def est_data_coherency(self):
    #     Float_start_addr = [0x9050, 0x9098, 0x909a, 0x909c, 0x905a, 0x905c, 0x905e, 0x9060, 0x9062, 0x9064, 0x9066,
    #                         0x9068, 0x906a, 0x906c]
    #     Uint32_start_addr = [0xb5c3,0xb5c5,0xb5c7, 0xb740, 0xb742, 0x9441, 0x968c, 0x9699]
    #     Uint48_start_addr = [0xb5c0]
    #     Uint64_start_addr = [0xb5d0, 0xb5d4, 0x9052, 0x9056, 0x906e, 0x9072, 0x9076, 0x907a, 0x907e, 0x9082, 0x9086,
    #                          0x908a, 0x908e, 0x9092, 0x909e, 0x90a2, 0x94dc, 0x94E0, 0x94E5, 0x94E9, 0x94ee, 0x94f2,
    #                          0x9501, 0x9505, 0x950a, 0x950e, 0x9513, 0x9517]
    #     for i in range(23): # 0x9630 - 0x968b
    #         Uint64_start_addr.append(0x9630 + i * 4)
    #     for i in range(20): # 0x969b - 0x96ea
    #         Uint64_start_addr.append(0x969b + i * 4)
    #     for i in range(252): # 0x9800 - 0x9BEF
    #         Uint64_start_addr.append(0x9800 + i * 4)
    #     for i in range(40): # 0x9e00 - 0x9f5f
    #         Uint64_start_addr.append(0x9e00 + i * 9)
    #     for i in range(40): # 0x9e04 - 0x9f63
    #         Uint64_start_addr.append(0x9e04 + i * 9)
    #
    #     # for addr in Float_start_addr:
    #     # TODO
    #     looptimes = 1000
    #     ratio = 1e7
    #     berA_read_last = 0
    #     berA_read_int_last = 0
    #     corr_count_A_last = 0
    #     bit_count_A_last = 1
    #     for i in range(looptimes):
    #         corr_count_A= b.mdio_read_uint64(0x9804, 1)
    #         bit_count_A = b.mdio_read_uint64(0x9800, 1)
    #         berA_cal = corr_count_A / bit_count_A
    #         berA_cal_last1 = corr_count_A_last / bit_count_A
    #         berA_cal_last2 = corr_count_A / bit_count_A_last
    #         berA_cal_last3 = corr_count_A_last / bit_count_A_last
    #         berA_cal_int_last1 = int(ratio * berA_cal_last1)
    #         berA_cal_int_last2 = int(ratio * berA_cal_last2)
    #         berA_cal_int_last3 = int(ratio * berA_cal_last3)
    #         berA_cal_int = int(ratio *berA_cal)
    #         berA_read= b.mdio_read_float(0x905a, 1)
    #         berA_int_read = int(ratio * berA_read)
    #
    #         if berA_int_read not in [berA_cal_int, berA_cal_int_last1, berA_cal_int_last2, berA_cal_int_last3]\
    #                 and berA_read_int_last not in [berA_cal_int, berA_cal_int_last1, berA_cal_int_last2, berA_cal_int_last3]:
    #             print("loop:{}, do not match, berA_cal:{}, last1={}, last2={}, last3={}, "
    #                   "corr_count_A=({}, {}), bit_count_A= ({},{}), "
    #                   "berA_read= ({}, {})".format(i, berA_cal_int, berA_cal_int_last1, berA_cal_int_last2, berA_cal_int_last3,
    #                                          corr_count_A,corr_count_A_last,bit_count_A, bit_count_A_last, berA_int_read, berA_read_int_last))
    #             # raise ValueError("multi word do not match")
    #             # break
    #         else:
    #             corr_count_A_last = corr_count_A
    #             bit_count_A_last = bit_count_A
    #             berA_read_last = berA_read
    #             berA_read_int_last = berA_int_read
    #             print("loop:{}, berA_cal={},berA_read={}, corr_count_A={}, bit_count_A={}".format(i, berA_cal, berA_read,
    #                                                                                               corr_count_A, bit_count_A))

    def est_mdio_write_stress(self):
        print('current mdio_speed=', b.mdio_speed)
        if (b.mdio_speed != 2):
            print('set mdio_speed = 2')
            b.mdio_speed = 2
        self.assertEqual(b.mdio_speed, 2) # 0:1M, 1:2.5M, 2:4.5M
        # b.mdio_speed = 1
        print('MDIOX')
        limit = 10
        for index in range(limit):
            print('index=', index)
            self.assertEqual(b.mdiox_stress_test(0xbc01, 5000), 'pass')

        print('MDIOY')
        limit = 10
        for index in range(limit):
            print('index=', index)
            self.assertEqual(b.mdioy_stress_test(0xbd00, 0x40, random.randint(0, 0x100)), 'pass')
            self.assertEqual(b.mdioy_stress_test(0xbd40, 0x40, random.randint(0, 0x100)), 'pass')
            # self.assertEqual(b.mdioy_stress_test(0xbc00, 512, index), 'pass')

    def est_captureAbnormalCD(self):

        timeout = int(input("please input timeout(unit:second), if forever input 1234: "))
        forever = timeout == 1234
        if forever:
            print("loop forever")
        timestart = time.time()
        loop = 0
        log_dir = "../../TestLog/captureAbnormalCD"
        run_ver = Version(b)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        log_file = open(os.path.join(log_dir, "SN({})_FW({:#010x})_DSP({:#010x})_{}.csv".format(b.get_module_sn(),
                                                                            run_ver.active_fw_version(),
                                                                            run_ver._active_dsp_image,
                                                                            time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write( 'loop, cd_average, cd_min, cd_max \n')
        while 1:
            ret = ca.GetLineOpticalChannelMonitorsAll()
            cd_average = ret['cd_average']
            cd_min = ret['cd_min']
            cd_max = ret['cd_min']
            log_file.write("{},{},{},{}\n".format(loop,
                                                  cd_average,
                                                  cd_min,
                                                  cd_max))
            log_file.flush()
            if 0 != cd_average or 0 != cd_min or 0 != cd_max:
                print("[ERR]:Abnormal CD, loop: {}, cd_average={}, cd_min={},cd_max={}".format(loop, cd_average, cd_min,
                                                                                               cd_max))
                log_file.close()
                break
            else:
                print("[INFO]:\tloop: {}, \tcd_average={}, \tcd_min={}, \tcd_max={}".format(loop, cd_average, cd_min,
                                                                                            cd_max))

            if not forever:
                if time.time() - timestart > timeout:
                    print("timeout, exit")
                    log_file.close()
                    break
            loop += 1

    def est_dither_demod(self): # only used in PCBA Test, PH_XI/PH_XQ/PH_YI/PH_YQ connected to ABC_MPD_C
        test_phase = int(input("Input phase(0~5):"))
        test_vga = int(input("Input vga_gain_base(<255):"))
        psen = DPin(b,'EN_PS')
        en5vtx = DPin(b, 'EN_5V_TX')
        enn4v = DPin(b, 'EN_N4V')
        psen.state = 1
        en5vtx.state = 1
        enn4v.state = 1
        abc.enDacSet = 0
        abc.set_all_bias([0.1,0.1,0.1,0.1,0.1,0.1])
        abc.service = 0
        if test_phase in [0,3]:
            abc.vga_gain_base_parent = test_vga
        else:
            abc.vga_gain_base = test_vga
        # abc.service = 1 << test_phase
        abc.auto_catch_and_analyse_stable_demod_tab_iter(test_phase,log_dir='../../Release/ABC_Debug')

    def est_txpower_calib(self):
        TxPowerParamsDict = {
            'A0522600007': {"chan_list": [1, 369, 777],
                            "offset_chan_list": [-0.469, -0.408, -0.334],
                            "temp_list": [23.7, 45.5, 71.4],
                            "offset_temp_list": [-0.479, -0.408, -0.410], }
        }
        from pyinst import ModelMC711, ModelN7744A
        ts = ModelMC711('COM1')
        pm = ModelN7744A('USB0::0x0957::0x3718::MY48102246::INSTR', 3)
        run_ver = Version(b)
        b.enter_vendor_password()
        support_fw_compen = run_ver.active_fw_version() >= 0x01020002  # support fw internal compensation
        module_sn = b.get_module_sn()
        testMode = 1  # 0:dis fw compensation, 1: en fw compensation(need >= 0x01020002)
        refresh_fw_params = True  # replace cfg-params by follows
        if module_sn in TxPowerParamsDict.keys():
            print("found module prestored params")
            chan_list = TxPowerParamsDict[module_sn]['chan_list']
            offset_chan_list = TxPowerParamsDict[module_sn]['offset_chan_list']
            temp_list = TxPowerParamsDict[module_sn]['temp_list']
            offset_temp_list = TxPowerParamsDict[module_sn]['offset_temp_list']
        else:
            print("using default params")
            chan_list = [1, 369, 777]
            offset_chan_list = [-0.469, -0.408, -0.334]
            temp_list = [23.7, 45.5, 71.4]
            offset_temp_list = [-0.479, -0.408, -0.410]

        if 0 == testMode:
            print("using external compensation")
            b.mdio_write(0xd01d, 0)  # dis FW temperature compensation
            b.mdio_write(0xd160, 0)  # dis FW channel compensation
        else:
            if support_fw_compen:
                print("using fw internal compensation")
                if refresh_fw_params:
                    b.mdio_write_float_cfg(0xd017, temp_list[0])
                    b.mdio_write_float_cfg(0xd019, temp_list[1])
                    b.mdio_write_float_cfg(0xd01B, temp_list[2])
                    b.mdio_write_float_cfg(0xd01e, offset_temp_list[0])
                    b.mdio_write_float_cfg(0xd020, offset_temp_list[1])
                    b.mdio_write_float_cfg(0xd022, offset_temp_list[2])
                b.mdio_write(0xd01d, 1)  # en FW temperature compensation

                if refresh_fw_params:
                    b.mdio_write(0xd161, chan_list[0])
                    b.mdio_write(0xd162, chan_list[1])
                    b.mdio_write(0xd163, chan_list[2])
                    b.mdio_write_float_cfg(0xd164, offset_chan_list[0])
                    b.mdio_write_float_cfg(0xd166, offset_chan_list[1])
                    b.mdio_write_float_cfg(0xd168, offset_chan_list[2])
                b.mdio_write(0xd160, 1)  # en FW channel  compensation

            else:
                print("current fw version do not support internal txpower compensation")
                return

        en_temp_compen = 1 == b.mdio_read(0xd01d)
        en_chan_compen = 1 == b.mdio_read(0xd160)
        fw_compen_en = en_temp_compen | en_chan_compen

        test_dir = "../../TestLog/TXPowerCalib"
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_file = open(os.path.join(test_dir, "SN({})_FW({})_{}.csv".format(b.get_module_sn(),
                                                                             hex(run_ver.active_fw_version()),
                                                                             time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write(
            'DspMode,TempSet, TempCase, Channel, TXpowerTarget, TXPower_DDM_raw, TXPower_DDM_c, TXPower_pm, deta, deta_c\n')
        dspmode = b.get_current_dsp_mode()
        wait_module_ready(180)
        # for temp_set in [5, 20, 30, 40, 55]: # [55, 45, 35, 25, 15, 5, 35]
        # for temp_set in [5, 30, 55]:
        for temp_set in [55, 30, 5]:  # 5, 30, 55
            ts.set_target_temp(temp_set)
            time_start = time.time()
            while True:
                if abs(ts.get_current_temp() - temp_set) < 1:
                    break
                if time.time() - time_start > 60 * 60:
                    print("temp set timeout")
                    return
                time.sleep(5)
            # for chan_set in range(1, 777, 10):
            for chan_set in [1, 369, 777]:
                print("TempSet = {:.2f} \tChan ={} ".format(temp_set, chan_set), end='', flush=True)
                if not wait_9008_ready():
                    return
                b.mdio_write(0xb400, 0xa000 + chan_set)
                if not wait_9008_ready():
                    return
                time.sleep(10)  # wait apc locked stably
                looptimes = 10

                ddm_txpower_raw_aver = 0
                pm_txpower_aver = 0
                ddm_txpower_c_aver = 0
                offset = 0
                offset_c = 0
                for loop in range(looptimes):
                    ddm_txpower_raw = ddm.tx_power_raw if support_fw_compen else ddm.tx_power
                    ddm_txpower_c = ddm.tx_power if 1 == testMode else ddm.tx_power_c(offset_chan_list=offset_chan_list,
                                                                                      offset_temp_list=offset_temp_list,
                                                                                      temp_list=temp_list,
                                                                                      chan_list=chan_list)
                    pm_txpower = pm.get_dbm_value()

                    ddm_txpower_raw_aver += ddm_txpower_raw
                    ddm_txpower_c_aver += ddm_txpower_c
                    pm_txpower_aver += pm_txpower
                    offset += (pm_txpower - ddm_txpower_raw)
                    offset_c += (pm_txpower - ddm_txpower_c)
                ddm_txpower_raw_aver /= looptimes
                ddm_txpower_c_aver /= looptimes
                pm_txpower_aver /= looptimes
                offset /= looptimes
                offset_c /= looptimes
                print(
                    "\tddm_txpower_raw ={:.3f}\tddm_txpower_c ={:.3f}\t pm_txpower={:.3f}\toffset={:.3f}\toffset_c={:.3f}".format(
                        ddm_txpower_raw_aver,
                        ddm_txpower_c_aver,
                        pm_txpower,
                        offset,
                        offset_c))
                log_file.write("{},{},{:.1f},{},{},{},{},{},{},{}\n".format(dspmode,
                                                                            temp_set,
                                                                            ddm.case_temp,
                                                                            chan_set,
                                                                            ddm.tx_power_target,
                                                                            ddm_txpower_raw_aver,
                                                                            ddm_txpower_c_aver,
                                                                            pm_txpower_aver,
                                                                            offset,
                                                                            offset_c))
                log_file.flush()
        log_file.close()

    def est_pm_sync(self, pm_interval=3):
        #config pm interval
        curr_pm_interval = (b.mdio_read(0xb00b)>>4) &0b111111 +1
        if pm_interval != curr_pm_interval:
            b.mdio_write_bitx(0xb00b, 9, 4, pm_interval -1)
            time.sleep(2)

        for idx in range(50):
            print("loop: ", idx)
            # clear complete latch
            b.mdio_read(0xb023)
            # wait for 2 interval completes, to ensure data collected
            #sync PM via 0xb00b.bit11
            b.mdio_write_bit(0xb00b, 11 , 1)
            print('1 ->', time.strftime('%Y%m%d_%H%M%S', time.localtime()))
            # time.sleep(1)
            wait_for_pm_interval_complete(pm_interval)
            time_2 = time.time()
            print('2 ->', time.strftime('%Y%m%d_%H%M%S', time.localtime()))
            wait_for_pm_interval_complete(pm_interval)
            time_3 = time.time()
            print('3 ->', time.strftime('%Y%m%d_%H%M%S', time.localtime()))
            # wait_for_pm_interval_complete(pm_interval)
            # print('4 ->', time.strftime('%Y%m%d_%H%M%S', time.localtime()))
            if time_3 - time_2 < pm_interval-1:
                print("abnormal interval= {:.1f}, idx = {}".format(time_3 - time_2, idx))
                break

    def est_read_input(self):
        cycle = 0
        while True:
            print("cycle:", cycle)
            if ord(self.readInput(0.1)) == 27: #'ESC'
                print("press ESC")
                break
            cycle +=1
            time.sleep(1)

    def est_module_operation_time(self):
        while True:
            last_time = b.mdio_read_uint32(0x9300,1)
            time_start = time.time()
            while b.mdio_read_uint32(0x9300,1) == last_time:
                time.sleep(0.01)
            time_elapsed = b.mdio_read_uint32(0x9300,1) - last_time
            time_elapsed_ref = time.time() -time_start
            print("{},{},error:{}".format(time_elapsed,time_elapsed_ref,time_elapsed_ref-time_elapsed))
            if ord(self.readInput(0.1)) == ord('q'): #'ESC'
                print("press q to break")
                break

    def est_5v_tx(self, log_en=True):
        test_dir = None
        log_file = None
        if log_en:
            run_ver = Version(b)
            test_dir = "./Test_Records/aCFP2/PCBA_test/record_FW({})".format(
                hex(run_ver.val['active']))
            print(test_dir)
            if not (os.path.exists(test_dir)):
                os.makedirs(test_dir)

        en_ps = DPin(b,'EN_PS')
        en_5v_tx = DPin(b,'EN_5V_TX')
        mcu_3v3 = Ain(b, 'MCU_3V3_ADC')
        in_3v3 = Ain(b, 'IN_3V3_ADC')
        tx_5v_adc = Ain(b, 'TX_5V_ADC')
        if log_en:
            log_file = open(
                os.path.join(test_dir, "record-{}.csv".format(time.strftime("%Y-%m-%d-%H-%M-%S"))),
                'w')
            log_file.write('cycle,'
                           'MCU_3V3_ADC,'
                           'IN_3V3_ADC,'
                           'TX_5V_ADC,'
                           '\n')
        cycle = 0
        b.MOD_LOPWR = 1
        time.sleep(1)
        while True:
            b.MOD_RSTn = 0
            time.sleep(1)
            b.MOD_RSTn = 1
            # b.MOD_LOPWR = 1
            cycle += 1
            en_5v_tx.state = 1
            time.sleep(0.2)
            en_ps.state = 1
            for i in range(10):
                print('cycle:{:d}\tmcu_3v3:{:.3f}\tin_3v3:{:.3f}\ttx_5v_adc:{:.3f}'.format(
                            cycle,
                            mcu_3v3.aval,
                            in_3v3.aval,
                            tx_5v_adc.aval,))
                if log_en:
                    log_file.write('{:d},{:f},{:f},{:f}\n'.format(
                            cycle,
                            mcu_3v3.aval,
                            in_3v3.aval,
                            tx_5v_adc.aval,))
                    log_file.flush()
                time.sleep(1)

        log_file.close()

    def est_odcc_otn_delay_measurement(self, log_en=True):
        test_dir = None
        log_file = None
        if log_en:
            run_ver = Version(b)
            test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/ODCC/reg_9400/record_FW({})".format(
                hex(run_ver.val['active']))
            print(test_dir)
            if not (os.path.exists(test_dir)):
                os.makedirs(test_dir)
        if log_en:
            log_file = open(
                os.path.join(test_dir, "record-{}.csv".format(time.strftime("%Y-%m-%d-%H-%M-%S"))),
                'w')
            log_file.write('cycle,'
                           'framer,'
                           'map,'
                           'dm_subfield,'
                           'dm_mode,'
                           'control,'
                           'delay,'
                           'Result,'
                           '\n')
        self.check_module_ready()
        cycle = 0
        for framer in range(5):
            for map in range(4):
                for dm_subfield in range(3):
                    for dm_mode in range(3):
                        cycle += 1

                        b.mdio_write(0x9401, dm_mode)
                        control = 1  # set
                        status = odcc_9400_otn_dm(framer=framer, map=map, dm_subfield=dm_subfield, control=control)
                        if status != 'Success!':
                            print('Fail: \t\tFramer({}), map({}), dm_subfield({}), dm_mode({}), control({})'.format(
                                framer,
                                map,
                                dm_subfield,
                                dm_mode,
                                control))
                            if log_en:
                                log_file.write(
                                    '{:d},{:d},{:d},{:d},{:d},{},{},{}\n'.format(
                                        cycle,
                                        framer,
                                        map,
                                        dm_subfield,
                                        dm_mode,
                                        control,
                                        0,
                                        "Fail",
                                    ))
                                log_file.flush()
                            continue
                        control = 2  # get
                        status = odcc_9400_otn_dm(framer=framer, map=map, dm_subfield=dm_subfield,
                                                  control=control)  # get
                        if status != 'Success!':
                            print('Fail: \t\tFramer({}), map({}), dm_subfield({}), dm_mode({}), control({})'.format(
                                framer,
                                map,
                                dm_subfield,
                                dm_mode,
                                control))
                            if log_en:
                                log_file.write(
                                    '{:d},{:d},{:d},{:d},{:d},{},{},{}\n'.format(
                                        cycle,
                                        framer,
                                        map,
                                        dm_subfield,
                                        dm_mode,
                                        control,
                                        0,
                                        "Fail",
                                    ))
                                log_file.flush()
                            continue
                            # print('get failed:', status)
                            # sys.exit(0)
                        if dm_mode != b.mdio_read(0x9401):
                            print('Fail: \t\tFramer({}), map({}), dm_subfield({}), dm_mode({}), control({})'.format(
                                framer,
                                map,
                                dm_subfield,
                                dm_mode,
                                control))
                            if log_en:
                                log_file.write(
                                    '{:d},{:d},{:d},{:d},{:d},{},{},{}\n'.format(
                                        cycle,
                                        framer,
                                        map,
                                        dm_subfield,
                                        dm_mode,
                                        control,
                                        0,
                                        "Fail",
                                    ))
                                log_file.flush()
                            continue
                            # print("fail to set")
                            # sys.exit(0)
                        control = 3  # run measure
                        status = odcc_9400_otn_dm(framer=framer, map=map, dm_subfield=dm_subfield,
                                                  control=3)  # run measure
                        if status != 'Success!':
                            print('Fail: \t\tFramer({}), map({}), dm_subfield({}), dm_mode({}), control({})'.format(
                                framer,
                                map,
                                dm_subfield,
                                dm_mode,
                                control))
                            if log_en:
                                log_file.write(
                                    '{:d},{:d},{:d},{:d},{:d},{},{},{}\n'.format(
                                        cycle,
                                        framer,
                                        map,
                                        dm_subfield,
                                        dm_mode,
                                        control,
                                        0,
                                        "Fail",
                                    ))
                                log_file.flush()
                            continue
                            # print('run measure failed:', status)
                            # sys.exit(0)
                        print('Succeed: \tFramer({}), map({}), dm_subfield({}), dm_mode({}), delay:{}'.format(
                            framer,
                            map,
                            dm_subfield,
                            dm_mode,
                            b.mdio_read_uint32(0x9402, 1)
                        ))
                        if log_en:
                            log_file.write(
                                '{:d},{:d},{:d},{:d},{:d},{:d},{},{}\n'.format(
                                    cycle,
                                    framer,
                                    map,
                                    dm_subfield,
                                    dm_mode,
                                    control,
                                    b.mdio_read_uint32(0x9402, 1),
                                    "Succeed",
                                ))
                            log_file.flush()
        log_file.close()

    def est_mdio_read_speed(self):
        repeat = 500
        time_start = time.time()
        for i in range(repeat):
            b.mdio_read(0xb016)
        time_per_read = (time.time() - time_start) / repeat
        print("mdio read time_per_read:{:f}".format(time_per_read))

    def est_tx_turn_off_max(self):
        self.check_module_ready()
        i = 1
        b.mdio_write_bit(0xb010, 13, 1)
        T_Start = time.time()
        while True:
            if b.mdio_read(0xb016) == 0x8:
                # if b.mdio_read(0xb022) &0b1000:
                print("tx turn off : {:f} ".format(time.time() - T_Start))
                print("Module enter txoff")
                break
            # time.sleep(0.001)
            i += 1
            if i > 30:
                print("tx turn off timeout > 30ms")
                break
        b.mdio_write_bit(0xb010, 13, 0)  # turn-on to ready

    def set_laser_channel(self, wavelength, timeout=90): # channel num
        print("Setting channel(wavelength)={}".format(wavelength))
        b.mdio_write(0xb400, 0xa001 + wavelength)
        b.mdio_write_wait_ready(timeout)

    def set_tx_power(self, setting_power, timeout=30): #dBm
        print("Set TX power = {} dBm".format(setting_power))
        b.mdio_write(0xb410, (setting_power * 100) & 0xffff)
        b.mdio_write_wait_ready(timeout)


    def est_FVT0102006(self):
        self.check_module_ready()
        run_ver = Version(b)
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/test_FVT0102006/record_FW({})".format(
            hex(run_ver.val['active']))
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        data_suffix = time.strftime("%Y%m%d%H%M%S")
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(data_suffix)), 'w')
        log_sum_file.write('cycle, TX_Power, Target, Error, 0x9008_final, 0x9007_final\n')
        channel_count = itla.channels_count
        print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
        tx_power_list = [-7, -15, -7, -40] #dBm
        tx_dis_asserted = False
        en_detail_log = False
        log_file = None
        tx_power_real =0
        setting_power =0
        final_err = 0
        cycle = 0

        while True:
            print("cycle: {}".format(cycle))
            cycle_time_start = time.time()
            print("Sets TX_DIS = Not_Assert")
            b.TX_DIS = 0
            tx_dis_asserted = False
            print("Start to checks RO_5_Ready_State")
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1),
                                b.WAIT_REGISTER_TIMEOUT)  # wait to ready
            # set tx channel
            self.set_laser_channel(random.randint(0, channel_count)) # random
            for txpwr in tx_power_list:
                # setting TX power
                tx_power_real = ctypes.c_int16(b.mdio_read(0xB4A0)).value / 100
                if(-40 !=txpwr):
                    setting_power = txpwr #dBm
                    self.set_tx_power(setting_power)  # random
                else:
                    setting_power = txpwr  # dBm
                    print("check TX_Off_State")
                    b.TX_DIS = 1
                    tx_dis_asserted = True
                print("PreTxPower={}\tDestTxPower={}\t".format(tx_power_real, setting_power))
                self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180),
                                    b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
                final_err = 0

                if en_detail_log:
                    log_file = open(
                        os.path.join(test_dir, "cycle{}-detail_{}.csv".format(cycle, data_suffix)), 'w')
                    log_file.write('Time,'
                                   'TX_Power,'
                                   'Target,'
                                   'Error,'
                                   '0x9008,'
                                   '0x9007,'
                                   '\n')

                loop_period = 1
                loop_timeout = 30
                loop_time_start = time.time()
                while True:  # check tx power error/stability
                    tx_power_real = ctypes.c_int16(b.mdio_read(0xB4A0)).value / 100
                    final_err = setting_power - tx_power_real
                    print('tx_power_real:{},setting_power:{},final_err:{}'.format( tx_power_real,
                                                                                    setting_power,
                                                                                    final_err,))
                    if en_detail_log:
                        log_file.write(
                            '{},{},{},{},{},{}\n'.format(
                                datetime.datetime.now().strftime("%H:%M:%S:%f"),
                                tx_power_real,  # TX_Power
                                setting_power,  # TX_Power target
                                final_err,  # error
                                hex(b.mdio_read(0x9008)),
                                hex(b.mdio_read(0x9007)),
                            ))
                        log_file.flush()
                    if abs(final_err) > 0.3 and not tx_dis_asserted:
                        if en_detail_log:
                            log_file.close()
                        log_sum_file.close()
                        print("FAIL: txPower Error exceed SPEC")
                        sys.exit(0)
                    time.sleep(loop_period)
                    if time.time() - loop_time_start > loop_timeout:
                        break
            if en_detail_log:
                log_file.close()

            log_sum_file.write('{},{},{},{},{},{}\n'.format(
                cycle,
                tx_power_real,
                setting_power,
                final_err,
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
            ))
            log_sum_file.flush()

            print("FinalTxPower={}\tFinalErr = {:.2f}\tTimeElapsed:{:.0f}s".format(tx_power_real, final_err,
                                                                                   time.time() - cycle_time_start))
            if ord(self.readInput(0.1)) == 27: #'ESC'
                print("press ESC to break")
                break
            cycle += 1
        log_sum_file.close()

    def est_output_power_stability(self):
        self.check_module_ready()
        channel_count = itla.channels_count
        print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
        cycle = 0
        run_ver = Version(b)
        # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/TxPower_stability/record_FW({})_{}".format(
            hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
        chan_min = 0xa001
        chan_max = 0xa001 + channel_count
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, PreChannel, DestChannel, 0x9008_final, 0x9007_final, final_err\n')
        final_err = 0
        while True:  # loop of sw_channel
            # assert tx_dis
            b.TX_DIS = 1
            # wait for state-machine
            self.assertNotEqual(b.wait_register(0xb016, 0x08, 10, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
            # set tx_power target
            setting_power = random.randint(-15, -9)
            self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 80, 1), b.WAIT_REGISTER_TIMEOUT)
            b.mdio_write(0xb410, setting_power * 100)
            # set tx channel
            chan_src = b.mdio_read(0xb400)
            chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
            # chan_dest = chan_max if chan_src == chan_min else chan_min # 最大幅度切波
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            # deassert tx_dis
            b.TX_DIS = 0
            # wait for ready
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 30, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
            # wait for lock
            self.assertNotEqual(b.wait_register(0x9008, 0x3f, 61),
                                b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
            # log
            sys.stdout.write("cycle: {}\tPreChannel={}\tDestChannel={}".format(cycle, hex(chan_src), hex(chan_dest)))
            sys.stdout.flush()

            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write('Time,'
                           'TX_Power,'
                           'Target,'
                           'Error,'
                           '\n')
            i = 0
            loop_period = 0.005
            loop_timeout = 2
            time_begin = time.time()
            while True:  # check tx power stability
                tx_power_real = (int(b.mdio_read(0xB4A0)) - 0x10000) / 100
                final_err = setting_power - tx_power_real
                log_file.write(
                    '{},{},{},{}\n'.format(
                        datetime.datetime.now().strftime("%H:%M:%S:%f"),
                        tx_power_real,  # TX_Power
                        setting_power,  # TX_Power target
                        final_err,  # error
                    ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:  # 60*2s
                    break
            time_lock = time.time() - time_start
            time.sleep(2)
            log_file.write(
                '{},{},{},{}\n'.format(
                    datetime.datetime.now().strftime("%H:%M:%S:%f"),
                    tx_power_real,  # TX_Power
                    setting_power,  # TX_Power target
                    final_err,  # error
                ))
            log_file.flush()
            log_file.close()

            sys.stdout.write("\tfinal_err = {}\n".format(final_err))
            sys.stdout.flush()
            log_sum_file.write('{},{},{},{},{},{}\n'.format(
                cycle,
                hex(chan_src),
                hex(chan_dest),
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
                final_err,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()

    #Laser power stable check at ready state after setting power and channel at LOW-POWER state.
    def est_FVT0102001(self):
        b.btn_set_cfpwroff(1)
        time.sleep(1)
        b.btn_set_cfpwroff(0)
        self.check_module_ready()
        channel_count = itla.channels_count
        print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
        cycle = 0
        run_ver = Version(b)
        # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/FVT0102001/record_FW({})_{}".format(
            hex(run_ver.val['active']), time.strftime("%Y%m%d%H%M%S"))

        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, PreChannel, DestChannel, 0x9008_final, 0x9007_final, txpower_tar, max_err\n')
        final_err = 0
        while True:  # loop of sw_channel
            # assert MOD_LOPWR
            b.MOD_LOPWR = 1
            # wait for state-machine
            self.assertNotEqual(b.wait_register(0xb016, 0x02, 10, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to lOW POWER
            # set tx_power target
            setting_power = random.randint(-15, -2)
            self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 80, 1), b.WAIT_REGISTER_TIMEOUT)
            b.mdio_write(0xb410, setting_power * 100)
            # set tx channel
            chan_src = b.mdio_read(0xb400)
            chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
            # chan_dest = chan_max if chan_src == chan_min else chan_min # 最大幅度切波
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            # deassert MOD_LOPWR
            b.MOD_LOPWR = 0
            # wait for ready
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
            # wait for lock
            self.assertNotEqual(b.wait_register(0x9008, 0x3f, 61),
                                b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
            # log
            sys.stdout.write("cycle: {}\tPreChannel={}\tDestChannel={}".format(cycle, hex(chan_src), hex(chan_dest)))
            sys.stdout.flush()

            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write('Time,'
                           'TX_Power,'
                           'Target,'
                           'Error,'
                           '\n')
            i = 0
            loop_period = 0.005
            loop_timeout = 10
            # time_begin = time.time()
            max_err = 0
            while True:  # check tx power stability
                tx_power_real = ctypes.c_int16(b.mdio_read(0xb4a0)).value/100
                curr_err = abs(setting_power - tx_power_real)
                max_err = curr_err if curr_err > max_err else max_err
                log_file.write(
                    '{},{:.03f},{:.03f},{:.03f}\n'.format(
                        datetime.datetime.now().strftime("%H:%M:%S:%f"),
                        tx_power_real,  # TX_Power
                        setting_power,  # TX_Power target
                        max_err,  # error
                    ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:  # 10s
                    break
            # time_lock = time.time() - time_start
            time.sleep(loop_period)
            log_file.write(
                '{},{:.03f},{:.03f},{:.03f}\n'.format(
                    datetime.datetime.now().strftime("%H:%M:%S:%f"),
                    tx_power_real,  # TX_Power
                    setting_power,  # TX_Power target
                    final_err,  # error
                ))
            log_file.flush()
            log_file.close()

            sys.stdout.write("\tmax_err = {}\n".format(max_err))
            sys.stdout.flush()
            log_sum_file.write('{},{},{},{},{},{:.03f},{:.03f}\n'.format(
                cycle,
                hex(chan_src),
                hex(chan_dest),
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
                setting_power,
                max_err,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()

    def est_txpower(self):
        cycle = 0
        run_ver = Version(b)
        # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/TxPower_stability/record_FW({})_{}".format(
            hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        # log
        log_file = open(
            os.path.join(test_dir, "apc_err_record-{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write('Time,'
                       'TX_Power,'
                       'Target,'
                       'Error,'
                       'TX_VOA,'
                       # 'apc_service,'
                       # 'apc_stage,'
                       'apc_diff,'
                       'apc_output,'
                       # '9008,'
                       # '9007,'
                       # 'abc_stage,'
                       # 'demod_0,'
                       # 'demod_1,'
                       # 'demod_2,'
                       # 'demod_3,'
                       # 'demod_4,'
                       # 'demod_5,'
                       '\n')
        loop_period = 1
        loop_timeout = 120
        time_start = time.time()
        setting_power = apc.target
        tx_voa = Aout(b, "TX_VOA_DAC")
        while True:  # check tx power stability
            tx_power_real = (int(b.mdio_read(0xb4a0)) - 65536) / 100
            final_err = setting_power - tx_power_real
            tx_voa_dc = tx_voa.aval
            log_file.write(
                '{},{},{},{},{},{},{}\n'.format(
                    datetime.datetime.now().strftime("%H:%M:%S:%f"),
                    tx_power_real,  # TX_Power
                    setting_power,  # TX_Power target
                    final_err,  # error
                    tx_voa_dc,
                    (b.mdio_read(0x9305)) / 1000,  # apc_diff
                    (b.mdio_read(0x9306)) / 1000,  # apc_output
                    # hex(b.mdio_read(0x9008)),
                    # hex(b.mdio_read(0x9007)),
                    # bin(abc.stage_get_all()),
                    # abc.curr_demod(0),
                    # abc.curr_demod(1),
                    # abc.curr_demod(2),
                    # abc.curr_demod(3),
                    # abc.curr_demod(4),
                    # abc.curr_demod(5),

                ))
            log_file.flush()
            time.sleep(loop_period)
            if time.time() - time_start > loop_timeout:  # 60*2s
                break
        log_file.close()

    def est_pid_lock_track_fvt_err(self):
        # b.MOD_LOPWR = 1
        # b.TX_DIS = 1
        # time.sleep(5)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180), b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to DSP locked

        channel_count = itla.channels_count
        txpower_target = apc.target
        print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
        cycle = 0
        run_ver = Version(b)
        # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/pid_lock_track_fvt_err/record_FW({})_{}".format(
            hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
        chan_min = 0xa001
        chan_max = 0xa001 + channel_count
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, PreChannel, DestChannel, 0x9008_final, 0x9007_final, locktime\n')
        while True:  # loop of sw_channel
            chan_src = b.mdio_read(0xb400)
            chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
            # chan_dest = chan_max if chan_src == chan_min else chan_min # 最大幅度切波
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            sys.stdout.write("cycle: {}\tPreChannel={}\tDestChannel={}".format(cycle, hex(chan_src), hex(chan_dest)))
            sys.stdout.flush()
            # self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 60, 0),
            #                     Broker.WAIT_REGISTER_TIMEOUT)  # Module Ready for MDIO Write
            # self.assertEqual(b.mdio_read(0xb400), chan_dest)  # check channel
            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write('0x9008, '
                           '0x9007, '
                           'TX_Power,'
                           'apc_diff, '
                           'TX_VOA_DAC, '
                           'PH0_demod,'
                           'PH1_demod,'
                           'PH2_demod,'
                           'PH3_demod,'
                           'PH4_demod,'
                           'PH5_demod,'
                           '\n')
            i = 0
            loop_period = 1
            loop_timeout = 200
            while b.mdio_read(0xb050) >> 15 == 0x00 or b.mdio_read(
                    0x9008) != 0x3f:  # record until Module Ready for MDIO Write

                log_file.write('{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                    hex(b.mdio_read(0x9008)),  # 0x9008
                    hex(b.mdio_read(0x9007)),  # 0x9007
                    (int(b.mdio_read(0xb4a0)) - 65536) / 100,  # TX_Power
                    (txpower_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100),  # TX_Power diff
                    (b.mdio_read(0x92b0) / 1000),  # TX_VOA_DAC
                    (b.mdio_read_float(0x9310, 0)),  # PH0_demod
                    (b.mdio_read_float(0x9312, 0)),  # PH1_demod
                    (b.mdio_read_float(0x9314, 0)),  # PH2_demod
                    (b.mdio_read_float(0x9316, 0)),  # PH3_demod
                    (b.mdio_read_float(0x9318, 0)),  # PH4_demod
                    (b.mdio_read_float(0x931A, 0)),  # PH5_demod
                ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:
                    print("lock error occurred")
                    while b.mdio_read(0xb050) >> 15 == 0x00:
                        time.sleep(1)
                    apc.service = 0
                    abc.service = 0

                    os.system("pause")
                    break
            time_lock = time.time() - time_start
            time.sleep(2)
            log_file.write('{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                hex(b.mdio_read(0x9008)),  # 0x9008
                hex(b.mdio_read(0x9007)),  # 0x9007
                (int(b.mdio_read(0xb4a0)) - 65536) / 100,  # TX_Power
                (txpower_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100),  # TX_Power diff
                (b.mdio_read(0x92b0) / 1000),  # TX_VOA_DAC
                (b.mdio_read_float(0x9310, 0)),  # PH0_demod
                (b.mdio_read_float(0x9312, 0)),  # PH1_demod
                (b.mdio_read_float(0x9314, 0)),  # PH2_demod
                (b.mdio_read_float(0x9316, 0)),  # PH3_demod
                (b.mdio_read_float(0x9318, 0)),  # PH4_demod
                (b.mdio_read_float(0x931A, 0)),  # PH5_demod
            ))
            log_file.flush()
            log_file.close()

            sys.stdout.write("\ttime_used = {}\n".format(time_lock))
            sys.stdout.flush()
            log_sum_file.write('{},{},{},{},{},{}\n'.format(
                cycle,
                hex(chan_src),
                hex(chan_dest),
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
                time_lock,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()

    # test pid by switching channel
    def est_apc_abc_pid(self):
        # b.MOD_LOPWR = 1
        # b.TX_DIS = 1
        # time.sleep(5)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180), b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
        # self.assertNotEqual(b.wait_register_bit(0x9008, 4, 1, 80, 1), b.WAIT_REGISTER_TIMEOUT)  # wait abc lock in 80s
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to DSP locked
        b.mdio_write_bit(0x9302, 0, 1)  # enable pid_status refresh
        channel_count = itla.channels_count
        print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
        cycle = 0
        run_ver = Version(b)
        # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/PID_Incremental/record_FW({})_{}".format(
            hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
        chan_min = 0xa001
        chan_max = 0xa001 + channel_count
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, PreChannel, DestChannel, 0x9008_final, 0x9007_final, locktime\n')
        while True:  # loop of sw_channel
            chan_src = b.mdio_read(0xb400)
            chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
            # chan_dest = chan_max if chan_src == chan_min else chan_min # 最大幅度切波
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            sys.stdout.write("cycle: {}\tPreChannel={}\tDestChannel={}".format(cycle, hex(chan_src), hex(chan_dest)))
            sys.stdout.flush()
            # self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 60, 0),
            #                     Broker.WAIT_REGISTER_TIMEOUT)  # Module Ready for MDIO Write
            # self.assertEqual(b.mdio_read(0xb400), chan_dest)  # check channel
            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write('0x9008, '
                           '0x9007, '
                           'APC_Active, '
                           'APC_state, '
                           'TX_Power,'
                           'MPD_DC_ADC, '
                           'TX_VOA_DAC, '
                           'apc_diff, '
                           'apc_output, '
                           'MZ_MPD_DC_ADC,'
                           'abc_active,'
                           'abc_stage,'
                           'PH0_stage,'
                           'PH0_demod,'
                           'PH0_DAC,'
                           'PH1_stage,'
                           'PH1_demod,'
                           'PH1_DAC,'
                           'PH2_stage,'
                           'PH2_demod,'
                           'PH2_DAC,'
                           'PH3_stage,'
                           'PH3_demod,'
                           'PH3_DAC, '
                           'PH4_stage,'
                           'PH4_demod,'
                           'PH4_DAC, '
                           'PH5_stage,'
                           'PH5_demod,'
                           'PH5_DAC'
                           '\n')
            i = 0
            loop_period = 1
            loop_timeout = 200
            while b.mdio_read(0xb050) >> 15 == 0x00 or b.mdio_read(
                    0x9008) & 0x30 != 0x30:  # record until Module Ready for MDIO Write

                log_file.write(
                    '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                        hex(b.mdio_read(0x9008)),  # 0x9008
                        hex(b.mdio_read(0x9007)),  # 0x9007
                        hex(b.mdio_read(0x9303)),  # APC_Active
                        1 if (b.mdio_read(0x9008) & 0x20) else 0,  # APC_state
                        int(b.mdio_read(0xB4A0)) / 100,  # TX_Power
                        (b.mdio_read(0x9304)) / 1000,  # MPD_DC_ADC
                        (b.mdio_read(0x9305)) / 1000,  # TX_VOA_DAC
                        (b.mdio_read_float(0x9306, 1)),  # apc_diff
                        (b.mdio_read(0x9308)) / 1000,  # apc_output

                        (b.mdio_read(0x930B)) / 1000,  # MZ_MPD1_DC_ADC
                        bin(b.mdio_read(0x9309)),  # abc_active
                        bin(b.mdio_read(0x930A)),  # abc_stage

                        1 if (b.mdio_read(0x930A) & 0x01) else 0,  # PH0_stage
                        (b.mdio_read_float(0x9310, 0)),  # PH0_demod
                        (b.mdio_read(0xB3E0)) / 500,  # PH0_DAC

                        1 if b.mdio_read(0x930A) & 0x02 else 0,  # PH1_stage
                        (b.mdio_read_float(0x9312, 0)),  # PH1_demod
                        (b.mdio_read(0xB3A0)) / 500,  # PH1_DAC

                        1 if b.mdio_read(0x930A) & 0x04 else 0,  # PH2_stage
                        (b.mdio_read_float(0x9314, 0)),  # PH2_demod
                        (b.mdio_read(0xB3B0)) / 500,  # PH2_DAC

                        1 if b.mdio_read(0x930A) & 0x08 else 0,  # PH3_stage
                        (b.mdio_read_float(0x9316, 0)),  # PH3_demod
                        (b.mdio_read(0xB3F0)) / 500,  # PH3_DAC

                        1 if b.mdio_read(0x930A) & 0x10 else 0,  # PH4_stage
                        (b.mdio_read_float(0x9318, 0)),  # PH4_demod
                        (b.mdio_read(0xB3C0)) / 500,  # PH4_DAC

                        1 if b.mdio_read(0x930A) & 0x20 else 0,  # PH5_stage
                        (b.mdio_read_float(0x931A, 0)),  # PH5_demod
                        (b.mdio_read(0xB3D0)) / 500,  # PH5_DAC
                    ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:  # 60*2s
                    break
            time_lock = time.time() - time_start
            time.sleep(2)
            log_file.write(
                '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                    hex(b.mdio_read(0x9008)),  # 0x9008
                    hex(b.mdio_read(0x9007)),  # 0x9007
                    hex(b.mdio_read(0x9303)),  # APC_Active
                    1 if (b.mdio_read(0x9008) & 0x20) else 0,  # APC_state
                    int(b.mdio_read(0xB4A0)) / 100,  # TX_Power
                    (b.mdio_read(0x9304)) / 1000,  # MPD_DC_ADC
                    (b.mdio_read(0x9305)) / 1000,  # TX_VOA_DAC
                    (b.mdio_read_float(0x9306, 1)),  # apc_diff
                    (b.mdio_read(0x9308)) / 1000,  # apc_output

                    (b.mdio_read(0x930B)) / 1000,  # MZ_MPD1_DC_ADC
                    bin(b.mdio_read(0x9309)),  # abc_active
                    bin(b.mdio_read(0x930A)),  # abc_stage

                    1 if (b.mdio_read(0x930A) & 0x01) else 0,  # PH0_stage
                    (b.mdio_read_float(0x9310, 0)),  # PH0_demod
                    (b.mdio_read(0xB3E0)) / 500,  # PH0_DAC

                    1 if b.mdio_read(0x930A) & 0x02 else 0,  # PH1_stage
                    (b.mdio_read_float(0x9312, 0)),  # PH1_demod
                    (b.mdio_read(0xB3A0)) / 500,  # PH1_DAC

                    1 if b.mdio_read(0x930A) & 0x04 else 0,  # PH2_stage
                    (b.mdio_read_float(0x9314, 0)),  # PH2_demod
                    (b.mdio_read(0xB3B0)) / 500,  # PH2_DAC

                    1 if b.mdio_read(0x930A) & 0x08 else 0,  # PH3_stage
                    (b.mdio_read_float(0x9316, 0)),  # PH3_demod
                    (b.mdio_read(0xB3F0)) / 500,  # PH3_DAC

                    1 if b.mdio_read(0x930A) & 0x10 else 0,  # PH4_stage
                    (b.mdio_read_float(0x9318, 0)),  # PH4_demod
                    (b.mdio_read(0xB3C0)) / 500,  # PH4_DAC

                    1 if b.mdio_read(0x930A) & 0x20 else 0,  # PH5_stage
                    (b.mdio_read_float(0x931A, 0)),  # PH5_demod
                    (b.mdio_read(0xB3D0)) / 500,  # PH5_DAC
                ))
            log_file.flush()
            log_file.close()

            sys.stdout.write("\ttime_used = {}\n".format(time_lock))
            sys.stdout.flush()
            log_sum_file.write('{},{},{},{},{},{}\n'.format(
                cycle,
                hex(chan_src),
                hex(chan_dest),
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
                time_lock,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()

    def est_apc_abc_pid_old(self):

        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180), b.WAIT_REGISTER_TIMEOUT)  # wait abc/apc lock in 180s
        # self.assertNotEqual(b.wait_register_bit(0x9008, 4, 1, 80, 1), b.WAIT_REGISTER_TIMEOUT)  # wait abc lock in 80s
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to DSP locked
        channel_count = itla.channels_count
        print("channel_count:{}".format(channel_count))
        cycle = 0
        chan_src = 0
        chan_dest = 0
        test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.mkdir(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, PreChannel, DestChannel, 0x9008_final, locktime\n')
        while True:  # loop of sw_channel
            chan_src = b.mdio_read(0xb400)
            chan_dest = 0xa001 + random.randint(0, channel_count)
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            print("cycle:", cycle, '\tPreChannel=', hex(chan_src), '\tDestChannel=', hex(chan_dest))
            # self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 60, 0),
            #                     Broker.WAIT_REGISTER_TIMEOUT)  # Module Ready for MDIO Write
            # self.assertEqual(b.mdio_read(0xb400), chan_dest)  # check channel
            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write(
                '0x9008, 0x9007, APC_Active, APC_state, TX_Power,MPD_DC_ADC, TX_VOA_DAC, apc_diff, apc_output, abc_active,abc_stage,MZ_MPD_DC_ADC,PH0_demod,PH1_demod,PH2_demod,PH3_demod,PH4_demod,PH5_demod,PH0_cur_out ,PH1_cur_out, PH2_cur_out, PH3_cur_out, PH4_cur_out, PH5_cur_out,PH0_DAC ,PH1_DAC, PH2_DAC, PH3_DAC, PH4_DAC, PH5_DAC\n')
            i = 0
            loop_period = 1
            loop_timeout = 200
            while b.mdio_read(0xb050) >> 15 == 0x00 or b.mdio_read(
                    0x9008) != 0x3f:  # record until Module Ready for MDIO Write

                log_file.write(
                    '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                        hex(b.mdio_read(0x9008)),
                        hex(b.mdio_read(0x9007)),
                        hex(b.mdio_read(0x9317)),
                        (b.mdio_read(0x907b)),
                        (b.mdio_read(0xB4A0)) / 100,
                        (b.mdio_read(0x9303)) / 1000,
                        (b.mdio_read(0x9304)) / 1000,
                        (b.mdio_read(0x9305)) / 1000,
                        (b.mdio_read(0x9306)) / 1000,
                        bin(b.mdio_read(0x9316)),
                        bin(b.mdio_read(0x9307)),
                        (b.mdio_read(0x9318)) / 1000,
                        (b.mdio_read(0x9308)) / 1000,
                        (b.mdio_read(0x9309)) / 1000,
                        (b.mdio_read(0x930A)) / 1000,
                        (b.mdio_read(0x930B)) / 1000,
                        (b.mdio_read(0x930C)) / 1000,
                        (b.mdio_read(0x930D)) / 1000,
                        (b.mdio_read(0x9310)) / 1000,
                        (b.mdio_read(0x9311)) / 1000,
                        (b.mdio_read(0x9312)) / 1000,
                        (b.mdio_read(0x9313)) / 1000,
                        (b.mdio_read(0x9314)) / 1000,
                        (b.mdio_read(0x9315)) / 1000,
                        (b.mdio_read(0xB3E0)) / 500,
                        (b.mdio_read(0xB3A0)) / 500,
                        (b.mdio_read(0xB3B0)) / 500,
                        (b.mdio_read(0xB3F0)) / 500,
                        (b.mdio_read(0xB3C0)) / 500,
                        (b.mdio_read(0xB3D0)) / 500,

                    ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:  # 60*2s
                    break
            time.sleep(2)
            log_file.write(
                '{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                    hex(b.mdio_read(0x9008)),
                    hex(b.mdio_read(0x9007)),
                    hex(b.mdio_read(0x9317)),
                    (b.mdio_read(0x907b)),
                    (b.mdio_read(0xB4A0)) / 100,
                    (b.mdio_read(0x9303)) / 1000,
                    (b.mdio_read(0x9304)) / 1000,
                    (b.mdio_read(0x9305)) / 1000,
                    (b.mdio_read(0x9306)) / 1000,
                    bin(b.mdio_read(0x9316)),
                    bin(b.mdio_read(0x9307)),
                    (b.mdio_read(0x9318)) / 1000,
                    (b.mdio_read(0x9308)) / 1000,
                    (b.mdio_read(0x9309)) / 1000,
                    (b.mdio_read(0x930A)) / 1000,
                    (b.mdio_read(0x930B)) / 1000,
                    (b.mdio_read(0x930C)) / 1000,
                    (b.mdio_read(0x930D)) / 1000,
                    (b.mdio_read(0x9310)) / 1000,
                    (b.mdio_read(0x9311)) / 1000,
                    (b.mdio_read(0x9312)) / 1000,
                    (b.mdio_read(0x9313)) / 1000,
                    (b.mdio_read(0x9314)) / 1000,
                    (b.mdio_read(0x9315)) / 1000,
                    (b.mdio_read(0xB3E0)) / 500,
                    (b.mdio_read(0xB3A0)) / 500,
                    (b.mdio_read(0xB3B0)) / 500,
                    (b.mdio_read(0xB3F0)) / 500,
                    (b.mdio_read(0xB3C0)) / 500,
                    (b.mdio_read(0xB3D0)) / 500,

                ))
            log_file.flush()
            log_file.close()

            time_lock = time.time() - time_start
            log_sum_file.write('{},{},{},{},{}\n'.format(
                cycle,
                hex(chan_src),
                hex(chan_dest),
                hex(b.mdio_read(0x9008)),
                time_lock,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()

    def est_Stress_lowpwr(self):
        # b.MOD_LOPWR = 1
        # b.TX_DIS = 1
        # time.sleep(5)
        abc_vga = Aout(b, 'ABC_VGA_R')
        print("0x9063:{}".format(hex(b.mdio_read(0x9063))))
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to ready
        self.assertNotEqual(b.wait_register_bit(0x9008, 4, 1, 80, 1), b.WAIT_REGISTER_TIMEOUT)  # wait abc lock in 80s
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), b.WAIT_REGISTER_TIMEOUT)  # wait to DSP locked
        cycle = 0
        run_ver = Version(b)
        print('running FW version = {}'.format(hex(run_ver.val['A_image'])))
        test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/Stress_lowpwr/record_FW({})_{}".format(
            hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
        # test_dir = "C:\\Users\\xianqing.shao62\\Documents\\Private documents\\Test_Records\\Stress_Lowpwr\\record_{}".format(time.strftime("%Y%m%d%H%M%S"))
        print(test_dir)
        if not (os.path.exists(test_dir)):
            os.makedirs(test_dir)
        log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_sum_file.write('cycle, 0x9008_final, ReadyTime\n')
        while True:  # loop of Stress_lowpwr
            b.MOD_LOPWR = 1
            time.sleep(5)
            b.MOD_LOPWR = 0
            print("cycle:", cycle, '\tLowpower Stress Test')
            # self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 60, 0),
            #                     Broker.WAIT_REGISTER_TIMEOUT)  # Module Ready for MDIO Write
            # self.assertEqual(b.mdio_read(0xb400), chan_dest)  # check channel
            time_start = time.time()

            log_file = open(
                os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
            log_file.write('0x9008, '
                           '0x9007, '
                           '0xb016, '
                           'VGA, '
                           '\n')
            i = 0
            loop_period = 1
            loop_timeout = 200
            while b.mdio_read(0xb016) != 0x20:  # record until Module Ready for MDIO Write

                log_file.write('{},{},{},{}\n'.format(
                    hex(b.mdio_read(0x9008)),  # 0x9008
                    hex(b.mdio_read(0x9007)),  # 0x9007
                    hex(b.mdio_read(0xb016)),  # 0xb016
                    abc_vga.aval
                ))
                log_file.flush()
                time.sleep(loop_period)
                i += 1
                if time.time() - time_start > loop_timeout:
                    break
            time.sleep(2)
            log_file.write('{},{},{},{}\n'.format(
                hex(b.mdio_read(0x9008)),  # 0x9008
                hex(b.mdio_read(0x9007)),  # 0x9007
                hex(b.mdio_read(0xb016)),  # 0xb016
                abc_vga.aval
            ))
            log_file.flush()
            log_file.close()

            time_lock = time.time() - time_start
            log_sum_file.write('{},{},{}\n'.format(
                cycle,
                hex(b.mdio_read(0x9008)),
                time_lock,
            ))
            log_sum_file.flush()
            cycle += 1
        log_sum_file.close()


# Function list
def print_all_alarm_reg(b, cycle):
    time_stamp = time.strftime('%Y-%m-%d-%H-%M-%S', time.localtime(time.time()))
    log_file = "C:/Users/xianqing.shao62/Documents/Private documents/test_[cycle_" + str(
        cycle) + "]_" + time_stamp + ".log"
    f = open(log_file, mode='w', encoding='utf-8')
    sys.stdout = f
    print("cycle: ", cycle)
    for i in range(5):
        print('0xb580=', bin(b.mdio_read(0xb580)))  # Network Lane RX OTN Status
        print('0xb590=', bin(b.mdio_read(0xb590)))  # Network Lane RX OTN Status Latch
        print()
        time.sleep(1)
    # if b.mdio_read(0xb580) != 0:
    print('ch1 OTN alarms: 0x9080=', bin(b.mdio_read(0x9080)))
    print('ch2 OTN alarms: 0x9081=', bin(b.mdio_read(0x9081)))
    print('OTN GMP Alarms: 0x9082=', bin(b.mdio_read(0x9082)))
    for i in range(8):
        print(hex(0xb700 + i), bin(b.mdio_read(0xb700 + i)))
    for i in range(8):
        print(hex(0xb710 + i), bin(b.mdio_read(0xb710 + i)))
    for i in range(10):
        print(hex(0x9083 + i), bin(b.mdio_read(0x9083 + i)))
    for i in range(10):
        print(hex(0x9280 + i), bin(b.mdio_read(0x9280 + i)))

    print('Fec')
    print('0x9416(ch1_bit_count)=', hex(b.mdio_read_uint64(0x9416, Broker.LITTLE_ENDIAN)))
    print('0x941A(ch1_corrected)=', hex(b.mdio_read_uint64(0x941A, Broker.LITTLE_ENDIAN)))
    print('0x9427(ch1_uncorrect) =', hex(b.mdio_read(0x9427)))
    print('0x941F(ch2_bit_count)=', hex(b.mdio_read_uint64(0x941F, Broker.LITTLE_ENDIAN)))
    print('0x9423(ch2_corrected)=', hex(b.mdio_read_uint64(0x9423, Broker.LITTLE_ENDIAN)))
    print('0x9428(ch2_uncorrect) =', hex(b.mdio_read(0x9428)))

    print('PM counter')
    for i in range(2 * 3 * 8 * 2):
        print(hex(0x9296 + 4 * i), hex(b.mdio_read_uint64(0x9296 + 4 * i, Broker.LITTLE_ENDIAN)))
    f.close()
    sys.stdout = sys.__stdout__


def wait_gpio_equal(gpio, value, timeout):
    epoch = time.time()
    while gpio.state != value:
        if time.time() - epoch > timeout:
            return 0xFFFFFFFF
        time.sleep(1)
    print('wait gpio OK, id=', gpio.id, 'value=', hex(value), 'time=', time.time() - epoch)
    return time.time() - epoch


def is_Ready_MSA():
    return b.mdio_read(0xB016) == 0x20


def is_TxOff_MSA():
    return b.mdio_read(0xB016) == 1 << 3


def trap_into_fault(timeout=30, reason=0):
    if reason == 0:
        b.mdio_write_bit(0x900A, 3, 1)
    elif reason == 1:
        # b.voltage = 3.595
        b.voltage = 3.56
    else:
        print('invalid reason trap_into_fault')
        return False
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x40:  # fault
        print('b016=', hex(b.mdio_read(0xb016)))
        if time.time() - epoch > timeout:
            return False
        time.sleep(1)
    return True


def check_module_ready(op="power_cycle"):
    if b.mdio_read(0xb016) == 2:
        b.MOD_LOPWR = 0
        b.TX_DIS = 0

    begval = time.time()
    sflag = False
    for ii in range(600):
        if b.mdio_read(0xB016) == 0x20:
            sflag = True
            endval = time.time()
            print("Module enter Ready")
            break
        else:
            time.sleep(1)
            print('Power-On Waiting Times:', ii)
            print('current status:', b.mdio_read(0xB016))

    if not sflag:
        raise ValueError("can't enter ready")
    else:
        runval = int(endval - begval)
        print("The timing from %s to module ready is: " % op, runval)
        return runval


def check_module_ready_nowait(op="power_cycle"):
    epoch = time.time()
    while (True):
        if b.mdio_read(0xB016) == 0x20:
            break
        if time.time() - epoch > 600:
            raise ValueError("can't enter ready")
    runval = int(time.time() - epoch)
    print("The timing from %s to module ready is: " % op, runval)


def wait_dsp_ready(dsp, timeout):
    start = time.time()
    i = 0
    while b.mdio_read(0xd80a) != 9:
        time.sleep(1)
        print('wait dsp ready...', i)
        i += 1
        if time.time() - start > timeout:
            return False
    return True


def wait_module_ready(timeout):
    epoch = time.time()
    i = 0
    while b.mdio_read(0xb016) != 0x20:  # ready
        time.sleep(1)
        print('\rWait_module_ready, i={}, 9008={},d80a={} ...'.format(i, bin(b.mdio_read(0x9008)), b.mdio_read(0xd80a)),
              end='')
        if time.time() - epoch > timeout:
            print('module can not reach ready!')
            return False
        i += 1
    print('module reach ready')
    return time.time() - epoch


def wait_9008_ready(timeout=90):
    epoch = time.time()
    i = 0
    while (b.mdio_read(0x9008) >> 3 & 0x7) != 0x7:
        time.sleep(1)
        print('\rwait_9008_ready, i={}, 9008={} ...'.format(i, bin(b.mdio_read(0x9008))), end='')
        if time.time() - epoch > timeout:
            print('\n9008 can not reach ready in {}s'.format(timeout))
            return False
        i += 1
    print('\n9008 reach ready')
    return time.time() - epoch


def wait_txpower_steady(timeout=6):
    epoch = time.time()
    while (True):
        if (abs(ddm.tx_power - ddm.tx_power_target)) <= 0.3:
            return time.time() - epoch
        if time.time() - epoch > timeout:
            print('wait_txpower_steady timeout!')
            return False
        time.sleep(0.01)


def wait_dsp_locked(dsp, timeout=300):
    epoch = time.time()
    i = 0
    while dsp.get_ism_status() != 0xff:
        time.sleep(1)
        print('\rWait_dsp_locked, i={}, 9007={} ...'.format(i, b.mdio_read(0x9007)), end='')
        if time.time() - epoch > timeout:
            print('dsp can not be locked!')
            return False
        i += 1
    print('dsp is locked')
    return time.time() - epoch


def wait_module_to_state(state, timeout, sleep_time=1):
    return b.wait_register(0xb016, state, timeout, sleep_time)


def wait_module_to_txoff(timeout):
    return wait_module_to_state(0x8, timeout, 0.5)


def wait_module_to_lopwr(timeout):
    return wait_module_to_state(0x2, timeout, 0.5)


def wait_mdio_write_ready(timeout=60):
    epoch = time.time()
    while not b.mdio_write_is_ready():
        time.sleep(1)
        print('wait_mdio_write_ready...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch


def wait_abc_locked(abc, timeout):
    epoch = time.time()
    i = 0
    while abc.stage_get_all() != 0x3f:
        time.sleep(1)
        print('\rwait_abc_locked, i={}, 9008={} ...'.format(i, bin(b.mdio_read(0x9008))), end='')
        if time.time() - epoch > timeout:
            print('wait_abc_locked can not be locked in {}s'.format(timeout))
            return False
        i += 1
    return time.time() - epoch


def power_cycle(sleepTime=1):
    print("Begin to module power cycle!")
    b.btn_set_cfpwroff(1)
    time.sleep(sleepTime)
    b.btn_set_cfpwroff(0)


def module_hardware_reset(sleepTime=1):
    print("Begin to module hardware reset!")
    b.pin_set('MRST', 0)
    time.sleep(sleepTime)
    b.pin_set('MRST', 1)


def module_tx_disable(sleepTime=2):
    print("Begin to module tx disable and enable!")
    b.pin_set('TXD', 1)
    time.sleep(sleepTime)
    b.pin_set('TXD', 0)


def module_low_power(sleepTime=2):
    print("Begin to module low power assert and deassert!")
    b.pin_set('LPW', 1)
    time.sleep(sleepTime)
    b.pin_set('LPW', 0)


def from_lopwr_to_ready():
    b.pin_set('LPW', 1)
    time.sleep(3)
    print('b016=', hex(b.mdio_read(0xb016)))
    b.pin_set('LPW', 0)
    b.pin_set('TXD', 0)


def from_txoff_to_ready():
    b.pin_set('TXD', 1)
    time.sleep(3)
    print('b016=', hex(b.mdio_read(0xb016)))
    b.pin_set('TXD', 0)


def enter_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x1100)  # enter user password
    while not b.mdio_write_is_ready():
        pass


def enter_vendor_password():
    b.mdio_write(0xb000, Flash.VENDOR_NVR_PASSWORD_VALUE >> 16)
    b.mdio_write(0xb001, Flash.VENDOR_NVR_PASSWORD_VALUE & 0xffff)  # enter vendor password
    while not b.mdio_write_is_ready():
        pass


def clear_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x0000)  # enter wrong password to clear password
    while not b.mdio_write_is_ready():
        pass


def switchWM():
    wait_dsp_locked(dsp)
    print(b.mdio_read(0xb400))
    print("Begin to switch wavelength")
    val = random.randint(41429, 41729)
    val = int(hex(val), 16)
    b.mdio_write(0xb400, val)
    print(b.mdio_read(0xb400))
    time.sleep(15)
    wait_dsp_locked(dsp)


def uint64_little_endian(start_addr):
    return (b.mdio_read(start_addr + 3) << 48) | (b.mdio_read(start_addr + 2) << 32) | (
            b.mdio_read(start_addr + 1) << 16) | b.mdio_read(start_addr)


def ber():
    for cycle in range(2):
        print('cycle=', cycle)
        # power_cycle(1)
        module_hardware_reset(1)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        wait_module_ready(200)

        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)
        set_prbs_big_loop(ch1, ch2, 1)

        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + log_name + "-{}-{}.csv").format(cycle, time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'network BER',
            'network uncorrected codeword count',
            'client BER',
            'TX Power',
            'RX Power',
            'Case temp',
            'ITLA temp'
            'cfppwr'
            '\n'
        ]]))

        for index in range(30):
            ca.TriggerMonitors()
            time.sleep(1)
            ca.TriggerMonitors()

            cha_ingr = ca.GetErrorCorrectionStatistics(ch1, 1)
            chc_ingr = ca.GetErrorCorrectionStatistics(ch2, 1)
            cha_egr = ca.GetErrorCorrectionStatistics(ch1, 2)
            chc_egr = ca.GetErrorCorrectionStatistics(ch2, 2)
            cha_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 2)
            chc_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 2)
            cha_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 1)
            chc_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 1)

            network_bit_count = cha_ingr['accum_bit_count'] + chc_ingr['accum_bit_count']
            network_corrected_error_count = cha_ingr['accum_corrected_error_count'] + chc_ingr[
                'accum_corrected_error_count']
            network_accum_uncorrected_codeword_count = cha_ingr['accum_uncorrected_codeword_count'] + chc_ingr[
                'accum_uncorrected_codeword_count']
            client_bit_count = cha_egr['accum_bit_count'] + chc_egr['accum_bit_count']
            client_corrected_error_count = cha_egr['accum_corrected_error_count'] + chc_egr[
                'accum_corrected_error_count']
            client_accum_uncorrected_codeword_count = cha_egr['accum_uncorrected_codeword_count'] + chc_egr[
                'accum_uncorrected_codeword_count']

            if network_bit_count == 0:
                network_ber = '---'
            else:
                network_ber = network_corrected_error_count / network_bit_count

            if client_bit_count == 0:
                client_ber = '---'
            else:
                client_ber = client_corrected_error_count / client_bit_count

            values = [
                time.strftime("%Y-%m-%d %H:%M:%S"),
                network_ber,
                network_accum_uncorrected_codeword_count,
                client_ber,
                ddm.tx_power,
                ddm.rx_power,
                ddm.case_temp,
                itla.temperature,
                b.cfppwr,
                '\n'
            ]
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            print('index=', index, values, client_bit_count, client_corrected_error_count,
                  client_accum_uncorrected_codeword_count)

    log_file.close()


def zr_ber():
    print("Begin to test 400zr ber: ")
    dsp.SetPcsTestPatternGeneratorConfig(4, 1, 1, 1)
    dsp.SetPcsTestPatternCheckerConfig(4, 2, 1, 1)

    dsp.SetCoreCfecTestPatternGeneratorConfig(6, 1)
    dsp.SetCoreCfecTestPatternCheckerConfig(6, 1)

    log_file = open(
        "chameleon-400zr-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, Bit_count, Error_count, "
                   "Resync_count, Accum_fas_bit_count, "
                   "accum_fas_error_count\n")
    i = 0
    for i in range(21):
        dsp.TriggerMonitors()
        rsp = dsp.get_PcsTestPatternCheckerStatistics(4, 2)
        lineside = dsp.get_CoreCfecTestPatternCheckerCounters()
        FAW = dsp.get_FawErrorStatistics()
        log_file.write('{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
            lineside['bit_count'],
            lineside['error_count'],
            lineside['resync_count'],
            FAW['accum_fas_bit_count'],
            FAW['accum_fas_error_count']))
        print(i, lineside['bit_count'], lineside['error_count'], lineside['resync_count'], FAW['accum_fas_bit_count'],
              FAW['accum_fas_error_count'], FAW['accum_fas_error_count'] / FAW['accum_fas_bit_count'])
        i += 1
        # time.sleep(1)


def set_prbs_big_loop_one_channel(ch, status):
    ca.SetOtuClientTestPatternGeneratorConfig(ch, 1, 7, 0, status)  # host ingress generator
    ca.SetOtuClientTestPatternCheckerConfig(ch, 2, 7, status)  # host egress checker
    ca.SetOtuClientTestPatternCheckerConfig(ch, 1, 7, status)  # network ingress checker


def set_prbs_big_loop(ch1, ch2, status):
    for ch in [ch1, ch2]:
        set_prbs_big_loop_one_channel(ch, status)
    b.mdio_write_bit(0xd801, 10, status)


def bar(t):
    len = 50
    for i in range(len):
        print('\rProgess: {} {:d}%'.format("#" * i, int(i / len * 100)), end='')
        time.sleep(t / len)
    print("\r\n")


def get_mdio_read_timing(count=1):
    epoch = time.time()
    for i in range(0, count):
        b.mdio_read(0xb016)
    return (time.time() - epoch) / count  # about 10ms


ODCC_STATUS = ["Idle", "Complete", "In_progress", "Failed", ]


def get_odcc_command_status(addr):
    status = b.mdio_read(addr) & 0b11
    return ODCC_STATUS[status]


def wait_odcc_cmd_completed(addr, time_out=10):
    returnStatus = 'In_progress'
    timeStartTick = time.time()
    status = get_odcc_command_status(addr)
    while (1):
        if status == 'Complete':
            returnStatus = 'Complete'
            break
        elif status == 'Failed':
            returnStatus = 'Failed'
            break
        elif status == 'Idle':
            returnStatus = 'Idle'
            break
        else:  # in progress
            # print(status)
            if (time.time() - timeStartTick) > time_out:
                returnStatus = status
                print('wait_command_complete time out, status=', status)
                break

        status = get_odcc_command_status(addr)
    return returnStatus


def odcc_9400_otn_dm(framer, map, dm_subfield, control):
    b.mdio_write(0x9400, framer << 12 | map << 8 | dm_subfield << 4 | control << 2)
    time.sleep(0.1)
    if not b.mdio_write_wait_ready(20):
        print('complete timeout!')
        return "Failed!"
    if wait_odcc_cmd_completed(0x9400) == 'Complete':
        return "Success!"
    else:
        return "Failed!"


def wait_for_pm_interval_complete(pm_interval):
    check_interval = 0.1  # s
    time_passed = 0
    while True:
        if b.mdio_read(0xb023) &0b100:
            break
        if time_passed > 3 * pm_interval:
            raise TimeoutError('No assert of Performance Monitor Interval Complete Latch after 3 PM intervals.')
        else:
            time.sleep(check_interval)
            time_passed += check_interval

if __name__ == '__main__':
    import configparser
    import argparse

    cf = configparser.ConfigParser()
    if os.path.exists("C:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("C:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("D:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("D:/NEO-GUI-Runtime-Win64/A-CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("../Webview/python/settings.ini"):
        cf.read("../Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    else:
        SER_PORT = 'COM3'

    parser = argparse.ArgumentParser(description='')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='None',
                        help='COM Port name of host EVB')
    arguments = parser.parse_args()

    b = Broker()
    if arguments.port != 'None':
        b.port = arguments.port
    else:
        b.port = SER_PORT

    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    abc = ABC(b)
    itla = ITLA(b)
    ltc = LTC(b)
    cdm = CDM(b)
    ddm = DDM(b)
    apc = APC(b)
    log = Log(b)
    flash = Flash(b)
    config = Config(b)
    cfg = Configuration(b)
    nvr = NVR(b)
    # cfg.load()

    unittest.main()
