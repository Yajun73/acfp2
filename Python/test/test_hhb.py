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
import copy
import json
sys.path.append('..')

from chameleon.upgrade import Upgrade
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_file, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.common import dumpDict,dumpHex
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
# from chameleon.config import Config
# from chameleon.configurationOld import ConfigurationOld
from chameleon.configuration import Configuration
# from chameleon.configuration_new import ConfigurationNew
from chameleon.nvr import NVR
from chameleon.imc import IMC
from chameleon.version import Version
from chameleon.canopus_enum import *
# from chameleon.star import FcrDu, AdcDu       
# from pyinst import *
# import pyvisa as visa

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
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 0.01), Broker.WAIT_REGISTER_TIMEOUT)

    def est_FVT0102005(self):
        for cycle in range(10):
            print('cycle=', cycle)
            self.CodeBeforeOneLoop()
            target = random.randint(-20, -8)
            print(target)
            ddm.tx_power_target = target
            b.mdio_write_bit(0xb010, 14, 1) # soft assert lopwr            
            self.assertNotEqual(b.wait_register(0xb016, 0x2, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to lopwr   
            print(ddm.tx_power)         
            self.assertLessEqual(abs(ddm.tx_power - (-40)), 0.3)
            b.mdio_write_bit(0xb010, 14, 0) # soft de-assert lopwr
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            print(ddm.tx_power)
            self.assertLessEqual(abs(ddm.tx_power - target), 0.3)

    def est_FVT0201002(self):
        for cycle in range(1):
            print('cycle=', cycle)
            self.CodeBeforeOneLoop()            
            b.mdio_write(0xb011, 0x4200)
            b.mdio_write(0xb012, 0x4200)
            time.sleep(1)
            for i in range(1000):
                print('Network RX Pre-FEC BER(0x9070)=', b.mdio_read_float(0x9070, Broker.BIG_ENDIAN), 'valid_flag=', b.mdio_read(0x901e) & 1)
                # time.sleep(0.01)


    def est_case_temp(self):
        # b.pin_set('LPW', 1)
        # time.sleep(3)
        print('b016=', hex(b.mdio_read(0xb016)))
        adc = Ain(b, 'CASE_THM_ADC')
        log_file = open(
            "../runtime/est_case_temp_{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write('report_case_temp, aval, status\n')
        for i in range(0, 10):
            log_file.write('{},{},{}\n'.format(
                ddm.case_temp,
                # adc.dval,
                adc.aval,
                b.mdio_read(0xb016)
                # ctypes.c_int16(b.mdio_read(0x907e)).value / 100,
                # ctypes.c_int16(b.mdio_read(0x907f)).value / 100
            ))
            log_file.flush()
            print(ddm.case_temp, adc.aval, hex(b.mdio_read(0xb016)))
            time.sleep(1)

        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)
        for i in range(0, 300):
            log_file.write('{},{},{}\n'.format(
                ddm.case_temp,
                # adc.dval,
                adc.aval,
                b.mdio_read(0xb016)
                # ctypes.c_int16(b.mdio_read(0x907e)).value / 100,
                #ctypes.c_int16(b.mdio_read(0x907f)).value / 100
            ))
            log_file.flush()
            print(ddm.case_temp, adc.aval, hex(b.mdio_read(0xb016)))
            time.sleep(1)
        return

    def est_cdm_drv_gain(self):
        apc.service = 0
        b.mdio_write(0x906a, 0)
        log_file = open(
            "../runtime/gain-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write('tx_power, vcc, case_temp, gain_0, current_pi_0, target_pi_0, gain_1, current_pi_1, target_pi_1, gain_2, current_pi_2, target_pi_2, gain_3, current_pi_3, target_pi_3,pre-fec-ber,post-fec-cwc  \n')
        dsp.TriggerMonitors()
        time.sleep(5)
        dsp.TriggerMonitors()

        for i in range(0, 120):
            ber = dsp.ber()
            gain_0 = cdm.drv.gain_get(0)
            gain_1 = cdm.drv.gain_get(1)
            gain_2 = cdm.drv.gain_get(2)
            gain_3 = cdm.drv.gain_get(3)
            current_pi_0 = cdm.drv.peak_detector(0)
            current_pi_1 = cdm.drv.peak_detector(1)
            current_pi_2 = cdm.drv.peak_detector(2)
            current_pi_3 = cdm.drv.peak_detector(3)
            log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                ddm.tx_power,
                ddm.vcc,
                ddm.case_temp,
                gain_0,
                current_pi_0,
                cfg.config['default_peak_detector_0'],
                gain_1,
                current_pi_1,
                cfg.config['default_peak_detector_1'],
                gain_2,
                current_pi_2,
                cfg.config['default_peak_detector_2'],
                gain_3,
                current_pi_3,
                cfg.config['default_peak_detector_3'],
                ber['pre-fec-ber'],
                ber['post-fec-cwc']
            ))
            log_file.flush()
            print(ddm.tx_power, ddm.vcc, ddm.case_temp, gain_0, current_pi_0,
                  cfg.config['default_peak_detector_0'], ber['pre-fec-ber'], ber['post-fec-cwc'])
            dsp.TriggerMonitors()
            time.sleep(1)
        return

    def est_adjust_gain(self):
        apc.service = 0
        b.mdio_write(0x906a, 0)
        log_file = open(
            "../runtime/adjust-gain-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write('tx_power, vcc, case_temp, gain_0, current_pi_0, target_pi_0, gain_1, current_pi_1, target_pi_1, gain_2, current_pi_2, target_pi_2, gain_3, current_pi_3, target_pi_3,pre-fec-ber,post-fec-cwc, delta_0, gain_delta_0, real_gain0  \n')
        dsp.TriggerMonitors()
        time.sleep(5)
        dsp.TriggerMonitors()
        min_diff = 6

        for i in range(0, 120):
            ber = dsp.ber()
            gain_0 = cdm.drv.gain_get(0)
            gain_1 = cdm.drv.gain_get(1)
            gain_2 = cdm.drv.gain_get(2)
            gain_3 = cdm.drv.gain_get(3)
            current_pi_0 = cdm.drv.peak_detector(0)
            current_pi_1 = cdm.drv.peak_detector(1)
            current_pi_2 = cdm.drv.peak_detector(2)
            current_pi_3 = cdm.drv.peak_detector(3)

            delta_0 = cfg.config['default_peak_detector_0'] - current_pi_0
            delta_1 = cfg.config['default_peak_detector_1'] - current_pi_1
            delta_2 = cfg.config['default_peak_detector_2'] - current_pi_2
            delta_3 = cfg.config['default_peak_detector_3'] - current_pi_3

            if delta_0 > 0:
                k_0 = 30
            else:
                k_0 = 30

            if delta_1 > 0:
                k_1 = 30
            else:
                k_1 = 30

            if delta_2 > 0:
                k_2 = 30
            else:
                k_2 = 30

            if delta_3 > 0:
                k_3 = 30
            else:
                k_3 = 30

            if abs(delta_0) > min_diff:
                gain_delta_0 = int(delta_0 * k_0 / 79)
            else:
                gain_delta_0 = 0

            if abs(delta_1) > min_diff:
                gain_delta_1 = int(delta_1 * k_0 / 79)
            else:
                gain_delta_1 = 0

            if delta_2 > min_diff:
                gain_delta_2 = int(delta_2 * k_0 / 79)
            else:
                gain_delta_2 = 0

            if delta_3 > min_diff:
                gain_delta_3 = int(delta_3 * k_0 / 79)
            else:
                gain_delta_3 = 0

            log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                ddm.tx_power,
                ddm.vcc,
                ddm.case_temp,
                gain_0,
                current_pi_0,
                cfg.config['default_peak_detector_0'],
                gain_1,
                current_pi_1,
                cfg.config['default_peak_detector_1'],
                gain_2,
                current_pi_2,
                cfg.config['default_peak_detector_2'],
                gain_3,
                current_pi_3,
                cfg.config['default_peak_detector_3'],
                ber['pre-fec-ber'],
                ber['post-fec-cwc'],
                delta_0,
                gain_delta_0,
                cfg.config['vGain1Lsb'] + gain_delta_0,
            ))
            log_file.flush()
            print(ddm.tx_power, ddm.vcc, ddm.case_temp, gain_0, current_pi_0,
                  cfg.config['default_peak_detector_0'], ber['pre-fec-ber'], ber['post-fec-cwc'], delta_0, gain_delta_0, cfg.config['vGain1Lsb'] + gain_delta_0)
            dsp.TriggerMonitors()

            cdm.drv.gain_set(0, cfg.config['vGain1Lsb'] + gain_delta_0)
            cdm.drv.gain_set(1, cfg.config['vGain2Lsb'] + gain_delta_1)
            cdm.drv.gain_set(2, cfg.config['vGain3Lsb'] + gain_delta_2)
            cdm.drv.gain_set(3, cfg.config['vGain4Lsb'] + gain_delta_3)

            time.sleep(1)

        return

    def est_set_cd_range(self):
        min_cd = (b.mdio_read(0x9017) << 16) | b.mdio_read(0x9018)
        print(ctypes.c_int32(min_cd).value)
        min = -10000
        b.mdio_write(0x9017, (min >> 16) & 0xffff)
        b.mdio_write(0x9018, min & 0xffff)
        rsp = dsp.get_LineIngressFleCdRange()
        print(rsp)

        max_cd = (b.mdio_read(0x9019) << 16) | b.mdio_read(0x901A)
        print(ctypes.c_int32(max_cd).value)
        max = 13000
        b.mdio_write(0x9019, (max >> 16) & 0xffff)
        b.mdio_write(0x901A, max & 0xffff)
        time.sleep(3)
        rsp = dsp.get_LineIngressFleCdRange()
        print(rsp)
        return

    def est_cdm_drv(self):
        cdm = CDM(b)
        for i in range(0, 100):
            pi = cdm.drv.peak_detector(0)
            print(pi)
            # time.sleep(0.01)
        return

    def est_apc_target_timing(self):
        self.CodeBeforeOneLoop()
        txK = cfg.config['Common']['txK']
        txB = cfg.config['Common']['txB']
        # print(txK, txB)
        txvoa = Aout(b, 'TX_VOA_DAC')
        txpwr_pin = Ain(b, 'MPD_DC_ADC')
        stat = []
        for i in range(0, 50):
            target = random.randint(-20, -8)
            if (target == ddm.tx_power_target):
                continue
            ddm.tx_power_target = target
            epoch = time.time()
            while(True):
                # real_pwr = ddm.tx_power  # too slow
                real_pwr = txK * txpwr_pin.dval + txB
                diff = abs(real_pwr - target)
                print('target={}, voa={:.3f}, real_pwr={:.3f}, diff={:.3f}, time={:.3f}s'.format(
                    target, txvoa.aval, real_pwr, diff, time.time() - epoch))
                if diff <= 0.3:
                    stat.append(time.time() - epoch)
                    break
            time.sleep(0.5)
        if len(stat) != 0:
            print(stat)
            print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(stat), min(stat), sum(stat) / len(stat)))


    def est_apc_ready_timing(self):
        txK = cfg.config['Common']['txK']
        txB = cfg.config['Common']['txB']
        txpwr_pin = Ain(b, 'MPD_DC_ADC')
        print('target=', ddm.tx_power_target)
        while b.mdio_read(0xB016) != 0x20:
            time.sleep(0.01)
        epoch = time.time()
        while(True):
            real = txK * txpwr_pin.dval + txB
            diff = abs(real - ddm.tx_power_target)
            print('real={}, diff={}, time={:.3f}s'.format(
                real, diff, time.time() - epoch))
            if diff <= 0.3:
                break
            pass

    def est_ddm_ready_timing(self):
        check_module_ready()
        while b.mdio_read(0xB016) != 0x20:
            pass
        for i in range(100):
            print(b.mdio_read(0xb500))

    def est_abc_restart_timing(self):
        sum_time = 0
        count = 3
        for i in range(0, count):
            abc.service = 0
            time.sleep(1)
            abc.service = 0x3f
            epoch = time.time()
            while(True):
                stage_all = abc.stage_get_all()
                print('stage_all={:0>8b}\n'.format(stage_all))
                if stage_all == 0x3f:
                    print('abc ready time={:.3f}s \n'.format(
                        time.time() - epoch))
                    sum_time += time.time() - epoch
                    break
        print('count=', count, 'avg_time=', sum_time / count)

    def est_abc_ready_timing(self):
        last_service = 0
        while(True):
            service = abc.service
            if last_service == 0 and service == 0x3f:
                epoch = time.time()
                print('abc start')

            if service == 0x3f:
                stage_all = abc.stage_get_all()
                print('b016={:x}, stage_all={:0>8b}'.format(
                    b.mdio_read(0xb016), stage_all))
                if stage_all == 0x3f:
                    print('abc ready time={:.3f}s \n'.format(
                        time.time() - epoch))
                    break

            print('0x9008={:0>16b}'.format(b.mdio_read(0x9008)))
            time.sleep(1)
            last_service = service

    def est_fsm(self):
        # self.from_lopwr_to_ready()
        b.mdio_write(0xb010, b.mdio_read(0xb010) & (1 << 13))   # assert
        print(b.mdio_read(0xb022), b.mdio_read(0x8077))
        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write(0xb010, b.mdio_read(0xb010) & (1 << 14))  # assert
        print(b.mdio_read(0xb022), b.mdio_read(0x8077))
        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write(0xb010, b.mdio_read(0xb010) & ~(1 << 13))  # deassert
        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write(0xb010, b.mdio_read(0xb010) & ~(1 << 14))  # deassert
        print('b016=', hex(b.mdio_read(0xb016)))
        check_module_ready()

    def est_b410(self):
        for cycle in range(100):
            print('cycle=', cycle)
            b.pin_set('TXD', 0)
            while b.mdio_read(0xb016) != 0x20:
                pass
            target = -900 + -100 * random.randint(0, 7)
            print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value, 'target=', target)
            b.mdio_write(0xb410, target)
            b.pin_set('TXD', 1)
            while b.mdio_read(0xb016) != 0x8:
                pass
            for i in range(10):
                txpower_real = ddm.get_tx_power_adc(cfg.config['Common']['txK'], cfg.config['Common']['txB'])
                rxpower_real = ddm.get_rx_power_adc(cfg.config['Common']['rxK'], cfg.config['Common']['rxB'])
                print('9008.5', b.mdio_read(0x9008) >> 5 & 1, 'txpower_real=', ddm.tx_power, 'txpower_real=', txpower_real, 'rxpower_real=', rxpower_real)
                if txpower_real > -30 or rxpower_real > -30:
                    print('error')
                    sys.exit(0)
                time.sleep(1)

        print("est_switch_wave ok")

    def est_b410_junhua(self):
        for cycle in range(100):
            print('cycle=', cycle)
            self.CodeBeforeOneLoop()
            target = -900 + -100 * random.randint(0, 7)
            print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value, 'target=', target)
            b.mdio_write(0xb410, target)
            b.pin_set('TXD', 1)
            while b.mdio_read(0xb016) != 0x8:
                pass
            for i in range(10):
                txpower_real = ddm.get_tx_power_adc(cfg.config['Common']['txK'], cfg.config['Common']['txB'])
                rxpower_real = ddm.get_rx_power_adc(cfg.config['Common']['rxK'], cfg.config['Common']['rxB'])
                print('9008.5', b.mdio_read(0x9008) >> 5 & 1, 'txpower_real=', ddm.tx_power, 'txpower_real=', txpower_real, 'rxpower_real=', rxpower_real)
                if txpower_real > -30 or rxpower_real > -30:
                    print('error')
                    sys.exit(0)
                time.sleep(1)

    def est_b400(self):
        check_module_ready()
        for i in range(10):
            print(i)
            b.mdio_write(0xb400, 0xa001 + random.randint(600, 700))
            self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 60, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        print("est_switch_wave ok")

    def est_switch_wave(self):
        check_module_ready()
        for i in range(10):
            print(i)
            b.pin_set('TXD', 1)
            time.sleep(1)
            target = -900 + -100 * random.randint(0, 7)
            print('current=', ctypes.c_int16(
                b.mdio_read(0xb410)).value, 'target=', target)
            b.mdio_write(0xb410, target)
            b.mdio_write(0xb400, 0xa001 + random.randint(600, 700))
            b.pin_set('TXD', 0)
            check_module_ready()
            epoch = time.time()
            while ((b.mdio_read(0x9008) >> 3 & 0b111) != 0b111):
                if (time.time() - epoch > 200):
                    break
                print("wait 9008")
                time.sleep(1)
            if (b.mdio_read(0x9008) >> 3 & 0b111) == 0b111:
                print("9008 is OK, elapsed time=", time.time() - epoch)
            else:
                print("9008 timeout...")
                sys.exit(0)

        print("est_switch_wave ok")

    def est_pm_completed_bit(self):
        for i in range(1000):
            if (b.mdio_read(0xb01d) >> 2 & 1) == 0:
                print('equal zero') 

    def est_switch_dsp_mode(self):
        self.caseB()
        pass

    def est_star_constellation(self):
        # constellation image
        obj = FcrDu(ca)
        n_cycles = 1
        filename = 'data-' + str(obj.du_signal_source) + '-cycle-' + str(n_cycles) + '.bin'    
        obj.get_data(n_cycles, filename)  # get data from API and save data to file
        obj.show()
        obj.get_data_from_file(filename) # get data from the file
        obj.show()
        sys.exit(0)

        # eye image
        obj = AdcDu(ca)
        n_cycles = 1
        filename = 'data-' + str(obj.du_signal_source) + '-cycle-' + str(n_cycles) + '.bin'
        obj.get_data(n_cycles, filename)
        obj.show()
        obj.get_data_from_file(filename)
        obj.show()

    def est_export_config(self):
        from chameleon.common import downloadConfigFile
        filename = "../tmp/tmp-{}.xlsx".format(time.strftime("%Y%m%d%H%M%S"))
        cfg.exportAll(filename)

        cfg.loadAll()
        i = 1
        for title in cfg.config:
            for key in cfg.config[title]:
                cfg.config[title][key] = i & 0x7f
                if (key == 'txPowerTargetDefaultVoa'):
                    cfg.config[title][key] = 2.345
                i += 1
        cfg.config['Common']['dsp_mode'] = 2
        cfg.saveAll()

        cfg.exportAll('../tmp/test.xlsx')
        downloadConfigFile(flash, '../tmp/test.xlsx')
        power_cycle(1)

        cfg.loadAll()
        i = 1
        for title in cfg.config:
            print('---' + title + '---')
            for key in cfg.config[title]:
                # print(key, cfg.config[title][key])
                if (key == 'crc32_common' or key == 'crc32_other' or key == 'dsp_mode'):
                    pass
                else:
                    if (key == 'txPowerTargetDefaultVoa'):
                        self.assertEqual(cfg.config[title][key], 2.345)
                    else:
                        self.assertEqual(cfg.config[title][key], i & 0x7f)
                i += 1

        downloadConfigFile(flash, filename)
        power_cycle(1)

        return

    def est_export_config_temp(self):
        filename = "t-{}.xlsx".format(time.strftime("%Y%m%d%H%M%S"))
        cfg.exportAll(filename)
        return

        cfg.loadAll()
        from openpyxl import load_workbook
        from openpyxl import Workbook
        from openpyxl.utils import get_column_letter
        wb = Workbook()
        ws1 = wb.create_sheet("Mysheet")
        ws1['A1'] = 1
        ws1.cell(row=4, column=2, value=10)
        ws1.cell(2, 1, 2)
        ws1.cell(3, 1, 3)
        ws1["A10"] = "=SUM(1, 9)"

        ws2 = wb.create_sheet(title="Pi")
        ws2['F5'] = 3.14

        ws3 = wb.create_sheet(title="Data")
        for row in range(10, 20):
            for col in range(1, 28):
                _ = ws3.cell(column=col, row=row,
                             value="{0}".format(get_column_letter(col)))

        print(ws3['A10'].value)
        wb.save('tt1.xlsx')
        print('ok')

    def caseB(self):
        # cfg.load()
        print(cfg.config['lane0_hi_amplitude'])
        print(cfg.config['lane1_hq_amplitude'])
        print(cfg.config['lane2_vi_amplitude'])
        print(cfg.config['lane3_vq_amplitude'])

        b.pin_set('LPW', 1)
        time.sleep(3)

        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write(0x900b, 0x400)
        b.mdio_write(0x9006, 0x203)
        b.mdio_write(0x9005, 0x6)
        b.mdio_write(0x9000, 0x2)

        b.pin_set('LPW', 0)
        b.pin_set('TXD', 0)
        check_module_ready()

        self.assertEqual(b.mdio_read(0x9006), 0x203)
        self.assertEqual(b.mdio_read(0x9005), 0x6)
        self.assertEqual(b.mdio_read(0x9000), 0x2)

        mode = dsp.get_transceiver_mode()
        print(mode)
        self.assertEqual(mode['signal_type_2'], 2)
        self.assertEqual(mode['signal_type_3'], 2)
        self.assertEqual(mode['signal_type_0'], 0)
        self.assertEqual(mode['signal_type_1'], 0)
        self.assertEqual(mode['line_mapping_2'], 4)
        self.assertEqual(mode['line_mapping_3'], 4)
        self.assertEqual(mode['line_mapping_0'], 0)
        self.assertEqual(mode['line_mapping_1'], 0)
        self.assertEqual(mode['bcd_mode'], 17000)

        map = dsp.get_host_ball_map()
        print(map)
        self.assertEqual(map['hrx_mapping'][2], 2)
        self.assertEqual(map['hrx_mapping'][3], 3)
        self.assertEqual(map['hrx_mapping'][0], 0)
        self.assertEqual(map['hrx_mapping'][1], 1)
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            0), cfg.config['lane0_hi_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            1), cfg.config['lane1_hq_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            2), cfg.config['lane2_vi_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            3), cfg.config['lane3_vq_amplitude'])

        # Change APC
        txPowerTarget = ctypes.c_int16(b.mdio_read(0xB410)).value / 100.0
        print('APC target', txPowerTarget)
        for i in range(0, 10):
            modpower = ctypes.c_int16(b.mdio_read(0xB4A0)).value / 100.0
            print('modpower', modpower)
            time.sleep(1)

        # Change channel
        print('current:', hex(b.mdio_read(0xb400)))
        for i in range(0, 3):
            epoch = time.time()
            b.mdio_write(0xb400, 0xa000 | (random.randint(0, 80) * 12 + 1))
            print('switch to:', hex(b.mdio_read(0xb400)))
            while b.mdio_read(0x9008) & (1 << 3) == 0:
                time.sleep(0.01)
            print('{:3f}'.format(time.time() - epoch))
            print('frequency = {}.{} THZ \n'.format(
                b.mdio_read(0xb450), b.mdio_read(0xb460)))

        # print('dsp_use_channel_1', config.dsp_use_channel_1)
        # print('dsp_use_channel_2', config.dsp_use_channel_2)
        print('dsp_use_channel_1', dsp.get_ch1_id())
        print('dsp_use_channel_2', dsp.get_ch2_id())

        # b011
        b.mdio_write(0xb011, 0x7200)
        print('b011:', hex(b.mdio_read(0xb011)))
        self.assertEqual(b.mdio_read(0xb011), 0x7200)
        # dsp.SetOtuClientTestPatternGeneratorConfig(config.dsp_use_channel_1, 2, 0, 0 ,1)
        # dsp.SetOtuClientTestPatternGeneratorConfig(config.dsp_use_channel_2, 2, 0, 0 ,1)
        # dsp.SetOtuClientTestPatternGeneratorConfig(config.dsp_use_channel_1, 2, 7, 0 ,1)
        # dsp.SetOtuClientTestPatternGeneratorConfig(config.dsp_use_channel_2, 2, 7, 0 ,1)

        # b012
        b.mdio_write(0xb012, 0x7200)
        print('b012:', hex(b.mdio_read(0xb012)))
        self.assertEqual(b.mdio_read(0xb012), 0x7200)
        # dsp.SetOtuClientTestPatternCheckerConfig(config.dsp_use_channel_1, 1, 0, 1)
        # dsp.SetOtuClientTestPatternCheckerConfig(config.dsp_use_channel_2, 1, 0, 1)
        # dsp.SetOtuClientTestPatternCheckerConfig(config.dsp_use_channel_1, 1, 7, 1)
        # dsp.SetOtuClientTestPatternCheckerConfig(config.dsp_use_channel_1, 1, 7, 1)

        time.sleep(1)
        mode = dsp.get_transceiver_mode()
        print(mode)
        self.assertEqual(mode['signal_type_2'], 2)
        self.assertEqual(mode['signal_type_3'], 2)
        self.assertEqual(mode['signal_type_0'], 0)
        self.assertEqual(mode['signal_type_1'], 0)
        self.assertEqual(mode['line_mapping_2'], 4)
        self.assertEqual(mode['line_mapping_3'], 4)
        self.assertEqual(mode['line_mapping_0'], 0)
        self.assertEqual(mode['line_mapping_1'], 0)
        self.assertEqual(mode['bcd_mode'], 17000)

        map = dsp.get_host_ball_map()
        print(map)
        self.assertEqual(map['hrx_mapping'][2], 2)
        self.assertEqual(map['hrx_mapping'][3], 3)
        self.assertEqual(map['hrx_mapping'][0], 0)
        self.assertEqual(map['hrx_mapping'][1], 1)
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            0), cfg.config['lane0_hi_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            1), cfg.config['lane1_hq_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            2), cfg.config['lane2_vi_amplitude'])
        self.assertEqual(dsp.get_LineEgressHighSrLaneAmplitude(
            3), cfg.config['lane3_vq_amplitude'])

    def est_high_power_down_hang(self):
        module_hardware_reset()
        for i in range(100):
            ranval = random.randint(1, 100)
            time.sleep(ranval)
            self.assertEqual((b.mdio_read(0xb016)), 4)
            b.pin_set('LPW', 1)
            time.sleep(1.5)
            self.assertEqual((b.mdio_read(0xb016)), 2)
            time.sleep(1)
            b.pin_set('LPW', 0)
            print("Test time:", i)
        check_module_ready("Hardware_reset")
        # check_dsp_status()

    def est_dsp_crc(self):
        crc_old = CRC32_file(
            '../../Release/flash_image_normal_0_13_2_test.bin')
        crc_new = CRC32_file(
            '../../Release/flash_image_normal_v0_13_2_0_N.bin')
        print('crc_old=', hex(crc_old), 'crc_new=', hex(crc_new))

    def est_hw_interlock(self):
        b.PRG_CNTL3 = 1
        b.PRG_CNTL2 = 0
        b.mdio_write_bit(0xb010, 15, 1)
        b.MOD_LOPWR = 0
        time.sleep(3)
        self.assertEqual(b.mdio_read(0xb016), 0x2)

    def est_b640(self):
        b.mdio_write_bit(0xb642, 13, 1)
        # see data
        # print('cstune=', b.mdio_read(0x90F0))
        # print('rstune=', b.mdio_read(0x90F1))
        # print('vga_gain1=', b.mdio_read(0x90F2))
        # print('vga_gain2=', b.mdio_read(0x90F3))
        # print('term_att=', b.mdio_read(0x90F4))

        # print('pre1=', hex(b.mdio_read(0x90F5) <<
        #                    16 | b.mdio_read(0x90F6)))  # pre1
        # print('cursor=', hex(b.mdio_read(0x90F7) <<
        #                      16 | b.mdio_read(0x90F8)))  # CURSOR
        # print('post1=', hex(b.mdio_read(0x90F9) <<
        #                     16 | b.mdio_read(0x90Fa)))  # CURSOR

        print('cstune=', b.mdio_read(0x90F0))
        print('rstune=', b.mdio_read(0x90F1))
        print('vga_gain1=', b.mdio_read(0x90F2))
        print('vga_gain2=', b.mdio_read(0x90F3))
        print('term_att=', b.mdio_read(0x90F4))

        print('pre1=', hex(b.mdio_read(0x90F5) <<
                           16 | b.mdio_read(0x90F6)))  # pre1
        print('cursor=', hex(b.mdio_read(0x90F7) <<
                             16 | b.mdio_read(0x90F8)))  # CURSOR
        print('post1=', hex(b.mdio_read(0x90F9) <<
                            16 | b.mdio_read(0x90Fa)))  # CURSOR

    def upgrade_fw(self, filename, need_commit = True):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)
        status = upgrade.start()
        self.assertEqual(status, True)   
        print('start Success')
            
        status = upgrade.download(filename)    
        self.assertEqual(status, 'Success!')   
        print('download Success!')
        
        status = upgrade.complete()
        self.assertEqual(status, 'Success!')   
        print('complete Success!')
        
        if need_commit == False:
            return

        current_image = upgrade.ReadCurrentImage()
        if current_image == 'A':
            run_image = 'B'
        else:
            run_image = 'A'
            
        status = upgrade.run_image(run_image)
        self.assertEqual(status, 'Success!')   
        print('run_image Success!', run_image)
        
        status = upgrade.commit(run_image)
        self.assertEqual(status, 'Success!')   
                        
        print('Upgrade done, time: {:.3f} s'.format(time.time() - upgrade_epoch))

    def est_upgrade(self):
        import random
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        check_module_ready()
        filenames = [
            '../../Release/1020e26/MERGE_1020e26_o_dsp.bin',
            '../../Release/1020e20/MERGE_1020e20_o_dsp.bin',
            '../../Release/3020e26/MERGE_3020e26_o_dsp.bin',
            '../../Release/1020e26/MERGE_1020e26_o_dsp.bin',
            # '../../Release/1020e25/MERGE_1020e25_o_dsp.bin',
            # '../../Release/20d33/MERGE_20d33_w_dsp_18_2_0.bin',
            # '../../Release/2fd33/MERGE_2fd33_w_dsp_18_2_0.bin',
            # '../../Release/1020ef0/MERGE_1020ef0_w_dsp_17_4_1.bin',
            #'../../Release/MERGE_DSP_0_14_9_0.bin',
            #'../../Release/1020ef1/MERGE_1020ef1_o_dsp.bin',
            # '../../Release/MERGE-cfg-A1020600033.bin',
        ]
        for i in range(50000000):
            print("i=", i)
            for filename in filenames:
                print(filename)
                
                seconds = random.randint(0, 40)
                print('wait seconds=', seconds)
                if seconds > 20:
                    b.MOD_LOPWR = 1
                    time.sleep(1)
                    b.MOD_LOPWR = 0

                # seconds = random.randint(0, 40)
                # print('wait seconds=', seconds)
                # time.sleep(seconds) 
                self.upgrade_fw(filename, True)
                # self.upgrade_fw(filename, False)
                check_module_ready()
                self.assertNotEqual(b.wait_register(0x9007, 0xff, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
                self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)                
                    
    def est_itla_extern_status(self):
        import itla_x99_decode as x99
        from chameleon.uart import UART
        b.enter_vendor_password()
        b.disable_polling(True)
        time.sleep(3)
        uart = UART(b)
        rsp = uart.trx([0x11, 0x99, 0x00, 0x00], 4)
        print(dumpHex(rsp))
        rsp = uart.trx([0xA1, 0x99, 0x02, 0x09], 4)
        print(dumpHex(rsp))
        rsp = uart.trx([0x31, 0x99, 0xEE, 0x75], 4)
        print(dumpHex(rsp))
        rsp = uart.trx([0x71, 0x99, 0xC3, 0xB2], 4)
        print(dumpHex(rsp))
        rsp = uart.trx([0x40, 0x99, 0x12, 0x34], 2 + 0x50)
        print(dumpHex(rsp))
        print('format=', rsp[0], 'len=', rsp[1])
        print(x99.itla_x99_decode(rsp))
        return

        print('FILTER1_TEMPERATURE_0x0', itla.write(0xf3, 0) & 0xffff)
        print('FILTER2_TEMPERATURE_0x1', itla.write(0xf3, 1) & 0xffff)
        print('SLED_TEMPERATURE_0x2', itla.write(0xf3, 2) & 0xffff)
        print('SI_BLOCK_TEMPERATURE_0x3', itla.write(0xf3, 3) & 0xffff)
        print('PHOTODIODE_CURRENT_0x4', itla.write(0xf3, 4) & 0xffff)
        print('N5VOLT_MONITOR_VOLTAGE_0x5', itla.write(0xf3, 5) & 0xffff)
        print('PCB_TEMPERATURE_0x6', itla.write(0xf3, 6) & 0xffff)
        print('GAIN_MEDIUM_CURRENT_0x10', itla.write(0xf3, 0x10) & 0xffff)

    def est_itla_status(self):
        # psen = DPin(b, 'PS_EN')
        # psen.state = 1
        # time.sleep(1)
        # itla.dis_n = 0
        # time.sleep(1)
        # itla.dis_n = 1
        # itla.write(0x32, 0x08) # enable
        # time.sleep(1)
        # print('device_type=', itla.device_type)
        # print('SN=', itla.SN)
        # print('release=', itla.release)
        b.MOD_LOPWR = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready         
        print('0x20=', hex(itla.read_func(0x20))) # 0x542080b0
        print('0x21=', hex(itla.read_func(0x21))) # 0x142180b5
        print('0x32=', hex(itla.read_func(0x32))) # 0xd4320008
        itla.write(0x20, 0xff) # clear fatal latch
        itla.write(0x21, 0xff) # clear warning latch

    def est_itla_xe(self):
        psen = DPin(b, 'PS_EN')
        psen.state = 1
        time.sleep(1)
        itla.dis_n = 0
        time.sleep(1)
        itla.dis_n = 1
        itla.write(0x32, 0x08) # enable
        time.sleep(1)

        b.enter_vendor_password()
        print('device_type=', itla.device_type)
        print('SN=', itla.SN)
        print('release=', itla.release)
        b.disable_polling(True)
        time.sleep(3)

        # for cmd in [0x0, 0x20, 0x30, 0x65, 0x62, 0x31, 0x32, 0x34, 0x66, 0x62, 0x35, 0x36, 0x67, 0x40, 0x41, 0x68, 0x42, 0x43, 0x57, 0xb, 0x58, 0x61, 0x4f]:         
        #     print(hex(cmd), hex(itla.read(cmd)))
        #     time.sleep(1)
        # sys.exit(0)

        for cmd in range(0, 0x80):         
            if cmd == 0xc:
                continue
            if cmd in range(0x16, 0x20):
                continue
            if cmd in range(0x2b, 0x30):
                continue
            if cmd in range(0x37, 0x40):
                continue
            if cmd in range(0x44, 0x4f):
                continue
            if cmd in range(0x6c, 0x80):
                continue
            result = itla.read(cmd)
            print(hex(cmd), hex(result))
            if result == 0xdead:
                print('reason=', hex(itla.read(0x0)))
            time.sleep(1)
        # psen.state = 0

    def guangpeng_upgrade_fw(self, filename, need_commit = True):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)

        b.mdio_write_nowait(0xb04d, 0x5000)             
        time.sleep(1)

        b.mdio_write_nowait(0xb04d, 0x0000)     
        time.sleep(1)        

        b.mdio_write_nowait(0xb04d, 0x1000)     # start
        time.sleep(15)        

        # elapse = b.wait_register_bits(0xb051, 15, 14, Upgrade.UPGRADE_COMMAND_STATUS_COMPLETED, 120, 1) 
        # if elapse == Broker.WAIT_REGISTER_TIMEOUT:
        #     print('start err')
        #     sys.exit(0)

        status = upgrade.download(filename)    
        self.assertEqual(status, 'Success!')   
        print('download Success!')
        
        val = b.mdio_read(0xb04d)
        b.mdio_write_nowait(0xb04d, 0x2000 | (val & 0xFFF))     # compelete
        time.sleep(15)
        elapse = b.wait_register_bits(0xb051, 15, 14, Upgrade.UPGRADE_COMMAND_STATUS_COMPLETED, 120, 1) 
        if elapse == Broker.WAIT_REGISTER_TIMEOUT:
            print('compelete err')
            # sys.exit(0)
        else:
            print('compelete Success!')

        if (b.mdio_read(0xB051) >> 12) & 1: 
            print("RUN A\n")
            val = b.mdio_read(0xb04d)
            b.mdio_write_nowait(0xb04d, 0x3000 | (val & 0xFFF))     # run A
            commitstate = 1
        else:
            print("RUN B\n")
            val = b.mdio_read(0xb04d)
            b.mdio_write_nowait(0xb04d, 0x4000 | (val & 0xFFF))     # run B
            commitstate = 2
        time.sleep(30)

        # for timesleep in range(300):
        #     data_b016 = b.mdio_read(0xb016)
        #     print("Value of B016:%x\n", data_b016);
        #     if (((data_b016) == 0x2)):
        #         if (commitstate == 1):
        #             print("commit A\n");
        #             val = b.mdio_read(0xb04d)
        #             b.mdio_write_nowait(0xb04d, 0x8000 | (val & 0xFFF))  # commit A
        #             return 0
        #         else:
        #             print("commit B\n");
        #             val = b.mdio_read(0xb04d)
        #             b.mdio_write_nowait(0xb04d, 0x9000 | (val & 0xFFF)) # commit B
        #             return 0
                        
        #     time.sleep(5)                        
        # print('Upgrade done, time: {:.3f} s'.format(time.time() - upgrade_epoch))

    def est_guangpeng_upgrade(self):
        # b.MOD_LOPWR = 0
        # b.TX_DIS = 0
        # check_module_ready()
        filenames = [
            # '../../Release/20d45-normal/MERGE_20d45_o_dsp.bin',
            '../../Release/1020d2c/MERGE_1020d2c_o_dsp.bin',
        ]
        for i in range(1):
            print("i=", i)
            for filename in filenames:
                print(filename)
                self.guangpeng_upgrade_fw(filename, True)
                # self.upgrade_fw(filename, False)

    def est_upgrade_cfg(self):
        flash.erase_cfg_sheets()
        # filename = '../../Release/MERGE-cfg-A1020600033.bin'
        filename = '../../Release/MERGE-8modes-cfg-A1020600033.bin'
        with open(filename, 'rb') as f:
            data = f.read()
            self.upgrade_fw(filename, False)
            cfg_info = data[256 : 2 * 256]
            cfg_data = data[2 * 256:]
            # dumpHex(cfg_info)
            sheets_count = struct.unpack('<H', cfg_info[6:8])[0]
            sum_block = 0
            for i in range(sheets_count):
                base_addr = 8 + i * 8
                flash_start_addr = struct.unpack('<I', cfg_info[base_addr : base_addr + 4])[0]
                len = struct.unpack('<H', cfg_info[base_addr + 4 : base_addr + 6])[0]
                crc16 = struct.unpack('<H', cfg_info[base_addr + 6 : base_addr + 8])[0]
                print(hex(flash_start_addr), len, hex(crc16))
                
                if len % 256:
                    print('invalid len', len)
                    sys.exit(0)

                blocks = len // 256
                for j in range(blocks):
                    str_in_file = data[(2 + sum_block + j) * 256 : (2 + sum_block + j + 1) * 256]
                    str_in_flash = flash.rb(flash_start_addr + j * 256, 256)
                    print('from file', 2 + sum_block + j, 'from flash=', hex(flash_start_addr + j * 256))
                    if str_in_file != str_in_flash:
                        print('mismatch!')
                        dumpHex(str_in_file)
                        dumpHex(str_in_flash)
                        sys.exit(0)
                    else:
                        print('match!', 2 + sum_block + j)
                        dumpHex(str_in_file)
                        dumpHex(str_in_flash)

                sum_block = sum_block + blocks
        print('test OK')
                
    def est_itla_fine_tune(self):
        self.assertEqual(b.mdio_read(0xb430), 0)      
        self.assertEqual(b.mdio_read(0xB00D), 0)
        print('frequency=', ddm.itla_frequency_mhz)

        b.mdio_write(0xb430, 1000)
        b.wait_register_bit(0xb050, 15, 1, 60, 0)    
        self.assertEqual(b.mdio_read(0xb430), 1000)
        self.assertEqual(b.mdio_read(0xB00D), 0)
        print('frequency=', ddm.itla_frequency_mhz)

        b.mdio_write(0xb430, 5000)
        b.wait_register_bit(0xb050, 15, 1, 60, 0)    
        self.assertEqual(b.mdio_read(0xb430), 5000)
        self.assertEqual(b.mdio_read(0xB00D), 0)
        print('frequency=', ddm.itla_frequency_mhz)

        b.mdio_write(0xb430, 6000)
        b.wait_register_bit(0xb050, 15, 1, 60, 0)    
        self.assertNotEqual(b.mdio_read(0xb430), 6000)
        self.assertEqual(b.mdio_read(0xB00D), 6000)
        print('frequency=', ddm.itla_frequency_mhz)

        b.mdio_write(0xb430, 8000)
        b.wait_register_bit(0xb050, 15, 1, 60, 0)    
        self.assertNotEqual(b.mdio_read(0xb430), 8000)
        self.assertEqual(b.mdio_read(0xB00D), 8000)
        print('frequency=', ddm.itla_frequency_mhz)

    def upgrade_activate(self):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)
        current_image = upgrade.ReadCurrentImage()
        if current_image == 'A':
            run_image = 'B'
        else:
            run_image = 'A'
            
        status = upgrade.run_image(run_image)
        self.assertEqual(status, 'Success!')   
        print('run_image Success!', run_image)
        
        import random
        seconds = random.randint(0, 10)
        print('seconds=', seconds)
        time.sleep(seconds) 

        status = upgrade.commit(run_image)
        self.assertEqual(status, 'Success!')   
                        
        print('Upgrade done, time: {:.3f} s'.format(time.time() - upgrade_epoch))

    def est_upgrade_activate(self):
        check_module_ready()
        for i in range(0, 1000000):
            print("i=", i)
            self.upgrade_activate()
            check_module_ready()

    def est_event_log(self):
        for i in range(200):
            b.pin_set('MRST', 0)
            time.sleep(1)
            b.pin_set('MRST',1)

            check_module_ready()
            time.sleep(2)
            b.mdio_write(0xb000, 0x8765)
            b.mdio_write(0xb001, 0x4321)
            b.mdio_write_bit(0x900a,3,1)
            time.sleep(10)

    def est_move_nvr_common_sheet(self):
        data = []
        for i in range(0x200):
            data.append(b.mdio_read(0x8000 + i))            
        upgrade = Upgrade(b)
        upgrade.activate()
        for i in range(0x200):
            self.assertEqual(b.mdio_read(0x8000 + i), data[i])        

    def est_copy_image(self):
        data = []
        for i in range(0x200):
            data.append(b.mdio_read(0x8000 + i))
        v8044 = b.mdio_read(0x8044)
        v8045 = b.mdio_read(0x8045)
        nvr12 = flash.read(0x307000, 0x100)
        nvr34 = flash.read(0x307100, 0x100)

        upgrade = Upgrade(b)
        upgrade.copy()
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1

        for i in range(0x200):
            self.assertEqual(b.mdio_read(0x8000 + i), data[i])
        self.assertEqual(b.mdio_read(0x8044), v8044)
        self.assertEqual(b.mdio_read(0x8045), v8045)
        self.assertEqual(nvr12, flash.read(0x307000, 0x100))
        self.assertEqual(nvr34, flash.read(0x307100, 0x100))

    def est_try_run_die(self):
        ver = Version(b)            
        for cycle in range(100):
            print('cycle=', cycle)
            print(ver)
            upgrade = Upgrade(b)
            current_image = upgrade.ReadCurrentImage()
            if current_image == 'A':
                image = 'B'
            else:
                image = 'A'

            print('try run:', image)
            images = {'A':3, 'B':4}        
            b.mdio_write_bits(0xB04D, 0b1111 << 12, images[image] << 12)            
            time.sleep(5)    
            for _ in range(5):
                print('b051.15-14=', b.mdio_read(0xb051) >> 14, 'b050=', b.mdio_read(0xb050) >> 15 & 1, 'b016', hex(b.mdio_read(0xb016)), '905a=', hex(b.mdio_read(0x905a)))
                self.assertEqual(b.mdio_read(0xb050) >> 15 & 1, 1)
                time.sleep(0.5)

    def est_junhuax(self):
        current_image = b.mdio_read(0xb04d) >> 12 & 1
        try_image = 4 if current_image == 0 else 3  # if runing is A then try B
        if try_image == 4:
            print('Try B')
        else:
            print('Try A')
        b.mdio_write_bits(0xB04D, 0b1111 << 12, try_image << 12) 
        for _ in range(30):
            print('0xb050.15=', b.mdio_read(0xb050) >> 15 & 1, 'b016=', hex(b.mdio_read(0xb016)))

        commit_image = 9 if current_image == 0 else 8  # if runing is A then commit B
        if commit_image == 9:
            print('Commit B')
        else:
            print('Commit A')
        b.mdio_write_bits(0xB04D, 0b1111 << 12, commit_image << 12)
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1
        print('0xb016=', hex(b.mdio_read(0xb016)))
        
    def est_itla_change_channel(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready 
        for i in range(10):            
            # apc.service = 0
            # tx_voa = Aout(b, 'TX_VOA_DAC')
            # tx_voa.aval(7)
            itla_dis = DPin(b, 'ITLA_OIF_DIS_N')
            itla_dis.state = 0
            channel = 0x300 if i % 2 == 0 else 2
            print('ch', channel)
            itla.write(ITLA.CMD_CHANNEL, channel)
            itla_dis.state = 1
            itla.write(ITLA.CMD_RESET_ENABLE, 8)
            regv = itla.read(ITLA.CMD_WIP) & 0xffff
            start = time.time()
            while (0x10 != regv and 0x00 != regv):
                regv = itla.read(ITLA.CMD_WIP) & 0xffff
            print('elapse time', time.time() - start)

    def est_switch_image_wave_old(self):
        # b.MOD_LOPWR = 1
        # time.sleep(1)
        # b.enter_vendor_password()
        # b.mdio_write_bit(0x9063, 0, 1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        # channels = [0xA003, 0xA006, 0xA000 + itla.channels_count]
        for cycle in range(10000):
            print('cycle=', cycle)
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready

            current_image = b.mdio_read(0xb04d) >> 12 & 1
            try_image = 4 if current_image == 0 else 3  # if runing is A then try B
            if try_image == 4:
                print('Try B')
            else:
                print('Try A')
            b.mdio_write_bits(0xB04D, 0b1111 << 12, try_image << 12) 
            self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1

            commit_image = 9 if current_image == 0 else 8  # if runing is A then commit B
            if commit_image == 9:
                print('Commit B')
            else:
                print('Commit A')            
            b.mdio_write_bits(0xB04D, 0b1111 << 12, commit_image << 12)
            self.assertNotEqual(b.mdio_read(0xb050), 0xffff) 
            self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1
            # self.assertNotEqual(b.wait_register(0xB050, 0x8000, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1    
            self.assertEqual(b.mdio_read(0xb051) >> 14, 1) 
            print('0xb016=', hex(b.mdio_read(0xb016)))

            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready 
            print('0xb016=', hex(b.mdio_read(0xb016)))

            max_channel = itla.channels_count
            if cycle % 2 == 0:                
                channel = 0xA000 + random.randint(max_channel - 50, max_channel)     
            else:
                channel = 0xA000 + random.randint(1, 50)     
            b.mdio_write(0xb400, channel)
            print('set channel=', hex(channel))
            # self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 45, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1
            self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 45, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait 9008
            self.assertNotEqual(b.mdio_read(0xb00c), 0xb400)
            self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked

    def func_switch_waves(self, cycles):
        result = []
        max_channel = itla.channels_count
        for cycle in range(cycles):
            print('cycle=', cycle)
            if cycle % 2 == 0:                
                channel = 0xA000 + random.randint(max_channel - 20, max_channel)     
            else:
                channel = 0xA000 + random.randint(1, 20)  
            b.mdio_write(0xb400, channel)
            print('set channel=', hex(channel))     
            time.sleep(1)       
            elapsed_time = b.wait_register_bits(0x9008, 5, 3, 0b111, 45, 1)
            self.assertNotEqual(elapsed_time, Broker.WAIT_REGISTER_TIMEOUT) # wait 9008
            self.assertNotEqual(b.mdio_read(0xb00c), 0xb400)
            # self.assertNotEqual(b.wait_register(0x9007, 0xff, 60, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
            result.append(elapsed_time)
        print(result, max(result), min(result), sum(result) / len(result))            

    def est_3884_hang(self):
        for n in range(30000000):
            print('n=', n)
            # b.mdio_write_bit(0xb010, 8, 1) 
            power_cycle(1)
            time.sleep(1)          
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 10, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait 9008
            self.assertNotEqual(b.wait_register(0x9007, 0xff, 80, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            # self.func_switch_waves(10)

    def est_3884_hang_half(self):
        for n in range(30000000):
            print('n=', n)
            # b.mdio_write_bit(0xb010, 8, 1) 
            power_cycle(1)
            time.sleep(1)          
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            # self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            # self.assertNotEqual(b.wait_register(0x927f, 185, 30, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            # self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 10, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait 9008
            # self.func_switch_waves(10)

            i = 0
            while b.mdio_read(0x927f) != 185:
                print(i, '...')
                i = i + 1
                print('position=', b.mdio_read(0x927f))
                # print('0xBD44=', hex(b.mdio_read(0xBD44)))
                # print('0xBD45=', hex(b.mdio_read(0xBD45)))
                print('0xBD46=', hex(b.mdio_read(0xBD46)))
                print('0xBD47=', hex(b.mdio_read(0xBD47)))
                print('0xBD48=', hex(b.mdio_read(0xBD48)))
                print('0xBD49=', hex(b.mdio_read(0xBD49)))
                print('0xBD4A=', hex(b.mdio_read(0xBD4A))) # 3884 write_byte
                print('0xBD4B=', hex(b.mdio_read(0xBD4B))) # 3883 write_word
                if b.mdio_read(0xBD49) == 0xDEAD or b.mdio_read(0xBD4A) == 0xDEAD or b.mdio_read(0xBD4B) == 0xDEAD:
                    print('error!')
                    sys.exit(0)
                time.sleep(1)

    def est_glb_alarm_n(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        disable_all_enable_registers()
        b.mdio_write(0xb029, 0x8000) # set bit15 = 1
        read_clear_all_latch_registers()
        b.MOD_LOPWR = 1

    def est_odcc_ber_alarm(self):
        ber_thd_alrm = DPin(b, 'BER_THD_ALRM')
        b.MOD_RSTn = 0 
        time.sleep(1)
        b.MOD_RSTn = 1
        for i in range(180):
            print([i, b.h(0xb016), ber_thd_alrm.state]) # b.pin_get('TRACE_BER_OUT')
            time.sleep(1)

    def est_switch_image_wave(self):
        # b.MOD_LOPWR = 1
        # time.sleep(1)
        # b.enter_vendor_password()
        # b.mdio_write_bit(0x9063, 0, 1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        result = []
        max_channel = itla.channels_count
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        b.mdio_write(0x9f02, 0x70E0)
        b.mdio_write(0xB011,0)
        b.mdio_write(0xB012, 0x7000)        
        b.mdio_write(0xB00B, 0x50)

        for cycle in range(8000):
            print('cycle=', cycle)

            # current_image = b.mdio_read(0xb04d) >> 12 & 1
            # try_image = 4 if current_image == 0 else 3  # if runing is A then try B
            # if try_image == 4:
            #     print('Try B')
            # else:
            #     print('Try A')
            # b.mdio_write_bits(0xB04D, 0b1111 << 12, try_image << 12) 
            # self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1

            # commit_image = 9 if current_image == 0 else 8  # if runing is A then commit B
            # if commit_image == 9:
            #     print('Commit B')
            # else:
            #     print('Commit A')            
            # b.mdio_write_bits(0xB04D, 0b1111 << 12, commit_image << 12)
            # self.assertNotEqual(b.mdio_read(0xb050), 0xffff) 
            # self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1
            # # self.assertNotEqual(b.wait_register(0xB050, 0x8000, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1    
            # self.assertEqual(b.mdio_read(0xb051) >> 14, 1) 
            # print('0xb016=', hex(b.mdio_read(0xb016)))

            # self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready 
            if cycle % 2 == 0:                
                channel = 0xA000 + random.randint(max_channel - 20, max_channel)     
            else:
                channel = 0xA000 + random.randint(1, 20)  

            # if cycle % 2 == 0:
            #     channel= random.randint(40961, 40981)
            # else:
            #     channel= random.randint(41900, 41921)

            b.mdio_write(0xb400, channel)
            print('set channel=', hex(channel))     
            time.sleep(1)       
            # self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 45, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait b050.15 = 1
            # self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 45, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait 9008            
            # elapsed_time = b.wait_register_bits(0x9008, 5, 3, 0b111, 45, 1)
            elapsed_time = b.wait_register_bits(0x9008, 5, 3, 0b111, 90, 1)
            if elapsed_time == Broker.WAIT_REGISTER_TIMEOUT:
                print('abc timeout...')
                sss = time.time()
                while dsp.get_ism_status() != 0xff:
                    time.sleep(1)
                print('dsp ready time=', time.time() - sss)
            # self.assertNotEqual(elapsed_time, Broker.WAIT_REGISTER_TIMEOUT) # wait 9008
            self.assertNotEqual(b.mdio_read(0xb00c), 0xb400)
            # self.assertNotEqual(b.wait_register(0x9007, 0xff, 60, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
            result.append(elapsed_time)
        print(result, max(result), min(result), sum(result) / len(result))            

    def est_0x9445_lldp(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready        
        b.mdio_write_bitx(0x9445, 15, 12, 0) # 0: frame A, bit2-0, channel(0-3 or 4)
        b.mdio_write_bitx(0x9445, 11, 8, 1) # 1:ingress
        print('old=', ca.GetEthernetPacketTrapConfig(0, 1))

        b.mdio_write_uint48(0xAC02 + 2, 0x010203040506, 1) # source
        b.mdio_write_uint48(0xAC02 + 5, 0x060504030201, 1) # destination
        b.mdio_write(0xAC02 + 8, 0x1) # type
        b.mdio_write_bitx(0x9445, 7, 4, 1) # trigger to set
        time.sleep(1)        
        rsp = ca.GetEthernetPacketTrapConfig(0, 1)
        self.assertEqual(rsp['mac_source_address'], 0x010203040506)
        self.assertEqual(rsp['mac_destination_address'], 0x060504030201)
        self.assertEqual(rsp['mac_ethertype'], 0x1)

        for i in range(0x80):
            b.mdio_write(0xAC00 + i, 0)            
        b.mdio_write_bitx(0x9445, 7, 4, 2) # trigger to get                
        time.sleep(1)
        self.assertEqual(b.mdio_read_uint48(0xAC02 + 2, 1), 0x010203040506)         
        self.assertEqual(b.mdio_read_uint48(0xAC02 + 5, 1), 0x060504030201)         

        while True:
            b.mdio_write_bitx(0x9445, 7, 4, 3) # trigger to read                
            time.sleep(1)
            b.mdio_hex(0xAC02, 9) # frame_size and remaining_bytes
            b.mdio_hex(0xAC0B, 0x80)
            frame_size = b.mdio_read(0xAC02)
            remaining_bytes = b.mdio_read(0xAC03)
            print('frame_size', frame_size, 'remaining_bytes', remaining_bytes)
            if remaining_bytes == 0:
                break

        return        
    
    def est_set_pid_gid(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready

        for cycle in range(10):
            print('cycle=', cycle)
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['signal_type'][0], 2)
            self.assertEqual(stm['signal_type'][2], 2)
            self.assertEqual(stm['line_mapping'][0], 4)
            self.assertEqual(stm['line_mapping'][2], 4)
            for ch in [0, 2]:
                rsp = ca.GetFlexOOhpSinkFieldsAccepted(ch)
                print('ch=', ch, rsp)
                b.mdio_write_bitx(0x9075, 2, 0, 1 << 2 | ch)
                time.sleep(1)
                pid = b.mdio_read(0x9075) >> 8            
                gid = (b.mdio_read(0x9075) >> 4 & 0xf) << 16 | b.mdio_read(0x9076)
                avail = b.mdio_read(0x9077)
                # self.assertEqual(rsp['pid_accepted'], pid)
                # self.assertEqual(rsp['gid_accepted'], gid)
                # self.assertEqual(rsp['avail_accepted'], avail)
                # for lane in range(8):
                #     self.assertEqual(rsp['phy_map_accepted'][lane], b.mdio_read_uint32(0x90D0 + lane * 2, 1))
                
                print('begin set...')
                new_pid = random.randint(1, 10)            
                new_gid = random.randint(1, 10)  
                new_avail = random.randint(1, 10)  
                print('pid_gid_avail=', new_pid, new_gid, new_avail)
                for lane in range(8):
                    b.mdio_write_uint32(0x90D0 + lane * 2, random.randint(1, 100), 1)
                    print('ip', 'lane=', lane, b.mdio_read_uint32(0x90D0 + lane * 2, 1))
                b.mdio_write(0x9077, new_avail)
                b.mdio_write(0x9076, new_gid & 0xffff)
                b.mdio_write(0x9075, (new_pid << 8) | ((new_gid >> 16) << 4) | 1 << 3 | ch)

                time.sleep(1)
                rsp = ca.GetFlexOOhpSinkFieldsExpected(ch)
                print('expected=', rsp)
                self.assertEqual(rsp['pid_expected'], new_pid)
                self.assertEqual(rsp['gid_expected'], new_gid)
                for lane in range(8):
                    self.assertEqual(rsp['phy_map_expected'][lane], b.mdio_read_uint32(0x90D0 + lane * 2, 1))


    def est_common_api_bd00(self): 
        check_module_ready()
        b.mdio_write_bit(0x902f, 1, 1) # bit 1, clear old data

        dsp_addr = 0x8b000130
        # dsp_addr = 0x10241464
        info = ca.ReadRegister(dsp_addr)
        print(info)
        b.mdio_write_uint32(0xbd00, dsp_addr, 1)
        b.mdio_write_bit(0x902f, 2, 1) # bit 2
        self.assertEqual(b.mdio_read_uint32(0xbd02, 1), info['value'])

        b.mdio_write_uint32(0xbd00, dsp_addr, 1)
        b.mdio_write_uint32(0xbd02, info['value'] + 1, 1)
        b.mdio_write_bit(0x902f, 3, 1)
        info = ca.ReadRegister(dsp_addr)
        print(info)
        self.assertEqual(b.mdio_read_uint32(0xbd02, 1), info['value'])

    def est_upgrade_with_msa(self): 
        print('send start command...')
        while (b.mdio_read(0xb050) >> 15 & 1) != 1:
            pass
        b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 1 << 12) # exec send command
        while True:
            status = b.mdio_read(0xb051) >> 14
            if status == 0b01: # success
                break
            if status == 0b11: 
                print('exec start failed')
                sys.exit(0)
        print('start Success!')

        while (b.mdio_read(0xb050) >> 15 & 1) != 1:
            pass

        with open('../../Release/20d34/MERGE_20d34_o_dsp.bin', 'rb') as f:
            file_data = f.read()
            block_size = len(file_data) // 256
            block_index = 0
            retry_count = 0
            while True:
                print('block_index=', hex(block_index))
                while b.mdio_read(0xb04c) >> 15 == 1:
                    pass
                data = file_data[block_index * 256 : (block_index + 1) * 256]
                # for i in range(0, 128):  
                #     b.mdio_write_nowait(0xbc01 + i, (data[2*i] << 8) | data[2*i + 1]) 
                b.mdio_sw(0xbc01, data)

                crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, data, len(data))    
                b.mdio_write_nowait(0xbc01 + 128, crc32 >> 16)                    
                b.mdio_write_nowait(0xbc01 + 128 + 1, crc32 & 0xffff) 
                b.mdio_write_nowait(0xbc00, 128)   

                while (b.mdio_read(0xb050) >> 15 & 1) != 1:
                    pass
                b.mdio_write_nowait(0xb04c, b.mdio_read(0xb04c) | (1 << 15)) 

                while b.mdio_read(0xb04c) >> 15 == 1:
                    pass
             
                if (b.mdio_read(0xb051) >> 14) == 0b11: # if has error
                    if (b.mdio_read(0xb051) & 0x7f) == 1:   # crc error                
                        print('CRC error, retry...')
                        retry_count += 1
                        if retry_count > 3:
                            print('Abort for CRC error!')
                            while (b.mdio_read(0xb050) >> 15 & 1) != 1:
                                pass
                            b.mdio_write_nowait(0xb04D, (b.mdio_read(0xb04D) & ~(0b1111 << 12)) | 5 << 12 ) # send abort command
                            sys.exit(0)
                        time.sleep(0.01)
                        continue
                    if (b.mdio_read(0xb051) & 0x7f) == 4:  # bad image error                      
                        print('bad image error!')
                    else:
                        print('other error!')                        
                    sys.exit(0)

                need_retry = False
                while True:
                    status = b.mdio_read(0xb051) >> 14
                    if status == 0b01: # success
                        break
                    if status == 0b11: # if error then check reason
                        reason = b.mdio_read(0xb051) & 0x7f
                        if reason == 1:   # crc error                
                            print('CRC error, retry...')
                            retry_count += 1
                            if retry_count > 3:
                                print('Abort for CRC error!')
                                while (b.mdio_read(0xb050) >> 15 & 1) != 1:
                                    pass
                                b.mdio_write_nowait(0xb04D, (b.mdio_read(0xb04D) & ~(0b1111 << 12)) | 5 << 12 ) # send abort command
                                sys.exit(0)
                            time.sleep(0.01)
                            need_retry = True
                        if reason == 4:  # bad image error                      
                            print('bad image error!')
                        else:
                            print('other error!')                        
                        sys.exit(0)

                if need_retry:
                    continue

                retry_count = 0
                block_index += 1
                if block_index == block_size:
                    break

        print('send complete command...')
        while (b.mdio_read(0xb050) >> 15 & 1) != 1:
            pass
        b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 2 << 12) # exec complete command 
        # while b.mdio_read(0xb051) >> 14 == 0b10: # loop if the status is in progress
        #     pass        
        # if (b.mdio_read(0xb051) >> 14) != 0b01:
        #     print('complete command failed')
        #     sys.exit(0)
        while True:
            status = b.mdio_read(0xb051) >> 14
            if status == 0b01: # success
                break
            if status == 0b11: 
                print('exec complete failed')
                sys.exit(0)
        print('complete Success!')

        print('send try run command...')
        while (b.mdio_read(0xb050) >> 15 & 1) != 1:
            pass
        if (b.mdio_read(0xb051) >> 12 & 1) == 0: # running is A
            running = 0
            print('try B')
            b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 4 << 12) # try run B
        else:
            running = 1
            print('try A')
            b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 3 << 12) # try run A

        time.sleep(30)    
        
        # double check 0xb050.15, 0xb051.15-14
        while True:
            status = b.mdio_read(0xb051) >> 14
            if status == 0b00: # idle
                break
            if status == 0b01: # success
                break
            if status == 0b11: 
                print('exec try run failed')
                sys.exit(0)

        if (b.mdio_read(0xb050) >> 15 & 1) != 1:
            print('try run command failed for 0xb050.15')
            sys.exit(0)
        print('try run Success!')

        print('send commit command...')
        while (b.mdio_read(0xb050) >> 15 & 1) != 1:
            pass
        if running == 0: # running is A
            print('commit B')
            b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 9 << 12) # commit B
        else:
            print('commit A')
            b.mdio_write_nowait(0xB04D, (b.mdio_read(0xB04D) & ~(0b1111 << 12)) | 8 << 12) # commit A

        while True:
            status = b.mdio_read(0xb051) >> 14
            if status == 0b01: # success
                break
            if status == 0b11: 
                print('exec commit failed')
                sys.exit(0)
        print('commit Success!')

    def est_900a(self):
        b.mdio_write(0xb000, 0x8765)
        b.mdio_write(0xb001, 0x4321)
        b.mdio_write_bit(0x900A, 3, 1) # fault   
        time.sleep(1)
        self.assertEqual(b.mdio_read(0xb016), 0x40)

    def est_switch_dsp_mode1(self):
        b.MOD_LOPWR = 1
        time.sleep(1) 
        # switch 100G-QPSK       
        # b.mdio_write(0x900b, 0x52d)
        # b.mdio_write(0x9015, 22 << 10 | 22100 // 100)  
        # b.mdio_write(0x9006, 0x0203)
        # b.mdio_write(0x9005, 0x1)
        # b.mdio_write(0x9000, 0x2)
        b.mdio_write(0x900b, 0x32d)
        b.mdio_write(0x9014, 0x514)
        b.mdio_write(0x9015, 0x168) # 36000 // 100       
        b.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual 0
        b.mdio_write(0x9021, 0x0) # Frame B -> dual 1
        b.mdio_write(0x9022, 0xA00) # 0xA42, Frame C -> 2
        b.mdio_write(0x9023, 0xF00) # Frame C -> dual 3

        check_module_ready()
        self.assertEqual(b.mdio_read(0x900b), 0x32e)
        self.assertEqual(b.mdio_read(0x9015), 36000 // 100)
        # self.assertEqual(b.mdio_read(0x9006), 0x02)
        # self.assertEqual(b.mdio_read(0x9005), 0x1)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['line_modulation'], 4) # 16QAM
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['bcd_mode'], 36000)
        self.assertEqual(stm['signal_type'][0], 2)
        self.assertEqual(stm['signal_type'][2], 0)
        b.MOD_LOPWR = 1
        self.assertEqual(b.mdio_read(0x900b), 0x32e)
        self.assertEqual(b.mdio_read(0x9015), 36000 // 100)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        print('switch to 200G-16QAM OK')       

        b.MOD_LOPWR = 1
        time.sleep(1) 
        # switch 200G-16QAM       
        b.mdio_write(0x900b, 0x52d)
        b.mdio_write(0x9015, 22 << 10 | 22100 // 100)  
        b.mdio_write(0x9006, 0x0203)
        b.mdio_write(0x9005, 0x1)
        b.mdio_write(0x9000, 0x2)
        check_module_ready()
        self.assertEqual(b.mdio_read(0x900b), 0x52d)
        self.assertEqual(b.mdio_read(0x9015), 22 << 10 | 22100 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x0203)
        self.assertEqual(b.mdio_read(0x9005), 0x1)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['line_modulation'], 8) # 16QAM
        self.assertEqual(stm['line_shaping'], 22)
        self.assertEqual(stm['bcd_mode'], 22100)
        self.assertEqual(stm['signal_type'][2], 2)
        self.assertEqual(stm['signal_type'][3], 2)
        b.MOD_LOPWR = 1
        self.assertNotEqual(b.wait_register(0xb016, 0x2, 180, 0.01), False)
        self.assertEqual(b.mdio_read(0x900b), 0x52d)
        self.assertEqual(b.mdio_read(0x9015), 22 << 10 | 22100 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x0203)
        self.assertEqual(b.mdio_read(0x9005), 0x1)
        self.assertEqual(b.mdio_read(0x9000), 0x2)
        print('switch to 200G-16QAM OK')       

        # switch 200G-QPSK
        b.mdio_write(0x900b, 0x42d)
        b.mdio_write(0x9015, 0 << 10 | 17000 // 100)  
        b.mdio_write(0x9006, 0x02)
        b.mdio_write(0x9005, 0x2)
        b.mdio_write(0x9000, 0x1)
        check_module_ready()
        self.assertEqual(b.mdio_read(0x900b), 0x42d)
        self.assertEqual(b.mdio_read(0x9015), 0 << 10 | 17000 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x02)
        self.assertEqual(b.mdio_read(0x9005), 0x2)
        self.assertEqual(b.mdio_read(0x9000), 0x1)
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['line_modulation'], 4) # QPSK
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['bcd_mode'], 17000)
        self.assertEqual(stm['signal_type'][0], 1)
        self.assertEqual(stm['signal_type'][2], 1)
        b.MOD_LOPWR = 1
        self.assertNotEqual(b.wait_register(0xb016, 0x2, 180, 0.01), False)
        self.assertEqual(b.mdio_read(0x900b), 0x42d)
        self.assertEqual(b.mdio_read(0x9015), 0 << 10 | 17000 // 100)
        self.assertEqual(b.mdio_read(0x9006), 0x02)
        self.assertEqual(b.mdio_read(0x9005), 0x2)
        self.assertEqual(b.mdio_read(0x9000), 0x1)
        print('switch to 200G-QPSK OK')       

    def est_ssf_1(self):
        ssf0 = DPin(b, 'RX_SFF_0')
        ssf1 = DPin(b, 'RX_SFF_1')
        ssf2 = DPin(b, 'RX_SFF_2')
        ssf3 = DPin(b, 'RX_SFF_3')
        b.disable_pm(True)
        b.disable_polling(True)
        print('9006=', b.mdio_read(0x9006), '9000=', b.mdio_read(0x9000))
        for i in range(600):
            if b.mdio_read(0x9d7f) != 9:
                print('9d7f=', b.mdio_read(0x9d7f), 'b016=', b.mdio_read(0xb016), '9007=', b.mdio_read(0x9007), 'ssfs=', ssf0.state, ssf1.state, ssf2.state, ssf3.state)
            if b.mdio_read(0x9d7f) == 9:
                ca.TriggerMonitors()
                time.sleep(10)
                ca.TriggerMonitors()
                print('9d7f=', b.mdio_read(0x9d7f), 'b016=', b.mdio_read(0xb016), '9007=', b.mdio_read(0x9007), 'ssfs=', ssf0.state, ssf1.state, ssf2.state, ssf3.state)

                for ch in [dsp.get_ch1_id()]: # dsp.get_ch2_id()
                    print('ch=', ch)
                    rsp = ca.GetOtnAlarms(ch, 2)                    
                    rsp = ca.GetOtnAlarms(ch, 1)
                    print(rsp)

                    if b.mdio_read(0x9000) == Signal_Type.ST_FLEXO:
                        rsp = ca.GetFlexOAlarms(ch)
                        print(rsp)

                    rsp = ca.GetOtnGmpAlarms(ch)
                    print(rsp)
                    for map_level in [0, 1, 2, 3]:
                        try:      
                            rsp = ca.GetOtnOhpAlarms(ch, map_level)
                            print(rsp)
                        except:
                            print('GetOtnOhpAlarms failed!', map_level)                        
            time.sleep(1)

    def est_ssf(self):
        b.mdio_write(0xB00A, 11) # set PRG_ALRM1 Source is RX_LOF
        ssf0 = DPin(b, 'RX_SFF_0')
        ssf1 = DPin(b, 'RX_SFF_1')
        ssf2 = DPin(b, 'RX_SFF_2')
        ssf3 = DPin(b, 'RX_SFF_3')
        ssfs = [ssf0, ssf1, ssf2, ssf3]
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        time.sleep(1)
        for ssf in ssfs:
            print(ssf.state)
        for i in range(100):
            self.assertEqual(ssfs[ch1].state, 0)
            self.assertEqual(ssfs[ch2].state, 0)
            self.assertEqual(b.PRG_ALRM1, 0)
            time.sleep(0.01)

        print('shutdown tx')
        b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
        time.sleep(1)
        for ssf in ssfs:
            print(ssf.state)
        for i in range(100):
            self.assertEqual(ssfs[ch1].state, 1)
            self.assertEqual(ssfs[ch2].state, 1)
            self.assertEqual(b.PRG_ALRM1, 1)
            time.sleep(0.01)

        print('open tx')
        b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
        time.sleep(1)
        for ssf in ssfs:
            print(ssf.state)
        for i in range(100):
            self.assertEqual(ssfs[ch1].state, 0)
            self.assertEqual(ssfs[ch2].state, 0)
            self.assertEqual(b.PRG_ALRM1, 0)
            time.sleep(0.01)

    def est_read_itla(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.disable_pm(True)
        b.disable_polling(True)
        ver = Version(b)
        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + nvr.SN + '-' + hex(ver.val['A_image']) + '-' + log_name + "-itla-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'laser_power',
            'laser_case_temperature',
            'laser_tec_temperature',
            'laser_tec_current',
            'laser_diode_current',
            '\n'
        ]]))

        for i in range(10000):
            laser_power = itla.power
            laser_case_temperature = itla.case_temperature
            laser_tec_temperature = itla.tec_temperature
            laser_tec_current, laser_diode_current = itla.get_currents()

            values = [
                time.strftime("%Y-%m-%d %H:%M:%S"),
                laser_power,
                laser_case_temperature,
                laser_tec_temperature,
                laser_tec_current,
                laser_diode_current,
                '\n'
            ]
            print(i, values)
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            time.sleep(1)

        log_file.close()
        b.disable_pm(False)
        b.disable_polling(False)

    def est_dsp_api_timing(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0x90E1, 0xFFC1)
        b.mdio_write(0x90E2, 0x190)
        b.mdio_write(0x90E3, 0xF)
        b.mdio_write(0x90E0, 0x3)
        time = b.wait_register_bit(0xb050, 15, 1, 60, 0)
        print('SetHostIngressFilterCoefficients time=', time)

        b.mdio_write(0x907C, 153)
        time = b.wait_register_bit(0xb050, 15, 1, 60, 0)
        print('SetHostEgressLanePolarity time=', time)        

        b.mdio_write(0x907D, 153)
        time = b.wait_register_bit(0xb050, 15, 1, 60, 0)
        print('SetHostIngressLanePolarity time=', time)        

    def est_command_error(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0xB400, 0xA013)
        b.mdio_write_nowait(0x9F02, 0x70e0)
        print('0xB00C=', hex(b.mdio_read(0xB00C)))
        print('0xB00D=', hex(b.mdio_read(0xB00D)))
        print('0xB00E=', hex(b.mdio_read(0xB00E)))
        print('0xB00F=', hex(b.mdio_read(0xB00F)))
        print(b.mdio_read(0xb050) >> 15 & 1)

    def est_lowpwr_when_switching_wave(self):
        for cycle in range(500):
            print('cycle=', cycle)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
            base = random.randint(0, 100)            
            for i in range(0x30):
                b.mdio_write_nowait(0xB400, 0xa001 + i + base)
            sec = random.randint(0, 3000)
            print('wait', sec / 1000)
            time.sleep(sec / 1000)
            b.MOD_LOPWR = 1
            time.sleep(3)
            self.assertEqual(b.mdio_read(0xb016), 2)
            print('0xB016 OK')
            self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 120, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready
            print('0xB050 OK')

    def est_9F02(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0xB400, 0xA013)
        b.mdio_write_nowait(0x9F02, 0x70e0)
        print('SetHostIngressLanePolarity time=', time)   
        print('0xB00C=', hex(b.mdio_read(0xB00C)))
        print('0xB00D=', hex(b.mdio_read(0xB00D)))
        print('0xB00E=', hex(b.mdio_read(0xB00E)))
        print('0xB00F=', hex(b.mdio_read(0xB00F)))
        print(b.mdio_read(0xb050) >> 15 & 1)

    def est_zte_burst_err_BY_MSA(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        # b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        # b.mdio_write(0xb012, 0x7200) # open network checker
        time.sleep(3)
        for cycle in range(60):
            print('cycle=', cycle)
            for i in range(5):
                print('0xb580=', bin(b.mdio_read(0xb580)))
                print('0xb590=', bin(b.mdio_read(0xb590)))
                time.sleep(1)

            print('0x9080=', bin(b.mdio_read(0x9080)))
            print('0x9081=', bin(b.mdio_read(0x9081)))
            print('0x9082=', bin(b.mdio_read(0x9082)))
            for i in range(8):
                print(hex(0xb700 + i), bin(b.mdio_read(0xb700 + i)))
            for i in range(8):
                print(hex(0xb710 + i), bin(b.mdio_read(0xb710 + i)))
            for i in range(10):
                print(hex(0x9083 + i), bin(b.mdio_read(0x9083 + i)))
            time.sleep(0.5)
        # b.mdio_write(0x9f02, 0)
        # b.mdio_write(0xb012, 0)

    def est_zte_burst_err_BY_DSP_API(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        b.mdio_write(0xb012, 0x7200) # open network checker
        b.disable_pm(True)   
        dsp.TriggerMonitors()
        for cycle in range(3):
            print('cycle=', cycle)
            time.sleep(3)
            dsp.TriggerMonitors()
            for ch in [ch1, ch2]:
                rsp = ca.GetFlexOAlarms(ch)
                print('channel=', ch, rsp)
        b.disable_pm(False)   

    def est_zte_burst_err_BY_MSA_b580(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        time.sleep(3)
        for _ in range(160):
            print('0xb580=', bin(b.mdio_read(0xb580)))
            # print('0xb590=', bin(b.mdio_read(0xb590)))
            time.sleep(0.5)

    def est_dsp_api(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print(ch1, ch2)
        b.disable_pm(True)
        time.sleep(1)      
        dsp.TriggerMonitors()
        for _ in range(160):
            time.sleep(0.5)
            dsp.TriggerMonitors()
            rsp1 = ca.GetOtnAlarms(ch1, 1)
            print('channel=', ch1, rsp1)
            rsp2 = ca.GetOtnAlarms(ch2, 1)
            print('channel=', ch2, rsp2)
        b.disable_pm(False)
        
    def est_imc_read_write_msa(self):
        for i in range(100):
            print(i)
            base = random.randint(1, 0xffff)
            imc.write_msa(0x9200, base)
            self.assertEqual(imc.read_msa(0x9200), base)

        base = random.randint(1, 0x10)
        for i in range(0x10):
            print(i)
            imc.write_msa(0x9200 + i, base + i)
            self.assertEqual(imc.read_msa(0x9200 + i), base + i)

        print('main msa:')
        for i in range(6):
            print(hex(0xB3A0 + i * 0x10), '=', b.mdio_read(0xB3A0 + i * 0x10))
        for i in range(9):
            print(hex(0x92CC + i), '=', b.mdio_read(0x92CC + i))

        print('slave msa:')
        for i in range(6):
            print(hex(0xB3A0 + i * 0x10), '=', imc.read_msa(0xB3A0 + i * 0x10))
        for i in range(9):
            print(hex(0x92CC + i), '=', imc.read_msa(0x92CC + i))

    def est_monitor_components(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        items = [
            # title, addr, is_signed, ratio
            ('CDM_TEC_temperature', 0x901C, True, 256),
            ('TX_VOA(v)', 0x92B0, False, 1000),
            ('RX_VOA(v)', 0x92B1, False, 1000),
            ('ICR_PI_XI(v)', 0x92B2, False, 1000),
            ('ICR_PI_YI',  0x92B3, False, 1000),
            ('ICR_PI_XQ',  0x92B4, False, 1000),
            ('ICR_PI_YQ',  0x92B5, False, 1000),
            ('ICR_GA_XI',  0x92B6, False, 1000),
            ('ICR_GA_YI',  0x92B7, False, 1000),
            ('ICR_GA_XQ',  0x92B8, False, 1000),
            ('ICR_GA_YQ',  0x92B9, False, 1000),
            ('ICR_OA_XI',  0x92BA, False, 1000),
            ('ICR_OA_XQ',  0x92BB, False, 1000),
            ('ICR_OA_YI',  0x92BC, False, 1000),
            ('ICR_OA_YQ',  0x92BD, False, 1000),
            ('DRV_4V_DAC',  0x92BE, False, 1000),
            ('ITLA_AGE',  0x92BF, False, 1),
            ('DSP_mse_hi_dB',  0x92C0, True, 100),
            ('DSP_mse_hq_dB',  0x92C1, True, 100),
            ('DSP_mse_vi_dB',  0x92C2, True, 100),
            ('DSP_mse_vq_dB',  0x92C3, True, 100),
            ('DSP_amplitude_hi(v)',  0x92C4, False, 1000),
            ('DSP_amplitude_hq(v)',  0x92C5, False, 1000),
            ('DSP_amplitude_vi(v)',  0x92C6, False, 1000),
            ('DSP_amplitude_vq(v)',  0x92C7, False, 1000),
            ('DSP_AGC_gain_hi(v)',  0x92C8, False, 1000),
            ('DSP_AGC_gain_hq(v)',  0x92C9, False, 1000),
            ('DSP_AGC_gain_vi(v)',  0x92CA, False, 1000),
            ('DSP_AGC_gain_vq(v)',  0x92CB, False, 1000),
            ('CDM_gain_XI',  0x92CC, False, 1),
            ('CDM_gain_XQ',  0x92CD, False, 1),
            ('CDM_gain_YI',  0x92CE, False, 1),
            ('CDM_gain_YQ',  0x92CF, False, 1),
            ('CDM_peak_detector_XI',  0x92D0, False, 1),
            ('CDM_peak_detector_XQ',  0x92D1, False, 1),
            ('CDM_peak_detector_YI',  0x92D2, False, 1),
            ('CDM_peak_detector_YQ',  0x92D3, False, 1),
            ('ABC_stage_all',  0x92D4, False, 1),
            ('PH_XI_DAC',  0xB3A0, False, 500),
            ('PH_XQ_DAC',  0xB3B0, False, 500),
            ('PH_XP_DAC',  0xB3C0, False, 500),
            ('PH_YI_DAC',  0xB3D0, False, 500),
            ('PH_YQ_DAC',  0xB3E0, False, 500),
            ('PH_YP_DAC',  0xB3F0, False, 500),
        ]
        for m in range(1000):
            for i in range(len(items)):
                item = items[i]
                title = item[0]
                addr = item[1]
                is_signed = item[2]
                ratio = item[3]
                value = ctypes.c_short(b.mdio_read(addr)).value / ratio if is_signed else b.mdio_read(addr) / ratio
                print([hex(addr), title, value])
            print('ber=', dsp.ber())
            imc.disp_firmware_version()
            time.sleep(1)


    def est_dsp_bringup(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        abc_ready_time = b.wait_register(0x927f, 180, 180, 0.1)
        powerup_time = b.wait_register(0x927f, 185, 180, 0.1)
        load_time = b.wait_register(0x9d7f, 5, 180, 0.1)
        config_time = b.wait_register(0x9d7f, 9, 180, 0.1)
        print('abc_ready_time', abc_ready_time, 'powerup_time=', powerup_time, 'load_time=', load_time, 'config_time=', config_time)
        print(b.mdio_read(0x9d7f))
        print(b.mdio_read(0xb016))

    def est_tti_sapi_dapi(self):
        print('port=', b.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0   
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        for i in range(8):            
            b.mdio_write(0x9405 + i, i)
            b.mdio_write(0x940d + i, 0x100 + i)
        channel = 0
        field_level = 7
        map_level = 1            
        b.mdio_write_bitx(0x9404, 15, 12, channel)
        b.mdio_write_bitx(0x9404, 11, 8, field_level)
        b.mdio_write_bitx(0x9404, 7, 4, map_level)        
        print('0x9404=', hex(b.mdio_read(0x9404)))
        b.mdio_write_bitx(0x9404, 3, 2, 1) # trigger to set
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x9404) & 0x3, 1)
        rsp = ca.GetOtnOhpSourceTti(channel, field_level, 3)
        print(rsp)
        for i in range(8):     
            self.assertEqual(rsp['tti_sapi'][2*i], 0)       
            self.assertEqual(rsp['tti_sapi'][2*i + 1], i)       
            self.assertEqual(rsp['tti_dapi'][2*i], 1)       
            self.assertEqual(rsp['tti_dapi'][2*i + 1], i)   
        self.assertEqual(rsp['enable'], 1)

        for i in range(8):     
            b.mdio_write(0x9405 + i, 0)
            b.mdio_write(0x940d + i, 0)
        b.mdio_write_bitx(0x9404, 3, 2, 2) # trigger to get
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x9404) & 0x3, 1)
        for i in range(8):            
            self.assertEqual(b.mdio_read(0x9405 + i), i)
            self.assertEqual(b.mdio_read(0x940d + i), 0x100 + i)
            
        b.mdio_write_bitx(0x9404, 3, 2, 3) # trigger to disable
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x9404) & 0x3, 1)
        rsp = ca.GetOtnOhpSourceTti(channel, field_level, 3)
        print(rsp)
        self.assertEqual(rsp['enable'], 0)

    def est_SetEthernetIdleTrafficTimer(self):
        print('port=', b.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0   
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        b.mdio_write(0x9438, 5000)
        time.sleep(1)
        rsp = ca.GetEthernetIdleTrafficTimer(1)
        self.assertEqual(rsp['timer_value'], 5000)
        b.mdio_write(0x943C, 2)
        time.sleep(1)
        rsp = ca.GetPcsMode(0)
        self.assertEqual(rsp['mode'], 2)


    def est_dsp_dm_msa_1module(self):
        print('port=', b.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0   
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready

        channel = 0
        map_level = 1
        dm_subfield = 0
        b.mdio_write_bitx(0x9400, 15, 12, channel)
        b.mdio_write_bitx(0x9400, 11, 8, map_level)
        b.mdio_write_bitx(0x9400, 7, 4, dm_subfield)        
        print('0x9400=', hex(b.mdio_read(0x9400)))
        for mode in [Oh_Dm_Mode.OH_DM_MODE__TRANSIT, Oh_Dm_Mode.OH_DM_MODE__LOOPBACK, Oh_Dm_Mode.OH_DM_MODE__MEASURE]:
            b.mdio_write(0x9401, mode)
            b.mdio_write_bitx(0x9400, 3, 2, 1) # trigger to write mode
            time.sleep(1)
            rsp = ca.GetOtnOhpDmMode(channel, 3, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b.mdio_write(0x9401, 0)
            b.mdio_write_bitx(0x9400, 3, 2, 2) # trigger to read mode
            time.sleep(1)
            self.assertEqual(mode, b.mdio_read(0x9401))

        rsp = ca.GetOtnOhpDmMode(channel, 3, dm_subfield)
        print(rsp)
        self.assertEqual(rsp['dm_mode'], Oh_Dm_Mode.OH_DM_MODE__MEASURE)

        b.mdio_write_bitx(0x9400, 3, 2, 3) # trigger to run
        time.sleep(2)
        if b.mdio_read(0x9400) & 0x3 == 1:
            print('valid dm_measure', b.mdio_read_uint32(0x9402, 1))
        else:
            print('invalid dm_result')

    def est_dsp_dm_msa_2modules(self):
        print('b.port=', b.port, 'b1.port', b1.port)
        # 200G-16QAM
        b.mdio_write(0x900B, 0x42D)
        b.mdio_write(0x9014, 0x114)
        b.mdio_write(0x9015, 0xAA)
        b.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual#1, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9021, 0x0)
        b.mdio_write(0x9022, 0xA42)  # 0xA42, Frame C -> dual#2, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9023, 0xF00)

        # 200G-16QAM
        b1.mdio_write(0x900B, 0x42D)
        b1.mdio_write(0x9014, 0x114)
        b1.mdio_write(0x9015, 0xAA)
        b1.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual#1, signal_type: 2, line_mapping: 4
        b1.mdio_write(0x9021, 0x0)
        b1.mdio_write(0x9022, 0xA42)  # 0xA42, Frame C -> dual#2, signal_type: 2, line_mapping: 4
        b1.mdio_write(0x9023, 0xF00)

        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        b1.MOD_LOPWR = 0
        b1.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        time.sleep(3)        
        channel = 0
        for map_level in [Oh_Map_Level.FRAMER_OH_SEL_HOST, Oh_Map_Level.FRAMER_OH_SEL_LINE]:
        # for map_level in [Oh_Map_Level.FRAMER_OH_SEL_LINE]:
            print('map_level=', map_level)
            dm_subfield = 0

            # configure one node
            b.mdio_write_bitx(0x905a, 11, 9, channel)
            b.mdio_write_bitx(0x905a, 8, 7, map_level)
            b.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        
            mode = Oh_Dm_Mode.OH_DM_MODE__MEASURE
            b.mdio_write_bitx(0x905a, 3, 2, mode)
            val = b.mdio_read(0x905a)

            b.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            print('write, 0x905a=', val | 1 << 14)
            time.sleep(1)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b.mdio_write_bit(0x905a, 15, 1) # trigger to get mode
            print('read, 0x905a=', val | 1 << 15)
            time.sleep(1)
            self.assertEqual(mode, b.mdio_read(0x905a) >> 2 & 0b11)

            # configure another node
            b1.mdio_write_bitx(0x905a, 11, 9, channel)
            b1.mdio_write_bitx(0x905a, 8, 7, map_level)
            b1.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        

            mode = Oh_Dm_Mode.OH_DM_MODE__LOOPBACK
            b1.mdio_write_bitx(0x905a, 3, 2, mode)
            val = b1.mdio_read(0x905a)

            b1.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            print('b1,write,0x905a=', val | 1 << 14)
            time.sleep(1)
            rsp = ca1.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b1.mdio_write_bit(0x905a, 15, 1) # trigger to get mode
            print('b1,read,0x905a=', val | 1 << 15)
            time.sleep(1)
            self.assertEqual(mode, b1.mdio_read(0x905a) >> 2 & 0b11)

            # run and read
            val = b.mdio_read(0x905a)
            b.mdio_write_bit(0x905a, 13, 1) # trigger to run
            print('run, 0x905a=', val | 1 << 13)
            time.sleep(1)
            b.mdio_write_bit(0x905a, 12, 1) # trigger to read
            print('read, 0x905a=', val | 1 << 12)
            time.sleep(1)
            self.assertEqual(b.mdio_read(0x905a) & 1, 1) # check whether the read result is valid 
            if b.mdio_read(0x905a) & 1 == 1:
                print('valid dm_measure(ms)', b.mdio_read_uint32(0x9210, 1))
            else:
                print('invalid dm_result')

    def est_dsp_dm_msa_2modules_line(self):
        print('b.port=', b.port, 'b1.port', b1.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        b1.MOD_LOPWR = 0
        b1.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        time.sleep(3)   
        print(ca.GetTransceiverMode(), ca1.GetTransceiverMode())
        print(b.h(0x9007), b1.h(0x9007))     
        channel = 0
        for map_level in [Oh_Map_Level.FRAMER_OH_SEL_LINE]:
            print('map_level=', map_level)
            dm_subfield = 0

            # configure one node
            # b.mdio_write_bitx(0x905a, 11, 9, channel)
            # b.mdio_write_bitx(0x905a, 8, 7, map_level)
            # b.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        
            mode = Oh_Dm_Mode.OH_DM_MODE__MEASURE
            # b.mdio_write_bitx(0x905a, 3, 2, mode)
            # val = b.mdio_read(0x905a)
            # b.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            # print('write, 0x905a=', val | 1 << 14)
            b.mdio_write(0x905a, 0x4188)

            time.sleep(1)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b.mdio_write_bit(0x905a, 15, 1) # trigger to get mode, 0x8188
            time.sleep(1)
            self.assertEqual(mode, b.mdio_read(0x905a) >> 2 & 0b11)

            # configure another node
            # b1.mdio_write_bitx(0x905a, 11, 9, channel)
            # b1.mdio_write_bitx(0x905a, 8, 7, map_level)
            # b1.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        
            mode = Oh_Dm_Mode.OH_DM_MODE__LOOPBACK
            # b1.mdio_write_bitx(0x905a, 3, 2, mode)
            # val = b1.mdio_read(0x905a)
            # b1.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            # print('b1,write,0x905a=', val | 1 << 14)
            b1.mdio_write(0x905a, 0x4184)
            time.sleep(1)
            rsp = ca1.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b1.mdio_write_bit(0x905a, 15, 1) # trigger to get mode
            # print('b1,read,0x905a=', val | 1 << 15)
            time.sleep(1)
            self.assertEqual(mode, b1.mdio_read(0x905a) >> 2 & 0b11)

            # run and read
            # val = b.mdio_read(0x905a)
            # b.mdio_write_bit(0x905a, 13, 1) # trigger to run
            # print('run, 0x905a=', val | 1 << 13)
            b.mdio_write(0x905a, 0x2180)             
            time.sleep(1)

            # b.mdio_write_bit(0x905a, 12, 1) # trigger to read
            # print('read, 0x905a=', val | 1 << 12)
            b.mdio_write(0x905a, 0x1180) 
            time.sleep(1)
            self.assertEqual(b.mdio_read(0x905a) & 1, 1) # check whether the read result is valid 
            if b.mdio_read(0x905a) & 1 == 1:
                print('valid dm_measure', b.mdio_read_uint32(0x9210, 1))
            else:
                print('invalid dm_result')

    def est_dsp_dm_msa_2modules_line_ethernet(self):
        b.MOD_LOPWR = 1
        b1.MOD_LOPWR = 1
        time.sleep(1)
        # set 400G-16QAM-4x100GE for one module
        b.mdio_write(0x900b, 0x82d)
        b.mdio_write(0x9014, 0x614)
        b.mdio_write(0x9015, 0x48)
        b.mdio_write(0x9020, 0x075) # Frame A -> dual#0, signal_type:5(100GEBJLR)，line_mapping: 7
        b.mdio_write(0x9021, 0x575)
        b.mdio_write(0x9022, 0xa75)
        b.mdio_write(0x9023, 0xf75)

        # set 400G-16QAM-4x100GE for another module
        b1.mdio_write(0x900b, 0x82d)
        b1.mdio_write(0x9014, 0x614)
        b1.mdio_write(0x9015, 0x48)
        b1.mdio_write(0x9020, 0x075) # Frame A -> dual#0, signal_type:5(100GEBJLR)，line_mapping: 7
        b1.mdio_write(0x9021, 0x575)
        b1.mdio_write(0x9022, 0xa75)
        b1.mdio_write(0x9023, 0xf75)

        print('b.port=', b.port, 'b1.port', b1.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        b1.MOD_LOPWR = 0
        b1.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        time.sleep(10)   
        print(ca.GetTransceiverMode(), ca1.GetTransceiverMode())
        # self.get_all_dsp_api_parameters(ca)
        print(b.h(0x9007), b1.h(0x9007))     
        channel = 0
        for map_level in [Oh_Map_Level.FRAMER_OH_SEL_LINE]:
            print('map_level=', map_level)
            dm_subfield = 0

            # configure one node
            # b.mdio_write_bitx(0x905a, 11, 9, channel)
            # b.mdio_write_bitx(0x905a, 8, 7, map_level)
            # b.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        
            mode = Oh_Dm_Mode.OH_DM_MODE__MEASURE
            # b.mdio_write_bitx(0x905a, 3, 2, mode)
            # val = b.mdio_read(0x905a)
            # b.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            # print('write, 0x905a=', val | 1 << 14)
            b.mdio_write(0x905a, 0x4188) # bit14=1(trigger to write), channel(11-9):0, map_level(8-7):3, dm_subfield(6-4):0, mode(3-2):2(MODE__MEASURE)

            time.sleep(1)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b.mdio_write_bit(0x905a, 15, 1) # trigger to get mode, 0x8188
            time.sleep(1)
            self.assertEqual(mode, b.mdio_read(0x905a) >> 2 & 0b11)

            # configure another node
            # b1.mdio_write_bitx(0x905a, 11, 9, channel)
            # b1.mdio_write_bitx(0x905a, 8, 7, map_level)
            # b1.mdio_write_bitx(0x905a, 6, 4, dm_subfield)        
            mode = Oh_Dm_Mode.OH_DM_MODE__LOOPBACK
            # b1.mdio_write_bitx(0x905a, 3, 2, mode)
            # val = b1.mdio_read(0x905a)
            # b1.mdio_write_bit(0x905a, 14, 1) # trigger to write mode
            # print('b1,write,0x905a=', val | 1 << 14)
            b1.mdio_write(0x905a, 0x4184)
            time.sleep(1)
            rsp = ca1.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            b1.mdio_write_bit(0x905a, 15, 1) # trigger to get mode
            # print('b1,read,0x905a=', val | 1 << 15)
            time.sleep(1)
            self.assertEqual(mode, b1.mdio_read(0x905a) >> 2 & 0b11)

            # run and read
            # val = b.mdio_read(0x905a)
            # b.mdio_write_bit(0x905a, 13, 1) # trigger to run
            # print('run, 0x905a=', val | 1 << 13)
            b.mdio_write(0x905a, 0x2180)             
            time.sleep(1)

            # b.mdio_write_bit(0x905a, 12, 1) # trigger to read
            # print('read, 0x905a=', val | 1 << 12)
            b.mdio_write(0x905a, 0x1180) 
            time.sleep(1)
            self.assertEqual(b.mdio_read(0x905a) & 1, 1) # check whether the read result is valid 
            if b.mdio_read(0x905a) & 1 == 1:
                print('valid dm_measure', b.mdio_read_uint32(0x9210, 1))
            else:
                print('invalid dm_result')

    def est_dsp_dm_msa_2modules_line_ethernet_1(self):        
        print('b.port=', b.port, 'b1.port', b1.port)
        # set 400G-16QAM-4x100GE mode for module#1 under LowPower state
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900b, 0x82d)
        b.mdio_write(0x9014, 0x614)
        b.mdio_write(0x9015, 0x48)
        b.mdio_write(0x9020, 0x075) # Frame A -> dual#0, signal_type:5(100GEBJLR)，line_mapping: 7
        b.mdio_write(0x9021, 0x575)
        b.mdio_write(0x9022, 0xa75)
        b.mdio_write(0x9023, 0xf75)
        b.MOD_LOPWR = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        print(ca.GetTransceiverMode())

        # set 400G-16QAM-4x100GE mode for module#2 under LowPower state
        b1.MOD_LOPWR = 1
        time.sleep(1)
        b1.mdio_write(0x900b, 0x82d)
        b1.mdio_write(0x9014, 0x614)
        b1.mdio_write(0x9015, 0x48)
        b1.mdio_write(0x9020, 0x075) # Frame A -> dual#0, signal_type:5(100GEBJLR)，line_mapping: 7
        b1.mdio_write(0x9021, 0x575)
        b1.mdio_write(0x9022, 0xa75)
        b1.mdio_write(0x9023, 0xf75)
        b1.MOD_LOPWR = 0
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        print(ca1.GetTransceiverMode())
        time.sleep(5)        

        self.assertNotEqual(b.wait_register(0x9007, 0xff, 10, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        self.assertNotEqual(b1.wait_register(0x9007, 0xff, 10, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        
        # configure module#1 into MEASURE
        b.mdio_write(0x905a, 0x4188) # bit14=1(trigger to write), channel(11-9):0, map_level(8-7):3(LINE), dm_subfield(6-4):0, mode(3-2):2(MEASURE)
        time.sleep(1)

        # configure module#2 into LOOPBACK
        b1.mdio_write(0x905a, 0x4184) # bit14=1(trigger to write), channel(11-9):0, map_level(8-7):3(LINE), dm_subfield(6-4):0, mode(3-2):1(LOOPBACK)
        time.sleep(1)

        for i in range(3):
            # start to run on module#1
            b.mdio_write(0x905a, 0x2180)             
            time.sleep(1)

            # read the result on module#1
            b.mdio_write(0x905a, 0x1180) 
            time.sleep(1)

            self.assertEqual(b.mdio_read(0x905a) & 1, 1) # check whether the read result is valid 
            if b.mdio_read(0x905a) & 1 == 1:
                print('valid dm_measure', b.mdio_read_uint32(0x9210, 1))
            else:
                print('invalid dm_result')
        
    def est_dsp_dm_api_1module(self):
        # 200G-16QAM
        b.mdio_write(0x900B, 0x52D)
        b.mdio_write(0x9014, 0x114)
        b.mdio_write(0x9015, 0x58DD)
        b.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual#1, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9021, 0x0)
        b.mdio_write(0x9022, 0xA42)  # 0xA42, Frame C -> dual#2, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9023, 0xF00)

        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready

        channel = 0
        map_level = Oh_Map_Level.FRAMER_OH_SEL_HOST
        # map_level = Oh_Map_Level.FRAMER_OH_SEL_LINE
        dm_subfield = 0
        for mode in [Oh_Dm_Mode.OH_DM_MODE__TRANSIT, Oh_Dm_Mode.OH_DM_MODE__LOOPBACK, Oh_Dm_Mode.OH_DM_MODE__MEASURE]:
            ca.SetOtnOhpDmMode(channel, map_level, dm_subfield, mode)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

        rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
        print(rsp)

        rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 1) # run
        print(rsp)
        time.sleep(1)

        rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 0) # read
        if rsp['dm_result'] == 1:
            print('valid', rsp)
        else:
            print('invalid', rsp)

    def est_dsp_dm_api_2modules(self):
        print('b.port=', b.port, 'b1.port', b1.port)
        # 200G-16QAM
        b.mdio_write(0x900B, 0x42D)
        b.mdio_write(0x9014, 0x114)
        b.mdio_write(0x9015, 0xAA)
        b.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual#1, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9021, 0x0)
        b.mdio_write(0x9022, 0xA42)  # 0xA42, Frame C -> dual#2, signal_type: 2, line_mapping: 4
        b.mdio_write(0x9023, 0xF00)

        # 200G-16QAM
        b1.mdio_write(0x900B, 0x42D)
        b1.mdio_write(0x9014, 0x114)
        b1.mdio_write(0x9015, 0xAA)
        b1.mdio_write(0x9020,  0x542) # 0x542, Frame A -> dual#1, signal_type: 2, line_mapping: 4
        b1.mdio_write(0x9021, 0x0)
        b1.mdio_write(0x9022, 0xA42)  # 0xA42, Frame C -> dual#2, signal_type: 2, line_mapping: 4
        b1.mdio_write(0x9023, 0xF00)

        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        b1.MOD_LOPWR = 0
        b1.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        time.sleep(3)        
        channel = 0
        for map_level in [Oh_Map_Level.FRAMER_OH_SEL_HOST, Oh_Map_Level.FRAMER_OH_SEL_LINE]:
            dm_subfield = 0

            mode = Oh_Dm_Mode.OH_DM_MODE__MEASURE
            ca.SetOtnOhpDmMode(channel, map_level, dm_subfield, mode)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            mode1 = Oh_Dm_Mode.OH_DM_MODE__LOOPBACK
            ca1.SetOtnOhpDmMode(channel, map_level, dm_subfield, mode1)
            rsp1 = ca1.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp1['dm_mode'], mode1)

            time.sleep(1)
            rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 1) # run
            time.sleep(1)
            rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 0) # read
            print(rsp)
            self.assertEqual(rsp['dm_result'], 1)                

    def est_dsp_dm_api_2modules_for_line(self):
        print('b.port=', b.port, 'b1.port', b1.port)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        b1.MOD_LOPWR = 0
        b1.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b1.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        time.sleep(3)
        print(ca.GetTransceiverMode(), ca1.GetTransceiverMode())
        print(b.h(0x9007), b1.h(0x9007))     
        channel = 0
        # for map_level in [Oh_Map_Level.FRAMER_OH_SEL_HOST, Oh_Map_Level.FRAMER_OH_SEL_LINE]:
        for map_level in [Oh_Map_Level.FRAMER_OH_SEL_LINE]:
            dm_subfield = 0

            mode = Oh_Dm_Mode.OH_DM_MODE__MEASURE
            ca.SetOtnOhpDmMode(channel, map_level, dm_subfield, mode)
            rsp = ca.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp['dm_mode'], mode)

            mode1 = Oh_Dm_Mode.OH_DM_MODE__LOOPBACK
            ca1.SetOtnOhpDmMode(channel, map_level, dm_subfield, mode1)
            rsp1 = ca1.GetOtnOhpDmMode(channel, map_level, dm_subfield)
            self.assertEqual(rsp1['dm_mode'], mode1)

            time.sleep(1)
            rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 1) # run
            time.sleep(1)
            rsp = ca.RunOtnOhpDm(channel, map_level, dm_subfield, 0) # read
            print(rsp)
            self.assertEqual(rsp['dm_result'], 1)                

    def est_read_mcu320(self):
        items = [
            ('ADCCON', 0x40082174, 16), # ADC
            ('ADCSEQ', 0x40086088, 32),
            ('ADCSEQC', 0x4008608C, 32),
            ('ADCCNVC', 0x4008609C, 32),
            
            ('COMIEN', 0x40005004, 16), # UART Interrupt enable register

            ('I2C0MCON', 0x40003000, 16), # I2C0 for IMC
            ('I2C0MSTA', 0x40003004, 16),
            ('I2C0MRX', 0x40003008, 16),
            ('I2C0MTX', 0x4000300C, 16),
            ('I2C0MRXCNT', 0x40003010, 16),
            ('I2C0MCRXCNT', 0x40003014, 16),
            ('I2C0ADR0', 0x40003018, 16),
            ('I2C0ADR1', 0x4000301C, 16),
            ('I2C0DIV', 0x40003024, 16),
            ('I2C0SCON', 0x40003028, 16),
            ('I2C0SSTA', 0x4000302C, 16),
            ('I2C0SRX', 0x40003030, 16),
            ('I2C0STX', 0x40003034, 16),
            ('I2C0ALT', 0x40003038, 16),
            ('I2C0ID0', 0x4000303C, 16),
            ('I2C0ID1', 0x40003040, 16),
            ('I2C0ID2', 0x40003044, 16),
            ('I2C0ID3', 0x40003048, 16),
            ('I2C0FSTA', 0x4000304C, 16),
            ('I2C0SHCON', 0x40003050, 16),
            ('I2C1MCON', 0x40003400, 16), #I2C1
            ('I2C1MSTA', 0x40003404, 16),
            ('I2C1MRX', 0x40003408, 16),
            ('I2C1MTX', 0x4000340C, 16),
            ('I2C1MRXCNT', 0x40003410, 16),
            ('I2C1MCRXCNT', 0x40003414, 16),
            ('I2C1ADR0', 0x40003418, 16),
            ('I2C1ADR1', 0x4000341C, 16),
            ('I2C1DIV', 0x40003424, 16),
            ('I2C1SCON', 0x40003428, 16),
            ('I2C1SSTA', 0x4000342C, 16),
            ('I2C1SRX', 0x40003430, 16),
            ('I2C1STX', 0x40003434, 16),
            ('I2C1ALT', 0x40003438, 16),
            ('I2C1ID0', 0x4000343C, 16),
            ('I2C1ID1', 0x40003440, 16),
            ('I2C1ID2', 0x40003444, 16),
            ('I2C1ID3', 0x40003448, 16),
            ('I2C1FSTA', 0x4000344C, 16),
            ('I2C0SHCON', 0x40003450, 16),

        ]
        for i in range(len(items)):
            item = items[i]
            title = item[0]
            addr = item[1]
            length = item[2]
            if length == 32:
                value = struct.unpack('<I', flash.mem_read(addr, 2))[0] 
                val = '0x{:08x}'.format(value)
            else:
                value = struct.unpack('<H', flash.mem_read(addr, 1))[0] 
                val = '0x{:04x}'.format(value)
            print([hex(addr), title, val])
        return

    def est_read_mcu320_old(self):
        b.enter_vendor_password()
        b.mdio_write_uint32(0xbd00, 0x40082174, 1) # ADCCON
        b.mdio_write_bit(0x900A, 7, 1)
        time.sleep(0.5)
        print('ADCCON=', hex(b.mdio_read_uint32(0xBD02, 1)))

        b.mdio_write_uint32(0xbd00, 0x40086088, 1) # ADCSEQ
        b.mdio_write_bit(0x900A, 7, 1)
        time.sleep(0.5)
        print('ADCSEQ=', hex(b.mdio_read_uint32(0xBD02, 1)))

        b.mdio_write_uint32(0xbd00, 0x4008609C, 1) # ADCCNVC
        b.mdio_write_bit(0x900A, 7, 1)
        time.sleep(0.5)
        print('ADCCNVC=', hex(b.mdio_read_uint32(0xBD02, 1)))

        b.mdio_write_uint32(0xbd00, 0x4008608C, 1) # ADCSEQC
        b.mdio_write_bit(0x900A, 7, 1)
        time.sleep(0.5)
        print('ADCSEQC=', hex(b.mdio_read_uint32(0xBD02, 1)))

    def swap_64(self, addr):
        return (b.mdio_read_swap(addr + 3) << 48) | (b.mdio_read_swap(addr + 2) << 32) | (b.mdio_read_swap(addr + 1) << 16) | b.mdio_read_swap(addr)

    def get_host_dual(self):
        dual = ca.GetHostBallMap()
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        dual1 = dual['htx_mapping'][ch1]
        dual2 = dual['htx_mapping'][ch2]
        return [dual1, dual2] 

    def get_all_dsp_api_parameters(self, ca):        
        print('GetHostBallMap', ca.GetHostBallMap())
        print('GetTransceiverMode', ca.GetTransceiverMode())
        # for frame in [dsp.get_ch1_id(), dsp.get_ch2_id()]:
        #     print('frame=', frame)
        #     print('GetOtnMaintenanceSignalConfig', ca.GetOtnMaintenanceSignalConfig(frame))
        #     for direction in range(2):
        #         print('direction=', direction + 1)
        #         print('GetOtuClientTestPatternGeneratorConfig', ca.GetOtuClientTestPatternGeneratorConfig(frame, direction + 1))
        #         print('GetOtuClientTestPatternCheckerConfig', ca.GetOtuClientTestPatternCheckerConfig(frame, direction + 1))

        for dual in self.get_host_dual():
            print('GetHostUnframedTestPatternGeneratorConfig', ca.GetHostUnframedTestPatternGeneratorConfig(dual))

        # print('GetFlexoGroupConfig', ca.GetFlexoGroupConfig())
        # for frame in range(4):
        #     print('frame', ca.GetFlexOMaintenanceSignalConfig(frame))

        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrPulseShaping(lane))

        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrLaneAmplitude(lane))

        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrLaneSkew(lane))

        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrPreEmphasis(lane))

        for hv in range(2):
            print('GetLineIngressSkew', ca.GetLineIngressSkew(hv))
        
        print('GetHostIngressLanePolarity', ca.GetHostIngressLanePolarity())
        print('GetHostEgressLanePolarity', ca.GetHostEgressLanePolarity())
        for lane in range(4):
            print('GetLineEgressLaneMute', ca.GetLineEgressLaneMute(lane))
        print('GetLineIngressFleCdRange', ca.GetLineIngressFleCdRange())

        for dual in self.get_host_dual():
            print('GetHostIngressFilterCoefficients', ca.GetHostIngressFilterCoefficients(2 * dual))
            print('GetHostIngressFilterCoefficients', ca.GetHostIngressFilterCoefficients(2 * dual + 1))

        for lane in range(4):
            print('GetLineIngressAgcConfig', ca.GetLineIngressAgcConfig(lane))
        for lane in range(4):
            print('GetLineIngressLosConfig', ca.GetLineIngressLosConfig(lane))

        print('-----------------')
        return

    def est_ddb_pseudocode_command_sequence(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x9015, 0x1a4) # 420
        # b.mdio_write(0x907c, 0x0)      
        b.MOD_LOPWR = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.h(0x9017, 4)
        b.h(0x9026, 2)
        b.h(0x902b, 2)        
        b.h(0x9073, 1)
        b.h(0x9078, 2)
        b.h(0x907C, 4)
        b.h(0x90EB, 1)
        b.h(0x9062, 1)        
        b.h(0x9017, 4)        
        b.h(0x9014, 2)        
        b.h(0x9020, 4)        
        b.h(0xb011, 4)                 
        b.h(0x9f02, 1)                
        self.get_all_dsp_api_parameters()

        print('GetOtnMaintenanceSignalConfig', ca.GetOtnMaintenanceSignalConfig(0))        
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x237)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 0) # 0:frame A, 1: frame B, 2:C, 3:D 
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 4) # 0x8/2, 0x9c02-9c03:status, 0x9c04-:data

        print('GetLineEgressHighSrPreEmphasis', ca.GetLineEgressHighSrPreEmphasis(0))
        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrPreEmphasis(lane))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x125)
        b.mdio_write(0x9c05, 0x44)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 0) # 0:HI, 1:HQ, 2:VI, 3:VQ 
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 34) # 0x44/2

        print('GetLineIngressFleCdRange', ca.GetLineIngressFleCdRange())
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x139)
        b.mdio_write(0x9c05, 0xC)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 6) # 0xc/2, 0x9c02-9c03:status, 0x9c04-....

        print('GetHostIngressFilterCoefficients', ca.GetHostIngressFilterCoefficients(2))
        for dual in self.get_host_dual():
            print('GetHostIngressFilterCoefficients', ca.GetHostIngressFilterCoefficients(2 * dual))
            print('GetHostIngressFilterCoefficients', ca.GetHostIngressFilterCoefficients(2 * dual + 1))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x113)
        b.mdio_write(0x9c05, 0x10)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 2) # 0~7: host lane
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 8) # 0x8/2

        print('GetHostIngressLanePolarity', ca.GetHostIngressLanePolarity())
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x111)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 4) # 0x8/2

        print('GetHostEgressLanePolarity', ca.GetHostEgressLanePolarity())
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x10d)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)        
        b.mdio_hex(0x9c02, 4) # 0x8/2

        print('GetLineEgressHighSrLaneSkew', ca.GetLineEgressHighSrLaneSkew(1))
        for lane in range(4):
            print('lane', ca.GetLineEgressHighSrLaneSkew(lane))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x11f)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1) # 0:HI, 1:HQ, 2:VI, 3:VQ 
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 4) # 0x8/2

        print('GetLineIngressSkew', ca.GetLineIngressSkew(0))
        for lane in range(2):
            print('lane', ca.GetLineIngressSkew(lane))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x12f)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 0) # 0:POLARIZATION_H, 1:V
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 4) # 0x8/2

        print('GetLineIngressAgcConfig', ca.GetLineIngressAgcConfig(0))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x13d)
        b.mdio_write(0x9c05, 0xc)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 0) # 0:HI, 1:HQ, 2:VI, 3:VQ
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 6) # 0xC/2



        return 
        
        txK = cfg.config['Common']['txK']
        txB = cfg.config['Common']['txB']
        txvoa = Aout(b, 'TX_VOA_DAC')

        b.mdio_write(0x9c02, 0) # TX_VOA ID:0
        # vs = struct.pack('<1f', 7)
        # b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        # b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        # print('9c03=', hex(b.mdio_read(0x9c03)))
        # print('9c04=', hex(b.mdio_read(0x9c04)))
        b.mdio_write(0x9c03, 0)
        b.mdio_write(0x9c04, 0x40e0) # txvoa = 7
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(1)
        b.mdio_write(0x9c02, 8) # MPD_DC_ADC
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f04)        
        time.sleep(1) # wait 1 second
        # print(0x9c00 - 0x9c10) 
        # b.mdio_hex(0x9c03, 3)
        print('dval=', hex(b.mdio_read(0x9c03))) # digital
        print('aval=', b.mdio_read_float(0x9c04, 0))
        print('power=', ddm.get_tx_power_adc(txK, txB))        
        print('txvoa=', txvoa.aval)
        # 0004 001a 0004 1415 44c4  #id=0x1a(26), dval = 4, aval= 0x1415 0x44c4

        b.mdio_write(0x9c02, 0) # TX_VOA ID:0
        # vs = struct.pack('<1f', 6.5)
        # b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        # b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        # print('9c03=', hex(b.mdio_read(0x9c03)))
        # print('9c04=', hex(b.mdio_read(0x9c04)))
        b.mdio_write(0x9c03, 0)
        b.mdio_write(0x9c04, 0x40d0) # txvoa = 6.5
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(1)
        b.mdio_write(0x9c02, 8) # MPD_DC_ADC
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f04)        
        time.sleep(1) # wait 1 second
        # print(0x9c00 - 0x9c10) 
        # b.mdio_hex(0x9c03, 3)
        print('dval=', hex(b.mdio_read(0x9c03))) # digital
        print('aval=', b.mdio_read_float(0x9c04, 0))
        print('power=', ddm.get_tx_power_adc(txK, txB))
        print('txvoa=', txvoa.aval)

        b.mdio_write(0x9c02, 0) # TX_VOA ID:0
        # vs = struct.pack('<1f', 3)
        # b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        # b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        # print('9c03=', hex(b.mdio_read(0x9c03)))
        # print('9c04=', hex(b.mdio_read(0x9c04)))
        b.mdio_write(0x9c03, 0)
        b.mdio_write(0x9c04, 0x4040) # txvoa = 3
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(1)
        b.mdio_write(0x9c02, 8) # MPD_DC_ADC
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f04)        
        time.sleep(1) # wait 1 second
        # print(0x9c00 - 0x9c10) 
        # b.mdio_hex(0x9c03, 3)
        print('dval=', hex(b.mdio_read(0x9c03))) # digital
        print('aval=', b.mdio_read_float(0x9c04, 0))
        print('power=', ddm.get_tx_power_adc(txK, txB))
        print('txvoa=', txvoa.aval)

        b.mdio_write(0x9c02, 0) # TX_VOA ID:0
        # vs = struct.pack('<1f', 0)
        # b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        # b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        # print('9c03=', hex(b.mdio_read(0x9c03)))
        # print('9c04=', hex(b.mdio_read(0x9c04)))
        b.mdio_write(0x9c03, 0)
        b.mdio_write(0x9c04, 0) # txvoa = 0
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(1)
        b.mdio_write(0x9c02, 8) # MPD_DC_ADC
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f04)        
        time.sleep(1) # wait 1 second
        # print(0x9c00 - 0x9c10) 
        # b.mdio_hex(0x9c03, 3)
        print('dval=', hex(b.mdio_read(0x9c03))) # digital
        print('aval=', b.mdio_read_float(0x9c04, 0))
        print('power=', ddm.get_tx_power_adc(txK, txB))
        print('txvoa=', txvoa.aval)

        b.mdio_write(0x9c02, 0) # TX_VOA ID:0
        # vs = struct.pack('<1f', 7)
        # b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        # b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        # print('9c03=', hex(b.mdio_read(0x9c03)))
        # print('9c04=', hex(b.mdio_read(0x9c04)))
        b.mdio_write(0x9c03, 0)
        b.mdio_write(0x9c04, 0x40e0) # txvoa = 7
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(1)
        b.mdio_write(0x9c02, 8) # MPD_DC_ADC
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f04)        
        time.sleep(1) # wait 1 second
        # print(0x9c00 - 0x9c10) 
        # b.mdio_hex(0x9c03, 3)
        print('dval=', hex(b.mdio_read(0x9c03))) # digital
        print('aval=', b.mdio_read_float(0x9c04, 0))
        print('power=', ddm.get_tx_power_adc(txK, txB))        
        print('txvoa=', txvoa.aval)

        return 
        
        dumpDict(ca.GetEthernetAlarms(0, 1))
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x162)
        b.mdio_write(0x9c05, 0x14)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 0) # 1:ingress, frame: 0,   0x101: ingress + frame B
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 2)
        print(['length', b.mdio_read_swap(0x9c02)]) 
        print(['status', b.mdio_read(0x9c03) >> 8 & 0xff])
        print(['info', b.mdio_read(0x9c03) & 0xff])
        print('-----')
        b.mdio_hex(0x9c04, 5)      

        # READ CONFIG
        # GetEthernetPacketTrapConfig
        ca.SetEthernetPacketTrapConfig(0, 1, 0x010203040506, 0xffffffffffff, 0x060504030201, 0xffffffffffff, 0x1, 0xffff) # frame:0, direction:ingress 1, 0x010203040506, 0xffffffffffff, 0x060504030201, 0xffffffffffff, 0x1, 0xffff,
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x199)
        b.mdio_write(0x9c05, 0x28)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 0) # 1:ingress, frame: 0,   0x101: ingress + frame B
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c02, 2)
        print(['length', b.mdio_read_swap(0x9c02)]) 
        print(['status', b.mdio_read(0x9c03) >> 8 & 0xff])
        print(['info', b.mdio_read(0x9c03) & 0xff])
        print('-----')
        b.mdio_hex(0x9c04, 18)      
        dumpDict(ca.GetEthernetPacketTrapConfig(0, 1))
        return

        # SET CONFIG
        # dumpDict(ca.GetEthernetPacketTrapConfig(0, 1))
        # # ca.SetEthernetPacketTrapConfig(0, 1, 0x010203040506, 0xffffffffffff, 0x060504030201, 0xffffffffffff, 0x1, 0xffff) # frame:0, direction:ingress 1, 0x010203040506, 0xffffffffffff, 0x060504030201, 0xffffffffffff, 0x1, 0xffff,
        # # ca.SetEthernetPacketTrapConfig(0, 1, 0, 0xffffffffffff, 0, 0xffffffffffff, 0, 0) # frame:0, direction:ingress 1, 0x010203040506, 0xffffffffffff, 0x060504030201, 0xffffffffffff, 0x1, 0xffff,
        # # dumpDict(ca.GetEthernetPacketTrapConfig(0, 1))
        # b.mdio_write(0x9c03, 0x30)
        # b.mdio_write(0x9c04, 0x198)
        # b.mdio_write(0x9c05, 0x4)
        # b.mdio_write(0x9c06, 0x0)
        # b.mdio_write(0x9c07, 1 << 8 | 0) # 1:ingress, frame: 0
        # b.mdio_write(0x9c08, 0x0506)
        # b.mdio_write(0x9c09, 0x0304)
        # b.mdio_write(0x9c0a, 0x0102)
        # b.mdio_write(0x9c0b, 0x0)

        # b.mdio_write(0x9c0c, 0xffff)
        # b.mdio_write(0x9c0d, 0xffff)
        # b.mdio_write(0x9c0e, 0xffff)
        # b.mdio_write(0x9c0f, 0x0)        
        
        # b.mdio_write(0x9c10, 0x0201)
        # b.mdio_write(0x9c11, 0x0403)
        # b.mdio_write(0x9c12, 0x0605)  
        # b.mdio_write(0x9c13, 0x0)        
        
        # b.mdio_write(0x9c14, 0xffff)
        # b.mdio_write(0x9c15, 0xffff)
        # b.mdio_write(0x9c16, 0xffff)
        # b.mdio_write(0x9c17, 0x0)        
        
        # b.mdio_write(0x9c18, 0x1)
        # b.mdio_write(0x9c19, 0xffff)
        # b.mdio_write(0x9c1a, 0x0)
        # b.mdio_write(0x9c02, 0x02)
        # b.mdio_write(0x9c01, 25)
        # b.mdio_write(0x9c00, 0x0f07)
        # time.sleep(3)
        # dumpDict(ca.GetEthernetPacketTrapConfig(0, 1))
        # return

        # dumpDict(ca.ReadEthernetPacketTrap(0, 1, 0)) # 0:frame A, 1: ingress
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x19A)
        b.mdio_write(0x9c05, 0x108)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 0) # channel: 0, direction: 1        
        b.mdio_write(0x9c08, 0x0) # clear_memory = 0
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        # print(0x9c00-0x9c10)
        b.mdio_hex(0x9c02, 2)
        print(['length', b.mdio_read_swap(0x9c02)]) 
        print(['status', b.mdio_read(0x9c03) >> 8 & 0xff])
        print(['info', b.mdio_read(0x9c03) & 0xff])
        print('-----')
        b.mdio_hex(0x9c04, 2)      
        print(['frame_size', hex(b.mdio_read_swap(0x9c04))]) 
        print(['remaining_bytes', hex(b.mdio_read_swap(0x9c05))]) 
        print('-----')
        b.mdio_hex(0x9c06, 0x80) # 256 byte data
        return

        # ca.GetOtnOhpAlarms(0, 1)
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x161)
        b.mdio_write(0x9c05, 0x10)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 0) # 1:MAP1 (0: HOST, 1: MAP1, 2: MAP2, 3:LINE), frame: 0
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(2)
        print(0x9c00-0x9c10)
        b.mdio_hex(0x9c02, 2) # length, status & info        
        b.mdio_hex(0x9c04, 6)
        return

        # ca.GetEthernetAlarms(0, 2)
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x162)
        b.mdio_write(0x9c05, 0x14)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 2 << 8 | 0) # 2:egress, frame: 0, format: direction << 8 | frame
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(2)
        # print(0x9c00-0x9c10)
        b.mdio_hex(0x9c02, 2)
        b.mdio_hex(0x9c04, 5)
        return

        # Aout(b, 'ABC_VGA_R')
        b.mdio_write(0x9c02, 26) # ABC_VGA_R ID:26
        b.mdio_write(0x9c01, 1)
        b.mdio_write(0x9c00, 0x0f05)
        time.sleep(2)
        b.mdio_hex(0x9c01, 5)
        # 0004 001a 0004 1415 44c4  #id=0x1a(26), dval = 4, aval= 0x1415 0x44c4
        return 

        b.mdio_write(0xb000, 0x8765)
        b.mdio_write(0xb001, 0x4321)
        b.mdio_write(0x9016, 1 << 10) # PM
        time.sleep(1)      

        # dsp.TriggerMonitors()
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x16c)
        b.mdio_write(0x9c05, 0x4)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)

        time.sleep(1)

        # dsp.TriggerMonitors()
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x16c)
        b.mdio_write(0x9c05, 0x4)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)

        # rsp = ca.GetEthernetCounters(0, 1)
        # print(rsp)
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x169)
        b.mdio_write(0x9c05, 0x8C)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 3) # frame: 3, direction: 1
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        #print(0x9c00 - 0x9c80)
        print('Response')
        print(['length', b.mdio_read_swap(0x9c02)]) 
        print(['status', b.mdio_read(0x9c03) >> 8 & 0xff])
        print(['info', b.mdio_read(0x9c03) & 0xff])
        # print('ether_stats_undersize_pkts=',  b.mdio_read_swap(0x9c07) << 48 || b.mdio_read_swap(0x9c06) << 32 || b.mdio_read_swap(0x9c05) << 16 | b.mdio_read_swap(0x9c04))
        print('ether_stats_undersize_pkts=',  self.swap_64(0x9c04 + 0 * 4))
        print('ether_stats_pkts_64_octets=',  self.swap_64(0x9c04 + 1 * 4))
        print('ether_stats_pkts_127_octets=',  self.swap_64(0x9c04 + 2 * 4))
        print('ether_stats_pkts_255_octets=',  self.swap_64(0x9c04 + 3 * 4))
        print('ether_stats_pkts_511_octets=',  self.swap_64(0x9c04 + 4 * 4))
        print('ether_stats_pkts_1023_octets=',  self.swap_64(0x9c04 + 5 * 4))
        print('ether_stats_pkts_1518_octets=',  self.swap_64(0x9c04 + 6 * 4))
        print('ether_stats_pkts_max_octets=',  self.swap_64(0x9c04 + 7 * 4))
        print('ether_stats_pkts_oversize_octets=',  self.swap_64(0x9c04 + 8 * 4))
        print('ether_stats_pkts=',  self.swap_64(0x9c04 + 9 * 4))
        print('ether_stats_otc=',  self.swap_64(0x9c04 + 10 * 4))
        print('ether_stats_boardcast=',  self.swap_64(0x9c04 + 11 * 4))
        print('ether_stats_multicast=',  self.swap_64(0x9c04 + 12 * 4))
        print('ether_stats_jabber=',  self.swap_64(0x9c04 + 13 * 4))
        print('ether_stats_fragment=',  self.swap_64(0x9c04 + 14 * 4))
        print('ether_stats_crc=',  self.swap_64(0x9c04 + 15 * 4))
        print('ether_stats_trap=',  self.swap_64(0x9c04 + 16 * 4))

        # ca.GetLineOpticalChannelMonitorsAll
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x141)
        b.mdio_write(0x9c05, 0xA8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c01, 0x10)
        # print(0x9c01-0x9c55)
        n = b.mdio_read(0x9c01)
        length = b.mdio_read_swap(0x9c02) 
        status = b.mdio_read(0x9c03) >> 8 & 0xff
        info = b.mdio_read(0x9c03) & 0xff
        print('n=', n, 'length=', hex(length), 'status=', hex(status), 'info=', hex(info))
        for i in range(n):
            print(hex(0x9c02 + i), '=', hex(b.mdio_read(0x9c02 + i)))
        print('q_average=', b.mdio_read_swap(0x9c04))
        print('q_min=', b.mdio_read_swap(0x9c05))
        print('q_max=', b.mdio_read_swap(0x9c06))
        print('cd_average=', b.mdio_read_swap(0x9c07))
        aaa = b.mdio_read_swap(0x9c07)
        ccc = (-1 * aaa * 1000 / (1 << 6))
        print(ccc)

        rsp = ca.GetLineOpticalChannelMonitorsAll()
        print(rsp)
        b.mdio_write(0x9016, 0) # PM

        sys.exit(0)

        # ca.GetLineOpticalChannelMonitorsItem
        b.mdio_write(0x9c03, 0xc)
        b.mdio_write(0x9c04, 0x140)
        b.mdio_write(0x9c05, 0xc)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 0x0) # item, 0:q, 1:cd, 2:dgd
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 6)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        b.mdio_hex(0x9c01, 0x10)

        # # ca.GetDisruptionTime()
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x23F)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)

        time.sleep(2)
        # print(0x9c01-0x9c05)
        n = b.mdio_read(0x9c01)        
        length = b.mdio_read_swap(0x9c02) 
        status = b.mdio_read(0x9c03) >> 8 & 0xff
        info = b.mdio_read(0x9c03) & 0xff
        print('n=', n, 'length=', hex(length), 'status=', hex(status), 'info=', hex(info))
        for i in range(n):
            print(hex(0x9c02 + i), '=', hex(b.mdio_read(0x9c02 + i)))
        print('DisruptionTime=', b.mdio_read_swap(0x9c04) | b.mdio_read_swap(0x9c05) << 16)
        sys.exit(0)

        # ca.GetTransceiverMode()
        b.mdio_write(0x9c03, 0x8)
        b.mdio_write(0x9c04, 0x101)
        b.mdio_write(0x9c05, 0x18)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(1)
        # print(0x9c01 - 0x9c0d) 
        n = b.mdio_read(0x9c01)
        length = b.mdio_read_swap(0x9c02) 
        status = b.mdio_read(0x9c03) >> 8 & 0xff
        info = b.mdio_read(0x9c03) & 0xff
        print('n=', n, 'length=', hex(length), 'status=', hex(status), 'info=', hex(info))
        for i in range(n):
            print(hex(0x9c02 + i), '=', hex(b.mdio_read(0x9c02 + i)))
        print('line_fec=', b.mdio_read(0x9c04) >> 8)
        print('pilot_symbol_separation=', b.mdio_read(0x9c04) & 0xff)
        print('line_shaping=', b.mdio_read(0x9c05) >> 8)
        print('iine_modulation=', b.mdio_read(0x9c05) & 0xff)
        print('bcd_mode=', b.mdio_read_swap(0x9c06) | b.mdio_read_swap(0x9c07) << 16)
        print('ltx_osr=', b.mdio_read(0x9c08) >> 8)
        print('lrx_osr=', b.mdio_read(0x9c08) & 0xff)
        print('signal_type_0=', b.mdio_read(0x9c09) >> 8)
        print('signal_type_1=', b.mdio_read(0x9c09) & 0xff)
        print('signal_type_2=', b.mdio_read(0x9c0a) >> 8)
        print('signal_type_3=', b.mdio_read(0x9c0a) & 0xff)
        print('line_mapping_0=', b.mdio_read(0x9c0b) >> 8)
        print('line_mapping_1=', b.mdio_read(0x9c0b) & 0xff)
        print('line_mapping_2=', b.mdio_read(0x9c0c) >> 8)
        print('line_mapping_3=', b.mdio_read(0x9c0c) & 0xff)
        print('host_modulation=', b.mdio_read(0x9c0d) >> 8)
        print('reserved=', b.mdio_read(0x9c0d) & 0xff)
        sys.exit(0)

        # rsp1 = ca.GetOtnAlarms(ch1, 0)
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x15F)
        b.mdio_write(0x9c05, 0xC)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 0) # ingress + frame A
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(2)
        n = b.mdio_read(0x9c01)
        length = b.mdio_read_swap(0x9c02) 
        status = b.mdio_read(0x9c03) >> 8 & 0xff
        info = b.mdio_read(0x9c03) & 0xff
        print('n=', n, 'length=', hex(length), 'status=', hex(status), 'info=', hex(info))
        for i in range(n):
            print(hex(0x9c02 + i), '=', hex(b.mdio_read(0x9c02 + i)))

        # rsp1 = ca.GetOtnAlarms(ch1, 2)
        b.mdio_write(0x9c03, 0xC)
        b.mdio_write(0x9c04, 0x15F)
        b.mdio_write(0x9c05, 0xC)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, 1 << 8 | 2) # ingress + frame C
        b.mdio_write(0x9c08, 0x0)
        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        time.sleep(2)
        n = b.mdio_read(0x9c01)
        length = b.mdio_read_swap(0x9c02) 
        status = b.mdio_read(0x9c03) >> 8 & 0xff
        info = b.mdio_read(0x9c03) & 0xff
        print('n=', n, 'length=', hex(length), 'status=', hex(status), 'info=', hex(info))
        for i in range(n):
            print(hex(0x9c02 + i), '=', hex(b.mdio_read(0x9c02 + i)))

        b.mdio_write(0x9016, 0) # open PM

        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c03, 0) # erase DSP image A
        b.mdio_write(0x9c01, 2)
        b.mdio_write(0x9c00, 0x0f06)
        time.sleep(3)

        b.mdio_write(0x9c02, 0x02)
        b.mdio_write(0x9c03, 0x600) # erase DSP image B
        b.mdio_write(0x9c01, 2)
        b.mdio_write(0x9c00, 0x0f06)
        time.sleep(3)

        # read ITLA cmd
        b.mdio_write(0x9c03, 0x20) # itla register addr, for example, 0x20, 0x21, 0x32
        b.mdio_write(0x9c02, 1)
        b.mdio_write(0x9c01, 2) 
        b.mdio_write(0x9c00, 0x0f09)
        time.sleep(1)
        b.mdio_read(0x9c02) # extra status info 
        b.mdio_read(0x9c03) # return data

        # write itla
        b.mdio_write(0x9c04, 0xff) # value
        b.mdio_write(0x9c03, 0x20) # register addr
        b.mdio_write(0x9c02, 2)
        b.mdio_write(0x9c01, 3)
        b.mdio_write(0x9c00, 0x0f09)

    def func_ddb_wait_dsp_data(self):        
        time.sleep(0.1)
        val  = b.mdio_read(0x9c00)
        val & 0xff00 == 0x0200 or val == 0x0001

    def est_ddb_GetLineSymbolRate(self):
        while not (b.mdio_read(0x9c00) == 0x0001):
            time.sleep(0.001)   

        b.mdio_write(0x9c03,0x8)
        b.mdio_write(0x9c04,0x23c)
        b.mdio_write(0x9c05,0x8)
        b.mdio_write(0x9c06,0x0)

        b.mdio_write(0x9c02, 2)
        b.mdio_write(0x9c01, 5)
        b.mdio_write(0x9c00, 0x0f07)

        while self.func_ddb_wait_dsp_data():
            pass

        resArray = []
        rxlen = b.mdio_read(0x9c01)
        i = 0
        while i < rxlen:
            data = b.mdio_read(0x9c02+i)
            resArray.append(data>>8)
            resArray.append(data & 0xFF)
            i += 1

        response = resArray
        apiResponse = {
            'Length' : (response[0] & 0xFF)|((response[1]<<8) & (0xFF<<8)),
            'Status' : (response[2] & 0xFF),
            'Info' : (response[3] & 0xFF),
            'line_ingress_symbol_rate' : (response[4] & 0xFF)|((response[5]<<8) & (0xFF<<8)),
            'line_egress_symbol_rate' : (response[6] & 0xFF)|((response[7]<<8) & (0xFF<<8)),
        }
        print(apiResponse)

    def est_ddb_ReadRegister(self, addr):
        while not (b.mdio_read(0x9c00) == 0x0001):
            time.sleep(0.001)   

        b.mdio_write(0x9c03, 12)
        b.mdio_write(0x9c04, 0x1E4)
        b.mdio_write(0x9c05, 0x8)
        b.mdio_write(0x9c06, 0x0)
        b.mdio_write(0x9c07, addr & 0xffff) # low 16 byte
        b.mdio_write(0x9c08, addr >> 16 & 0xffff) # high 16 byte
        b.mdio_write(0x9c02, 2)        
        b.mdio_write(0x9c01, 7)
        b.mdio_write(0x9c00, 0x0f07)
        while self.func_ddb_wait_dsp_data():
            pass

        resArray = []
        rxlen = b.mdio_read(0x9c01)
        i = 0
        while i < rxlen:
            data = b.mdio_read(0x9c02+i)
            resArray.append(data>>8)
            resArray.append(data & 0xFF)
            i += 1

        response = resArray
        apiResponse = {
             'Length' : (response[0] & 0xFF)|((response[1]<<8) & (0xFF<<8)),
             'Status' : (response[2] & 0xFF),
             'Info' : (response[3] & 0xFF),
             'value' : (response[4] & 0xFF)|((response[5]<<8) & (0xFF<<8))|((response[6]<<16) & (0xFF<<16))|((response[7]<<24) & (0xFF<<24)),
        }
        print(apiResponse)

    def est_ddb_WriteRegister(self, addr, value):
        while not (b.mdio_read(0x9c00) == 0x0001):
            time.sleep(0.001)   
        b.mdio_write(0x9c03, 0x10)
        b.mdio_write(0x9c04,0x1e3)
        b.mdio_write(0x9c05,0x8)
        b.mdio_write(0x9c06,0x0)
        b.mdio_write(0x9c07, addr & 0xffff)
        b.mdio_write(0x9c08, addr >> 16 & 0xffff)
        b.mdio_write(0x9c09, value & 0xffff)
        b.mdio_write(0x9c0a, value >> 16 & 0xffff)
        b.mdio_write(0x9c02, 2)
        b.mdio_write(0x9c01, 9)
        b.mdio_write(0x9c00, 0x0f07)

        while self.func_ddb_wait_dsp_data():
            pass

        resArray = []
        rxlen = b.mdio_read(0x9c01)
        i = 0
        while i < rxlen:
            data = b.mdio_read(0x9c02+i)
            resArray.append(data>>8)
            resArray.append(data & 0xFF)
            i += 1

        response = resArray
        apiResponse = {
             'Length' : (response[0] & 0xFF)|((response[1]<<8) & (0xFF<<8)),
             'Status' : (response[2] & 0xFF),
             'Info' : (response[3] & 0xFF),
             'status' : (response[4] & 0xFF)|((response[5]<<8) & (0xFF<<8))|((response[6]<<16) & (0xFF<<16))|((response[7]<<24) & (0xFF<<24)),
        }
        print(apiResponse)

    def est_mdio_buffer(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        for i in range(0x30):
            b.mdio_write_nowait(0xB400, 0xA001 + i)
        b.MOD_LOPWR = 1
        print('0xB00C=', hex(b.mdio_read(0xB00C)))
        print('0xB00D=', hex(b.mdio_read(0xB00D)))
        print('0xB00E=', hex(b.mdio_read(0xB00E)))
        print('0xB00F=', hex(b.mdio_read(0xB00F)))
        print(b.mdio_read(0xb050) >> 15 & 1)

    def est_tracetone(self):
        b.mdio_write(0x9072, 0xac00) # auto + 5% + enable
        # b.mdio_write(0x9072, 0xd400) # auto + 10% + enable

    def est_read_0x901e(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        # b.mdio_write(0xb011, 0x7200) # open network generator
        # b.mdio_write(0xb012, 0x7200) # open network checker
        for _ in range(5000):
            print(b.mdio_read(0x901E) >> 3 & 1)
            print(hex(b.mdio_read(0x9294)), hex(b.mdio_read(0x9295)))
            time.sleep(1)

    def est_read_0xb310(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        # b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        b.mdio_write(0xb011, 0x7200) # open network generator
        b.mdio_write(0xb012, 0x7200) # open network checker
        for _ in range(5):
            print(b.mdio_read(0xB310))
            time.sleep(1)

        ddm.tx_power_target = -33.5
        time.sleep(1)
        for _ in range(5):
            print(b.mdio_read(0xB310))
            time.sleep(1)

        b.mdio_write(0xb011, 0x0) # close network generator
        b.mdio_write(0xb012, 0x0) # close network checker
        ddm.tx_power_target = -8

    def est_DisruptionTime(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        for cycle in range(10):
            print('cycle=', cycle)
            b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
            time.sleep(0.1)
            b.mdio_write_bit(0xB013, 0, 0)
            b.mdio_write_bit(0x902f, 6, 1)
            time.sleep(0.5)
            print('0x9300=', b.mdio_read_uint32(0x9300, 1))
            rsp = ca.GetDisruptionTime()
            print(rsp)
            self.assertEqual(b.mdio_read_uint32(0x9300, 1), rsp['disruption_time'])

    def est_otn_line_ingress_alarms(self):
        for cycle in range(10):
            # signal_type = Signal_Type.ST_FLEXO if cycle % 2 == 1 else Signal_Type.ST_OTL
            # print('cycle=', cycle, 'signal_type=', signal_type)
            b.MOD_LOPWR = 1
            time.sleep(1)
            # b.mdio_write(0x9000, signal_type)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0    
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
            stm = ca.GetTransceiverMode()
            print(stm)

            print('module ready')
            time.sleep(1)        
            for i in range(5):
                print('0xB580=', '{:016b}'.format(b.mdio_read(0xB580)))
                self.assertEqual(b.mdio_read(0xB580) >> 13 & 0b111, 0)
                b590 = b.mdio_read(0xB590)                
                print('0xB590=', '{:016b}'.format(b590))
                self.assertEqual(b590 >> 13 & 0b111, 0b101 if i == 0 else 0)
                time.sleep(1)    
            
            print('shutdown')
            b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
            time.sleep(1)             
            for i in range(5):
                print('0xB580=', '{:016b}'.format(b.mdio_read(0xB580)))
                self.assertEqual(b.mdio_read(0xB580) >> 13 & 0b111, 0b101)
                b590 = b.mdio_read(0xB590)                
                print('0xB590=', '{:016b}'.format(b590))
                self.assertEqual(b590 >> 13 & 0b111, 0b101 if i == 0 else 0)
                time.sleep(1)            

            print('open shutdown open')
            b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
            time.sleep(1) 
            b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
            time.sleep(1)
            b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
            time.sleep(1)
            for i in range(5):
                print('0xB580=', '{:016b}'.format(b.mdio_read(0xB580)))
                self.assertEqual(b.mdio_read(0xB580) >> 13 & 0b111, 0)
                b590 = b.mdio_read(0xB590)                
                print('0xB590=', '{:016b}'.format(b590))
                self.assertEqual(b590 >> 13 & 0b111, 0b101 if i == 0 else 0)
                time.sleep(1)            

            print('shutdown')
            b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
            time.sleep(1) 
            for i in range(5):
                print('0xB580=', '{:016b}'.format(b.mdio_read(0xB580)))
                self.assertEqual(b.mdio_read(0xB580) >> 13 & 0b111, 0b101)
                b590 = b.mdio_read(0xB590)                
                print('0xB590=', '{:016b}'.format(b590))
                self.assertEqual(b590 >> 13 & 0b111, 0b101 if i == 0 else 0)
                time.sleep(1)            

            print('open')
            b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
            time.sleep(1)
            for i in range(5):
                print('0xB580=', '{:016b}'.format(b.mdio_read(0xB580)))
                self.assertEqual(b.mdio_read(0xB580) >> 13 & 0b111, 0)
                b590 = b.mdio_read(0xB590)                
                print('0xB590=', '{:016b}'.format(b590))
                self.assertEqual(b590 >> 13 & 0b111, 0)
                time.sleep(1)            

    def est_dynamic_config(self):
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            old_bcd_mode = cfg.config['200G-QPSK']['bcd_mode']
        elif cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:
            old_bcd_mode = cfg.config['16QAM-PS']['bcd_mode']
        b.mdio_write_bit(0x901f, 3, 1) # clear dynamic bcd_mode
        time.sleep(2)
        power_cycle()
        time.sleep(1)
        self.assertEqual((b.mdio_read(0x9015) & 0x3ff) * 100, old_bcd_mode)

        new_bcd_mode = random.randint(100, 200)
        print('new_bcd_mode=', new_bcd_mode)
        b.mdio_write_bitx(0x9015, 9, 0, new_bcd_mode)
        b.mdio_write_bit(0x901f, 2, 1) # save
        time.sleep(2)

        power_cycle()
        b.MOD_LOPWR = 1
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x9015) & 0x3ff, new_bcd_mode)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        self.assertEqual(stm['bcd_mode'], new_bcd_mode * 100)

        b.mdio_write_bit(0x901f, 3, 1) # clear dynamic bcd_mode
        time.sleep(2)
        power_cycle()
        time.sleep(1)
        self.assertEqual((b.mdio_read(0x9015) & 0x3ff) * 100, old_bcd_mode)

    def check_default_mode(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)

        host_ball_map = ca.GetHostBallMap()
        print(host_ball_map)

        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('ch1=', ch1, 'ch2=', ch2)
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            sheet_name = '200G-QPSK'
            self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QPSK) # 4:LM_QPSK
        elif cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:
            sheet_name = '16QAM-PS'
            self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QAM16) # 8:LM_QAM16
        else:
            print('invalid dsp mode')
            self.assertTrue(False)
        print('sheet_name=', sheet_name)

        # check against config table
        self.assertEqual(stm['bcd_mode'], cfg.config[sheet_name]['bcd_mode'])
        self.assertEqual(stm['line_shaping'], cfg.config[sheet_name]['line_shaping'])
        self.assertEqual(stm['line_fec'], cfg.config[sheet_name]['line_fec'])
        self.assertEqual(stm['pilot_symbol_separation'], cfg.config[sheet_name]['pilot_symbol_separation'])
        self.assertEqual(stm['signal_type'][0], cfg.config[sheet_name]['signal_type_0'])
        self.assertEqual(stm['signal_type'][1], cfg.config[sheet_name]['signal_type_1'])
        self.assertEqual(stm['signal_type'][2], cfg.config[sheet_name]['signal_type_2'])
        self.assertEqual(stm['signal_type'][3], cfg.config[sheet_name]['signal_type_3'])
        if stm['signal_type'][0] == 1:
            self.assertEqual(stm['line_mapping'][0], 6)
        elif stm['signal_type'][0] == 2:
            self.assertEqual(stm['line_mapping'][0], 4)
        else:            
            self.assertEqual(stm['line_mapping'][0], cfg.config[sheet_name]['line_mapping_0'])

        if stm['signal_type'][1] == 1:
            self.assertEqual(stm['line_mapping'][1], 6)
        elif stm['signal_type'][1] == 2:
            self.assertEqual(stm['line_mapping'][1], 4)
        else:            
            self.assertEqual(stm['line_mapping'][1], cfg.config[sheet_name]['line_mapping_1'])

        if stm['signal_type'][2] == 1:
            self.assertEqual(stm['line_mapping'][2], 6)
        elif stm['signal_type'][2] == 2:
            self.assertEqual(stm['line_mapping'][2], 4)
        else:            
            self.assertEqual(stm['line_mapping'][2], cfg.config[sheet_name]['line_mapping_2'])

        if stm['signal_type'][3] == 1:
            self.assertEqual(stm['line_mapping'][3], 6)
        elif stm['signal_type'][3] == 2:
            self.assertEqual(stm['line_mapping'][3], 4)
        else:            
            self.assertEqual(stm['line_mapping'][3], cfg.config[sheet_name]['line_mapping_3'])

        self.assertEqual(stm['ltx_osr'], cfg.config[sheet_name]['ltx_osr'])
        self.assertEqual(stm['lrx_osr'], cfg.config[sheet_name]['lrx_osr'])
        self.assertEqual(stm['host_modulation'], cfg.config[sheet_name]['host_modulation'])
        self.assertEqual(stm['line_modulation'], cfg.config[sheet_name]['line_modulation'])

        # check against registers
        self.assertEqual(stm['host_modulation'], b.mdio_read(0x900B) >> 12 & 1)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)

        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        print(bin(b.mdio_read(0x90CF)))
        dual1 = host_ball_map['htx_mapping'][ch1]
        dual2 = host_ball_map['htx_mapping'][ch2]
        print('dual1=', dual1, 'dual2=', dual2)
        self.assertEqual(b.mdio_read(0x90CF), 0b11 << (2 * dual1) | 0b11 << (2 * dual2))

    def est_all_modes(self):

        # ddm.tx_power_target = -7.5
        self.check_default_mode()
        self.est_switch_dsp_mode()
        # self.assertEqual(ddm.tx_power_target, -7.5)
        for cycle in range(3):
            print('cycle=', cycle)
            self.switch_one_mode()
            # self.assertEqual(ddm.tx_power_target, -7.5)
        self.est_2x100GE()
        self.est_400G_16QAM_400GEx1()
        self.est_400G_16QAM_100GEx4()
        self.est_200G_16QAM_PS()
        self.est_200G_QPSK()
        return
        # self.assertEqual(ddm.tx_power_target, -7.5)

    def est_dsp_convergence_time(self):
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT)
        for i in range(3):        
            b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
            time.sleep(1) # time.sleep(1), time.sleep(3), time.sleep(5)
            b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
            time.sleep(1)
            b.mdio_write_bit(0x902F, 6, 1)
            time.sleep(0.05)
            convergence_time = b.mdio_read_uint32(0x9300, 1)
            self.assertEqual(convergence_time, ca.GetDisruptionTime()['disruption_time'])
            print('convergence_time(us)=', convergence_time) # about 20ms, 0.6s

    def est_9005_nrz_0(self):
        for cycle in range(100):
            print('cycle=', cycle)
            power_cycle(1)

            b.MOD_LOPWR = 1
            time.sleep(1)
            print('0x9005=', b.mdio_read(0x9005))
            b.mdio_write_bit(0x900B, 12, Host_Modulation.HM_NRZ)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            stm = ca.GetTransceiverMode()
            print(stm)
            host_ball_map = ca.GetHostBallMap()
            print(host_ball_map)

            b.MOD_LOPWR = 1
            b.mdio_write(0x9005, 0x4)
            print('0x9005=', b.mdio_read(0x9005))
            b.mdio_write_bit(0x900B, 12, Host_Modulation.HM_NRZ)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            stm = ca.GetTransceiverMode()
            print(stm)
            host_ball_map = ca.GetHostBallMap()
            print(host_ball_map)

    def est_9005_nrz_1(self):
        for cycle in range(100):
            print('cycle=', cycle)
            power_cycle(1)
            for ballmap in [1,2,3,4,5,6]:
                b.MOD_LOPWR = 1
                time.sleep(1)
                b.mdio_write(0x9005, ballmap)
                time.sleep(1)
                print('0x9005=', b.mdio_read(0x9005))
                b.mdio_write_bit(0x900B, 12, Host_Modulation.HM_NRZ)
                time.sleep(1)
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
                self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
                stm = ca.GetTransceiverMode()
                print(stm)
                host_ball_map = ca.GetHostBallMap()
                print(host_ball_map)

    def switch_one_mode(self):
        b.MOD_LOPWR = 1
        time.sleep(1)

        # prepare random STM parametes
        if cfg.config['Common']['dsp_version_id'] == 2:
            host_modulation = random.randint(0, 1) # PAM4 OR NRZ for S02 
        else:
            host_modulation = 0
        dsp_mode = random.randint(4, 5)
        if dsp_mode == 4: # QPSK
            print('to 200G-QPSK')
            line_shaping = 0
            bcd_mode = random.randint(160, 180)
            line_modulation = Line_Modulation.LM_QPSK
        elif dsp_mode == 5: # 16QAM
            print('to 200G-16QAM-PS')
            line_shaping = random.randint(21, 23)
            bcd_mode = random.randint(210, 230)
            line_modulation = Line_Modulation.LM_QAM16
        else:
            self.assertTrue(False)
        line_fec = Line_Fec.SDFEC_DC # 1
        pilot_symbol_separation = 20
        signal_type = random.randint(1, 5) # OTU4, FLEXO, 100GE
        print('signal_type=', signal_type)
        if signal_type == 1:
            line_mapping = 6
        elif signal_type == 2:
            line_mapping = 4
        elif signal_type == 3 or signal_type == 4 or signal_type == 5:
            line_mapping = Line_Mapping.GMP_4CP

        # change 2 channels
        ch1 = random.randint(0, 3)
        while True:
            ch2 = random.randint(0, 3)
            if ch2 != ch1:
                break
        b.mdio_write_bit(0x900B, 12, host_modulation)
        b.mdio_write_bitx(0x900B, 11, 8, dsp_mode)
        print('0x900B=', hex(b.mdio_read(0x900B)))
        b.mdio_write(0x9006, ch1 << 8 | ch2)
        print('0x9006=', hex(b.mdio_read(0x9006)))
        b.mdio_write(0x9014, line_fec << 8 | pilot_symbol_separation)
        print('0x9014=', hex(b.mdio_read(0x9014)))
        b.mdio_write(0x9015, line_shaping << 10 | bcd_mode) 
        print('0x9015=', hex(b.mdio_read(0x9015)))

        # change host ball map
        dual = np.array([0,1,2,3])
        np.random.shuffle(dual)
        print('dual=', dual)

        for i in range(4):            
            b.mdio_write_bitx(0x9020 + i, 11, 10, dual[i])
            b.mdio_write_bitx(0x9020 + i, 9, 8, dual[i])
            if i == ch1 or i == ch2:
                b.mdio_write_bitx(0x9020 + i, 7, 4, line_mapping)
                b.mdio_write_bitx(0x9020 + i, 3, 0, signal_type)
            else:
                b.mdio_write_bitx(0x9020 + i, 7, 4, 0)
                b.mdio_write_bitx(0x9020 + i, 3, 0, 0)
        for i in range(4):            
            print(hex(0x9020 + i), hex(b.mdio_read(0x9020 + i)))

        # Go!
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        host_ball_map = ca.GetHostBallMap()
        print(host_ball_map)
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()

        # check against var
        self.assertEqual(stm['line_modulation'], line_modulation)
        self.assertEqual(stm['host_modulation'], host_modulation)
        self.assertEqual(stm['line_fec'], line_fec)
        self.assertEqual(stm['pilot_symbol_separation'], pilot_symbol_separation)
        self.assertEqual(stm['bcd_mode'], bcd_mode * 100)
        self.assertEqual(stm['line_shaping'], line_shaping)
        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        # check against registers
        self.assertEqual(stm['host_modulation'], b.mdio_read(0x900B) >> 12 & 1)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)
        for i in range(4):            
            self.assertEqual(stm['signal_type'][i], b.mdio_read(0x9020 + i) & 0xf)
            self.assertEqual(stm['line_mapping'][i], b.mdio_read(0x9020 + i) >> 4 & 0xf)
            self.assertEqual(host_ball_map['htx_mapping'][i], b.mdio_read(0x9020 + i) >> 8 & 0b11)
            self.assertEqual(host_ball_map['hrx_mapping'][i], b.mdio_read(0x9020 + i) >> 10 & 0b11)

        print(bin(b.mdio_read(0x90CF)))
        dual1 = host_ball_map['htx_mapping'][ch1]
        dual2 = host_ball_map['htx_mapping'][ch2]
        print('dual1=', dual1, 'dual2=', dual2)
        self.assertEqual(b.mdio_read(0x90CF), 0b11 << (2 * dual1) | 0b11 << (2 * dual2))

    def est_2x100GE(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900B, 0x42D) # PAM4 + QPSK
        b.mdio_write(0x9006, 0x2)
        b.mdio_write(0x9014, Line_Fec.SDFEC_DC << 8 | 20) # 0x114, line_fec=1, pilot_symbol_separation = 20
        b.mdio_write(0x9015, 0 << 10 | 170) # 0xAA, line_shaping=0, bcd_mode = 170 * 100
        b.mdio_write(0x9020,  Line_Mapping.GMP_4CP << 4 | Signal_Type.ST_100GEBJLR) # 0x75, Frame A -> dual 0
        b.mdio_write(0x9021, 0x500) # Frame B -> dual 1
        b.mdio_write(0x9022, 0xA << 8 | Line_Mapping.GMP_4CP << 4 | Signal_Type.ST_100GEBJLR) #0xA75, Frame C -> 2
        b.mdio_write(0x9023, 0xF00) # Frame C -> dual 3

        print('0x900B=', hex(b.mdio_read(0x900B)))
        print('0x9006=', hex(b.mdio_read(0x9006)))
        print('0x9014=', hex(b.mdio_read(0x9014)))
        print('0x9015=', hex(b.mdio_read(0x9015)))
        for i in range(4):            
            print(hex(0x9020 + i), hex(b.mdio_read(0x9020 + i)))

        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QPSK) # 4:LM_QPSK
        self.assertEqual(stm['bcd_mode'], (b.mdio_read(0x9015) & 0x3ff) * 100)
        self.assertEqual(stm['line_shaping'], b.mdio_read(0x9015) >> 10)
        self.assertEqual(stm['line_fec'], b.mdio_read(0x9014) >> 8)
        self.assertEqual(stm['pilot_symbol_separation'], b.mdio_read(0x9014) & 0xff)
        self.assertEqual(stm['signal_type'][ch1], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['signal_type'][ch2], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['line_mapping'][ch1], Line_Mapping.GMP_4CP)
        self.assertEqual(stm['line_mapping'][ch2], Line_Mapping.GMP_4CP)
        self.assertEqual(stm['bcd_mode'], 17000)
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['line_fec'], Line_Fec.SDFEC_DC)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        time.sleep(3)

    def est_400G_16QAM_400GEx1(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900b, 0x82d)
        b.mdio_write(0x9014, 0x614)
        b.mdio_write(0x9015, 0x48)
        b.mdio_write(0x9020, 0x066) # Frame A -> dual#0, signal_type:6(400GE)，line_mapping: 6
        b.mdio_write(0x9021, 0x566)
        b.mdio_write(0x9022, 0xa66)
        b.mdio_write(0x9023, 0xf66)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QAM16)
        self.assertEqual(stm['bcd_mode'], 7200)
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['line_fec'], 6)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        self.assertEqual(stm['signal_type'][0], Signal_Type.ST_400GE)
        self.assertEqual(stm['signal_type'][1], Signal_Type.ST_400GE)
        self.assertEqual(stm['signal_type'][2], Signal_Type.ST_400GE)
        self.assertEqual(stm['signal_type'][3], Signal_Type.ST_400GE)
        self.assertEqual(stm['line_mapping'][0], 6)
        self.assertEqual(stm['line_mapping'][1], 6)
        self.assertEqual(stm['line_mapping'][2], 6)
        self.assertEqual(stm['line_mapping'][3], 6)
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        time.sleep(3)

    def est_400G_16QAM_100GEx4(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900b, 0x82d)
        b.mdio_write(0x9014, 0x614)
        b.mdio_write(0x9015, 0x48)
        b.mdio_write(0x9020, 0x075) # Frame A -> dual#0, signal_type:5(100GEBJLR)，line_mapping: 7
        b.mdio_write(0x9021, 0x575)
        b.mdio_write(0x9022, 0xa75)
        b.mdio_write(0x9023, 0xf75)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QAM16)
        self.assertEqual(stm['bcd_mode'], 7200)
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['line_fec'], 6)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        self.assertEqual(stm['signal_type'][0], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['signal_type'][1], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['signal_type'][2], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['signal_type'][3], Signal_Type.ST_100GEBJLR)
        self.assertEqual(stm['line_mapping'][0], 7)
        self.assertEqual(stm['line_mapping'][1], 7)
        self.assertEqual(stm['line_mapping'][2], 7)
        self.assertEqual(stm['line_mapping'][3], 7)
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        time.sleep(3)

    def est_200G_16QAM_PS(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900B, 0x52D)  # PAM4 + 16QAM-PS
        b.mdio_write(0x9014, 0x114)  # line_fec=1, pilot_symbol_separation = 20
        b.mdio_write(0x9015, 0x58DD) # line_shaping=22, bcd_mode = 221 * 100
        b.mdio_write(0x9020, 0x042)  # Frame A -> dual#0, signal_type:2(FlexO)，line_mapping: 4
        b.mdio_write(0x9021, 0x500)
        b.mdio_write(0x9022, 0xA42)   # Frame C -> dual#2, signal_type:2(FlexO)， line_mapping: 4
        b.mdio_write(0x9023, 0xF00)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QAM16)
        self.assertEqual(stm['bcd_mode'], 22100)
        self.assertEqual(stm['line_shaping'], 22)
        self.assertEqual(stm['line_fec'], 1)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        self.assertEqual(stm['signal_type'][0], Signal_Type.ST_FLEXO)
        self.assertEqual(stm['signal_type'][2], Signal_Type.ST_FLEXO)
        self.assertEqual(stm['line_mapping'][0], 4)
        self.assertEqual(stm['line_mapping'][2], 4)
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        time.sleep(3)

    def est_200G_QPSK(self):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x900B, 0x42D)  # PAM4 + 200G-QPSK
        b.mdio_write(0x9014, 0x114)  # line_fec=1, pilot_symbol_separation = 20
        b.mdio_write(0x9015, 0xAA)   # line_shaping=0, bcd_mode = 170 * 100
        b.mdio_write(0x9020, 0x61)   # Frame A -> dual#0, signal_type:1(OTL), line_mapping: 6
        b.mdio_write(0x9021, 0x500)
        b.mdio_write(0x9022, 0xA61)  # Frame C -> dual#2, signal_type:1(OTL), line_mapping: 6
        b.mdio_write(0x9023, 0xF00)
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        stm = ca.GetTransceiverMode()
        print(stm)
        print(bin(b.mdio_read(0x90CF)))
        self.assertEqual(stm['line_modulation'], Line_Modulation.LM_QPSK)
        self.assertEqual(stm['bcd_mode'], 17000)
        self.assertEqual(stm['line_shaping'], 0)
        self.assertEqual(stm['line_fec'], 1)
        self.assertEqual(stm['pilot_symbol_separation'], 20)
        self.assertEqual(stm['signal_type'][0], Signal_Type.ST_OTL)
        self.assertEqual(stm['signal_type'][2], Signal_Type.ST_OTL)
        self.assertEqual(stm['line_mapping'][0], 6)
        self.assertEqual(stm['line_mapping'][2], 6)
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        self.assertNotEqual(b.wait_register(0x9008, 0x3f, 180, 1), Broker.WAIT_REGISTER_TIMEOUT)
        time.sleep(3)

    def est_loopback_4frames(self):
        b.mdio_write(0x9060, 0xf004)
        while b.mdio_read(0xb050) >> 15 & 1 != 1:
            time.sleep(1)
        self.assertEqual(b.mdio_read(0x9060), 0xf004)

        b.mdio_write(0x9060, 0xf001)
        while b.mdio_read(0xb050) >> 15 & 1 != 1:
            time.sleep(1)
        self.assertEqual(b.mdio_read(0x9060), 0xf001)

        b.mdio_write(0x9060, 0x0001)
        while b.mdio_read(0xb050) >> 15 & 1 != 1:
            time.sleep(1)
        self.assertEqual(b.mdio_read(0x9060), 0x0001)

        rsp = ca.GetLoopbackMode(1, 0)
        print(rsp)
        self.assertEqual(rsp['enable'], 0)        
        rsp = ca.GetLoopbackMode(4, 0)
        print(rsp)
        self.assertEqual(rsp['enable'], 0)        

        return

        loopback = Lpbk_Mode.LPBK_HOST_NEAR
        self.assertEqual(b.mdio_read(0x9060) & 0xfff, loopback)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        b.mdio_write(0x9060, 0xf001)
        time.sleep(1)
        while b.mdio_read(0xb050) >> 15 & 1 != 1:
            time.sleep(1)
        rsp = ca.GetLoopbackMode(loopback, 0)
        print(rsp)        
        self.assertEqual(rsp['enable'], 1)        
        rsp = ca.GetLoopbackMode(loopback, 1)
        self.assertEqual(rsp['enable'], 1)
        rsp = ca.GetLoopbackMode(loopback, 2)
        self.assertEqual(rsp['enable'], 1)
        rsp = ca.GetLoopbackMode(loopback, 3)
        self.assertEqual(rsp['enable'], 1)

        b.mdio_write(0x9060, 0x1001)
        time.sleep(1)
        while b.mdio_read(0xb050) >> 15 & 1 != 1:
            time.sleep(1)
        rsp = ca.GetLoopbackMode(loopback, 0)
        print(rsp)        
        self.assertEqual(rsp['enable'], 1)        
        rsp = ca.GetLoopbackMode(loopback, 1)
        self.assertEqual(rsp['enable'], 0)
        rsp = ca.GetLoopbackMode(loopback, 2)
        self.assertEqual(rsp['enable'], 0)
        rsp = ca.GetLoopbackMode(loopback, 3)
        self.assertEqual(rsp['enable'], 0)


    def est_loopback(self):
        self.assertEqual(b.mdio_read(0x9060), Lpbk_Mode.LPBK_HOST_FAR)
        self.assertEqual(b.mdio_read(0x9061), Lpbk_Mode.LPBK_LINE_FAR)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()

        print('Host Far')
        print('0xB012=', b.mdio_read(0xB012))
        loopback = b.mdio_read(0x9060)
        b.mdio_write_bit(0xB012, 10, 1) # set HOST FAR
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready
        print('0xB012=', b.mdio_read(0xB012))
        rsp = ca.GetLoopbackMode(loopback, ch1)
        print(rsp)        
        self.assertEqual(rsp['enable'], 1)
        rsp = ca.GetLoopbackMode(loopback, ch2)
        print(rsp)
        self.assertEqual(rsp['enable'], 1)        
        print('set Host Far OK')
        time.sleep(1)

        b.mdio_write_bit(0xB012, 10, 0) # close HOST FAR
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready
        print('0xB012=', b.mdio_read(0xB012))
        rsp = ca.GetLoopbackMode(loopback, ch1)
        print(rsp)        
        self.assertEqual(rsp['enable'], 0)
        rsp = ca.GetLoopbackMode(loopback, ch2)
        print(rsp)
        self.assertEqual(rsp['enable'], 0)
        print('close Host Far OK')
        time.sleep(1)

        print('Line Far')
        print('0xB014=', b.mdio_read(0xB014))
        loopback = b.mdio_read(0x9061)
        b.mdio_write_bit(0xB014, 10, 1) # set LINE FAR
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready
        print('0xB014=', b.mdio_read(0xB014))
        rsp = ca.GetLoopbackMode(loopback, ch1)
        print(rsp)        
        self.assertEqual(rsp['enable'], 1)
        rsp = ca.GetLoopbackMode(loopback, ch2)
        print(rsp)
        self.assertEqual(rsp['enable'], 1)
        print('set LINE Far OK')
        time.sleep(1)

        b.mdio_write_bit(0xB014, 10, 0) # close LINE FAR
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready
        print('0xB014=', b.mdio_read(0xB014))
        rsp = ca.GetLoopbackMode(loopback, ch1)
        print(rsp)        
        self.assertEqual(rsp['enable'], 0)
        rsp = ca.GetLoopbackMode(loopback, ch2)
        print(rsp)
        self.assertEqual(rsp['enable'], 0)
        print('close LINE Far OK')
        time.sleep(1)

    def est_read_write_dsp_register(self):
        check_module_ready()

        # dsp.cal_force_chkr(val=0)
        b.mdio_write(0xbd00, 2172654236 >> 16)
        b.mdio_write(0xbd01, 2172654236 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | ((199938048+16) << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+16)

        b.mdio_write(0xbd00, 2172654492 >> 16)
        b.mdio_write(0xbd01, 2172654492 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | (0 << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654492) >> 4, 0)

        b.mdio_write(0xbd00, 2172653940 >> 16)
        b.mdio_write(0xbd01, 2172653940 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | (233495534 << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        # self.assertEqual(dsp.read_register(2172653940) >> 4, 233495534)

        # dsp.cal_force(0xf001f)
        b.mdio_write(0xbd00, 2172654236 >> 16)
        b.mdio_write(0xbd01, 2172654236 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | ((199938048+6) << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+6)

        b.mdio_write(0xbd00, 2172654492 >> 16)
        b.mdio_write(0xbd01, 2172654492 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | (0xf001f << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654492) >> 4, 0xf001f)

        b.mdio_write(0xbd00, 2172653940 >> 16)
        b.mdio_write(0xbd01, 2172653940 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        var = b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)
        var = (var & ~0xFFFFFFF0) | (233495534 << 4)
        b.mdio_write(0xbd02, var >> 16)
        b.mdio_write(0xbd03, var & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        # self.assertEqual(dsp.read_register(2172653940) >> 4, 233495534)

        # dsp.cal_force_chkr(val=0)
        # dsp.cal_force(0xf001f)
        # self.assertEqual(dsp.read_register(2172654492) >> 4, 0xf001f)
        # self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+6)
        return

    def est_read_write_dsp_register_without_var(self):
        check_module_ready()

        # dsp.cal_force_chkr(val=0)
        b.mdio_write(0xbd00, 2172654236 >> 16)
        b.mdio_write(0xbd01, 2172654236 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((199938048+16) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((199938048+16) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+16)

        b.mdio_write(0xbd00, 2172654492 >> 16)
        b.mdio_write(0xbd01, 2172654492 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((0) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((0) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654492) >> 4, 0)

        b.mdio_write(0xbd00, 2172653940 >> 16)
        b.mdio_write(0xbd01, 2172653940 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((233495534) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((233495534) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        # self.assertEqual(dsp.read_register(2172653940) >> 4, 233495534)

        # dsp.cal_force(0xf001f)
        b.mdio_write(0xbd00, 2172654236 >> 16)
        b.mdio_write(0xbd01, 2172654236 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((199938048+6) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((199938048+6) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+6)

        b.mdio_write(0xbd00, 2172654492 >> 16)
        b.mdio_write(0xbd01, 2172654492 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((0xf001f) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((0xf001f) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        self.assertEqual(dsp.read_register(2172654492) >> 4, 0xf001f)

        b.mdio_write(0xbd00, 2172653940 >> 16)
        b.mdio_write(0xbd01, 2172653940 & 0xffff)
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 2)) | 1 << 2)
        b.mdio_write(0xbd10, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((233495534) << 4)) >> 16)
        b.mdio_write(0xbd11, (((b.mdio_read(0xbd02) << 16 | b.mdio_read(0xbd03)) & ~0xFFFFFFF0) | ((233495534) << 4)) & 0xffff)
        b.mdio_write(0xbd02, b.mdio_read(0xbd10))
        b.mdio_write(0xbd03, b.mdio_read(0xbd11))
        b.mdio_write(0x902f, (b.mdio_read(0x902f) & ~(1 << 3)) | 1 << 3)
        # self.assertEqual(dsp.read_register(2172653940) >> 4, 233495534)

        # dsp.cal_force_chkr(val=0)
        # dsp.cal_force(0xf001f)
        # self.assertEqual(dsp.read_register(2172654492) >> 4, 0xf001f)
        # self.assertEqual(dsp.read_register(2172654236) >> 4, 199938048+6)
        return

    def est_switch_mode(self):
        check_module_ready()
        # b.mdio_write_bits(0x901d, 0xff, 60) # set avs ratio = 6%
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            line_fec = b.mdio_read(0x9014) >> 8
            self.assertEqual(9, line_fec)
            self.assertEqual(750, b.mdio_read(0x90EA))
            self.assertEqual(120, b.mdio_read(0x901D) & 0xff) # qpsk default avs ratio = 120
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 17000)
            self.assertEqual(stm['line_modulation'], 4) # QPSK
            self.assertEqual(stm['line_fec'], 9)
            self.assertEqual(b.mdio_read(0x90EC), (0x1ff >> 3) & 0b111111) # 0x1ff is default value of 0x91800004 and 0x92000004
            self.assertEqual(b.mdio_read(0x90ED), (0x1ff >> 3) & 0b111111)

            print('0x91800004=', hex(ca.ReadRegister(0x91800004)['value']), hex(b.mdio_read(0x90EC)))
            print('0x92000004=', hex(ca.ReadRegister(0x92000004)['value']), hex(b.mdio_read(0x90ED)))
            self.assertEqual(b.mdio_read(0x90EC), ca.ReadRegister(0x91800004)['value'] >> 3 & 0b111111)
            self.assertEqual(b.mdio_read(0x90ED), ca.ReadRegister(0x92000004)['value'] >> 3 & 0b111111)

            b.mdio_write(0x90EC, 0b000011)
            b.mdio_write(0x90ED, 0b111100)
            time.sleep(1)
            self.assertEqual(0b000011, ca.ReadRegister(0x91800004)['value'] >> 3 & 0b111111)
            self.assertEqual(0b111100, ca.ReadRegister(0x92000004)['value'] >> 3 & 0b111111)

            print('0x8b00013c=', ca.ReadRegister(0x8b00013c)['value'] & 0b11)
            print('0x8b000144=', ca.ReadRegister(0x8b000144)['value'] & 0b1111111)
            print('0x8b000140=', ca.ReadRegister(0x8b000140)['value'] & 0b1111111)
            dsp.enable_ml_api(0, 0, 0x7D) # enable mi
            time.sleep(1)
            print('0x8b00013c=', ca.ReadRegister(0x8b00013c)['value'] & 0b11)
            print('0x8b000144=', ca.ReadRegister(0x8b000144)['value'] & 0b1111111)
            print('0x8b000140=', ca.ReadRegister(0x8b000140)['value'] & 0b1111111)
            self.assertEqual(0, ca.ReadRegister(0x8b00013c)['value'] & 0b11)
            self.assertEqual(0x7d, ca.ReadRegister(0x8b000144)['value'] & 0b1111111)
            self.assertEqual(0x7d, ca.ReadRegister(0x8b000140)['value'] & 0b1111111)

            dsp.enable_ml_api(1, 1, 0x21) # bypass mi
            time.sleep(1)
            print('0x8b00013c=', ca.ReadRegister(0x8b00013c)['value'] & 0b11)
            print('0x8b000144=', ca.ReadRegister(0x8b000144)['value'] & 0b1111111)
            print('0x8b000140=', ca.ReadRegister(0x8b000140)['value'] & 0b1111111)
            self.assertEqual(0b11, ca.ReadRegister(0x8b00013c)['value'] & 0b11)
            self.assertEqual(0x21, ca.ReadRegister(0x8b000144)['value'] & 0b1111111)
            self.assertEqual(0x21, ca.ReadRegister(0x8b000140)['value'] & 0b1111111)

            b.MOD_LOPWR = 1
            time.sleep(1) 
            b.mdio_write_bits(0x900b, 0b1111 << 8, 5 << 8) # to 16QAM
            b.MOD_LOPWR = 0
            check_module_ready()
            self.assertEqual(90, b.mdio_read(0x901D) & 0xff)  # 16QAM avs ratio = 90          
            self.assertEqual(750, b.mdio_read(0x90EA))
            stm = ca.GetTransceiverMode()
            print(stm)           
            self.assertEqual(stm['bcd_mode'], 22100)
            self.assertEqual(stm['line_modulation'], 8) # QAM16
            self.assertEqual(stm['line_shaping'], 22)
            self.assertEqual(stm['line_fec'], 1)     
            self.assertEqual(b.mdio_read(0x90EC), (0x77 >> 3) & 0b111111) # 0x77 is default value of 0x91800004 and 0x92000004
            self.assertEqual(b.mdio_read(0x90ED), (0x77 >> 3) & 0b111111)

            print('0x91800004=', hex(ca.ReadRegister(0x91800004)['value']), hex(b.mdio_read(0x90EC)))
            print('0x92000004=', hex(ca.ReadRegister(0x92000004)['value']), hex(b.mdio_read(0x90ED)))
            self.assertEqual(b.mdio_read(0x90EC), ca.ReadRegister(0x91800004)['value'] >> 3 & 0b111111)
            self.assertEqual(b.mdio_read(0x90ED), ca.ReadRegister(0x92000004)['value'] >> 3 & 0b111111)

            b.mdio_write(0x90EC, 0b000011)
            b.mdio_write(0x90ED, 0b111100)
            time.sleep(1)
            self.assertEqual(0b000011, ca.ReadRegister(0x91800004)['value'] >> 3 & 0b111111)
            self.assertEqual(0b111100, ca.ReadRegister(0x92000004)['value'] >> 3 & 0b111111)

            b.MOD_LOPWR = 1
            time.sleep(1)
            b.mdio_write(0x90EA, 0) # close SetOverrideDefaultConfig(1,x)
            b.mdio_write_bits(0x9015, 0b11111 << 11, 19 << 11) # set line_shaping = 19
            b.MOD_LOPWR = 0
            check_module_ready()
            self.assertEqual(90, b.mdio_read(0x901D) & 0xff)  # 16QAM avs ratio = 90          
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 22100)
            self.assertEqual(stm['line_modulation'], 8) # QAM16
            self.assertEqual(stm['line_shaping'], 19)
            self.assertEqual(stm['line_fec'], 1)

            b.MOD_LOPWR = 1
            time.sleep(1)
            b.mdio_write_bits(0x900b, 0b1111 << 8, 4 << 8) # to QPSK
            b.MOD_LOPWR = 0
            check_module_ready()
            self.assertEqual(120, b.mdio_read(0x901D) & 0xff) # qpsk avs ratio = 120
            self.assertEqual(750, b.mdio_read(0x90EA))
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 17000)
            self.assertEqual(stm['line_modulation'], 4) # QPSK
            self.assertEqual(stm['line_fec'], 9)
            self.assertEqual(stm['line_shaping'], 0)

        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:
            line_shaping = b.mdio_read(0x9015) >> 11
            self.assertEqual(19, line_shaping)
            self.assertEqual(750, b.mdio_read(0x90EA))
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 22100)
            self.assertEqual(stm['line_shaping'], 19)
            self.assertEqual(stm['line_fec'], 1)

            b.MOD_LOPWR = 1
            time.sleep(1)
            b.mdio_write(0x90EA, 0) # close SetOverrideDefaultConfig(1,x)
            b.mdio_write_bits(0x9015, 0b11111 << 11, 15 << 11) # set line_shaping = 15
            b.MOD_LOPWR = 0
            check_module_ready()
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 22100)
            self.assertEqual(stm['line_shaping'], 15)
            self.assertEqual(stm['line_fec'], 1)

            b.MOD_LOPWR = 1
            time.sleep(1)
            b.mdio_write_bits(0x900b, 0b1111 << 8, 4 << 8) # to QPSK
            b.MOD_LOPWR = 0
            check_module_ready()
            self.assertEqual(0, b.mdio_read(0x90EA))
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['bcd_mode'], 17000)
            self.assertEqual(stm['line_fec'], 9)
            self.assertEqual(stm['line_shaping'], 0)

    def est_zte_crc32_divide(self):
        with open('../../Release/v271/chameleon-merged-fw-v271.bin', 'rb') as f:
            bin0 = f.read()
            len0 = len(bin0)
            stream = bin0[0x100:0x200]
            dumpHex('stream:', stream)
            crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))

            stream1 = bin0[0x100:0x180]
            dumpHex('stream1:', stream1)
            stream2 = bin0[0x180:0x200]
            dumpHex('stream2:', stream2)
            crc32a = CRC32(DEFAULT_CRC32_INIT_VALUE, stream1, len(stream1))
            crc32a = CRC32(crc32a, stream2, len(stream2))

            print('crc', hex(crc32), hex(crc32a))
        pass

    def est_mdio_read_timing(self):
        start = time.time()
        for i in range(0, 1000):
            b.mdio_read(0xbd00)
        print((time.time() - start) / 1000)

    def est_mdio_stress(self):
        start = time.time()
        for i in range(0, 1000):
            b.mdio_write_nowait(0xbd00, i)
            self.assertEqual(i, b.mdio_read(0xbd00))
        print((time.time() - start) / 1000)

    def est_hitless_reset(self):
        # b.pin_set('LPW', 1)
        time.sleep(1)
        r900b = b.mdio_read(0x900b)        
        r9006 = b.mdio_read(0x9006)
        r9005 = b.mdio_read(0x9005)
        r9000 = b.mdio_read(0x9000)

        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write_bitx(0x900b, 11, 8, 5)
        b.mdio_write(0x9006, 0x203)
        b.mdio_write(0x9005, 0x6)
        b.mdio_write(0x9000, 0x2)
        target = -900 + -100 * random.randint(0, 10)
        print('target=', target)
        b.mdio_write(0xb410, target)
        channel = 0xa001 + random.randint(0, 760)
        b.mdio_write(0xb400, channel)
        print('channel', hex(channel), hex(b.mdio_read(0xb400)))

        b.mdio_write_bit(0xb010, 8, 1)    # processor reset
        time.sleep(1)
        self.assertEqual(5, b.mdio_read(0x900b) >> 8 & 0xf)
        self.assertEqual(0x203, b.mdio_read(0x9006))
        self.assertEqual(0x6, b.mdio_read(0x9005))
        self.assertEqual(0x2, b.mdio_read(0x9000))
        self.assertEqual(target, ctypes.c_int16(b.mdio_read(0xb410)).value)
        self.assertEqual(channel, b.mdio_read(0xb400))

        b.mdio_write_bit(0xb010, 15, 1)    # sort reset
        time.sleep(1)
        self.assertEqual(r900b, b.mdio_read(0x900b))
        self.assertEqual(r9006, b.mdio_read(0x9006))
        self.assertEqual(r9005, b.mdio_read(0x9005))
        self.assertEqual(r9000, b.mdio_read(0x9000))

        module_hardware_reset()  # hard reset
        time.sleep(1)
        print('b016=', hex(b.mdio_read(0xb016)))
        self.assertEqual(r900b, b.mdio_read(0x900b))
        self.assertEqual(r9006, b.mdio_read(0x9006))
        self.assertEqual(r9005, b.mdio_read(0x9005))
        self.assertEqual(r9000, b.mdio_read(0x9000))

        power_cycle()        # power off
        time.sleep(1)
        print('b016=', hex(b.mdio_read(0xb016)))
        self.assertEqual(r900b, b.mdio_read(0x900b))
        self.assertEqual(r9006, b.mdio_read(0x9006))
        self.assertEqual(r9005, b.mdio_read(0x9005))
        self.assertEqual(r9000, b.mdio_read(0x9000))

    def est_crc32_divide_i363(self):
        arr1 = [0] * 40 + [0, 0, 0, 0x28]
        arr2 = [0] * 40

        crc1_old = CRC32_old(DEFAULT_CRC32_INIT_VALUE_OLD, arr1, len(arr1))
        self.assertEqual(crc1_old, 0x864d7f99)  # i363

        crc2_old = CRC32_old(DEFAULT_CRC32_INIT_VALUE_OLD, arr2, len(arr2))
        crc2_old = CRC32_old(crc2_old, [0, 0, 0, 0x28], 4)
        self.assertEqual(crc1_old, crc2_old)

        crc1 = CRC32(DEFAULT_CRC32_INIT_VALUE, arr1, len(arr1))
        self.assertEqual(crc1, 0x9330ba3f)

        crc2 = CRC32(DEFAULT_CRC32_INIT_VALUE, arr2, len(arr2))
        crc2 = CRC32(crc2, [0, 0, 0, 0x28], 4)
        self.assertEqual(crc2, crc1)

        arr3 = [x for x in range(1, 41)] + [0, 0, 0, 0x28]
        crc3 = CRC32(DEFAULT_CRC32_INIT_VALUE, arr3, len(arr3))
        # self.assertEqual(crc3, 0xbf671ed0) #i363
        self.assertEqual(crc3, 0xcbaa931f)

        arr4 = [x for x in range(1, 41)]
        crc4 = CRC32(DEFAULT_CRC32_INIT_VALUE, arr4, len(arr4))
        crc4 = CRC32(crc4, [0, 0, 0, 0x28], 4)
        self.assertEqual(crc4, crc3)
        return

    def est_crc32_itu_i363(self):
        arr1 = [0] * 40 + [0, 0, 0, 0x28]
        self.assertEqual(CRC32(DEFAULT_CRC32_INIT_VALUE, arr1,
                               len(arr1)), 0x864d7f99)      # 0xFFFFFFFF

        arr2 = [x for x in range(1, 41)] + [0, 0, 0, 0x28]
        crc2 = CRC32(DEFAULT_CRC32_INIT_VALUE, arr2, len(arr2))
        self.assertEqual(crc2, 0xbf671ed0)

        arr = [ord('1'), ord('2'), ord('3'), ord('4'), ord(
            '5'), ord('6'), ord('7'), ord('8'), ord('9')]
        self.assertEqual(CRC32(DEFAULT_CRC32_INIT_VALUE,
                               arr, len(arr)), 0xfc891918)
        return

    def est_mdio_write(self):
        print('b016=', hex(b.mdio_read(0xb016)))
        for case in range(0, 5):
            print('case', case)

            if b.mdio_read(0xb016) == 0x20:  # if module is ready
                # do a mdio_write which need take a long time to finish
                b.mdio_write_wait(0xb011, 0x4200)
            arr = []
            base_addr = 0x9e00
            size = 0x100
            arr = np.random.randint(1, 100, size)
            #dumpHex('arr:', arr)

            for i in range(0, size):
                if i == 0:
                    b.mdio_write_wait(base_addr + i, arr[i])
                else:
                    b.mdio_write(base_addr + i, arr[i])

            for i in range(0, size):
                self.assertEqual(b.mdio_read(base_addr + i), arr[i])
        return

    def est_prbs_200g_qpsk(self):
        check_module_ready()
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)
        dsp.SetOtuClientTestPatternGeneratorConfig(ch1, 1, 7, 0, 1)
        dsp.SetOtuClientTestPatternGeneratorConfig(ch2, 1, 7, 0, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(ch1, 1, 7, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(ch2, 1, 7, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(ch1, 2, 7, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(ch2, 2, 7, 1)

        dsp.TriggerMonitors()
        for i in range(0, 5):
            time.sleep(3)
            dsp.TriggerMonitors()

            cha_egr = dsp.get_error_correction_statistics(0, 2)
            chc_egr = dsp.get_error_correction_statistics(2, 2)
            cha_ingr = dsp.get_error_correction_statistics(0, 1)
            chc_ingr = dsp.get_error_correction_statistics(2, 1)
            cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0, 2)
            chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2, 2)
            cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0, 1)
            chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2, 1)

            print('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                time.strftime("%Y%m%d %H:%M:%S"),
                cha_egr['accum_bit_count'],
                cha_egr['accum_corrected_error_count'],
                chc_egr['accum_bit_count'],
                chc_egr['accum_corrected_error_count'],
                cha_egr['accum_uncorrected_codeword_count'],
                chc_egr['accum_uncorrected_codeword_count'],
                cha_ingr['accum_bit_count'],
                cha_ingr['accum_corrected_error_count'],
                chc_ingr['accum_bit_count'],
                chc_ingr['accum_corrected_error_count'],
                cha_ingr['accum_uncorrected_codeword_count'],
                chc_ingr['accum_uncorrected_codeword_count'],
                cha_egr_prbs['accum_prbs_bit_count'],
                cha_egr_prbs['accum_prbs_error_count'],
                chc_egr_prbs['accum_prbs_bit_count'],
                chc_egr_prbs['accum_prbs_error_count'],
                cha_ingr_prbs['accum_prbs_bit_count'],
                cha_ingr_prbs['accum_prbs_error_count'],
                chc_ingr_prbs['accum_prbs_bit_count'],
                chc_ingr_prbs['accum_prbs_error_count']
            ))
            self.assertTrue(cha_egr['accum_bit_count'] > 0)
            self.assertTrue(chc_egr['accum_bit_count'] > 0)
            self.assertTrue(cha_ingr['accum_bit_count'] > 0)
            self.assertTrue(chc_ingr['accum_bit_count'] > 0)
            self.assertEqual(cha_egr['accum_uncorrected_codeword_count'], 0)
            self.assertEqual(chc_egr['accum_uncorrected_codeword_count'], 0)
            self.assertEqual(chc_egr['accum_uncorrected_codeword_count'], 0)
            self.assertEqual(chc_egr['accum_uncorrected_codeword_count'], 0)
            dsp.TriggerMonitors()

        dsp.SetOtuClientTestPatternGeneratorConfig(ch1, 1, 7, 0, 0)
        dsp.SetOtuClientTestPatternGeneratorConfig(ch2, 1, 7, 0, 0)
        dsp.SetOtuClientTestPatternCheckerConfig(ch1, 1, 7, 0)
        dsp.SetOtuClientTestPatternCheckerConfig(ch2, 1, 7, 0)
        dsp.SetOtuClientTestPatternCheckerConfig(ch1, 2, 7, 0)
        dsp.SetOtuClientTestPatternCheckerConfig(ch2, 2, 7, 0)

    def est_nvr(self):
        # nvr1
        sum = 0
        for addr in range(0x8000, 0x807f):
            sum += b.mdio_read(addr)
        crc = sum % 256
        print('NVR1', crc, b.mdio_read(0x807f))
        self.assertEqual(crc, b.mdio_read(0x807f))

        # nvr2
        sum = 0
        for addr in range(0x8080, 0x80ff):
            sum += b.mdio_read(addr)
        crc = sum % 256
        print('NVR2', crc, b.mdio_read(0x80ff))
        self.assertEqual(crc, b.mdio_read(0x80ff))

        # nvr3
        sum = 0
        for addr in range(0x8100, 0x8180):
            sum += b.mdio_read(addr)
        crc = sum % 256
        print('NVR3', crc, b.mdio_read(0x8180))
        self.assertEqual(crc, b.mdio_read(0x8180))

        # nvr4
        sum = 0
        for addr in range(0x8181, 0x81ff):
            sum += b.mdio_read(addr)
        crc = sum % 256
        print('NVR4', crc, b.mdio_read(0x81ff))
        self.assertEqual(crc, b.mdio_read(0x81ff))

    def est_save_nvr(self):
        # nvr.erase()
        flash.read(0x307000, 0x300)
        nvr.load()
        nvr.show()
        oldNvr = copy.deepcopy(nvr)
        print('backup NVR OK...\n\n')

        print('prepare to modify NVR')
        nvr.data[0x21] = ord('a') #8021
        nvr.data[0x22] = ord('b') #8022
        nvr.data[0x23] = ord('c') #8023
        nvr.data[0x4d] = ord('3') #804d 
        nvr.data[0x4e] = ord('3') #804e
        nvr.data[0x81] = 1
        nvr.data[0x101] = 2
        nvr.data[0x181] = 3
        self.assertEqual(nvr.save(), True)
        print('NVR changed and saved ...\n\n')

        power_cycle(1)
        time.sleep(1)
        flash.read(0x307000, 0x300)
        nvr.load()
        nvr.show()        
        for k, v in enumerate(list(nvr.data)):
            if k in [0x21, 0x22, 0x23, 0x4d, 0x4e, 0x81, 0x101, 0x181]:                
                self.assertNotEqual(oldNvr.data[k], nvr.data[k])
            elif k in [0x7f, 0xff, 0x180, 0x1ff]:
                pass
            else:
                if oldNvr.data[k] != nvr.data[k]:
                    print(k, oldNvr.data[k], nvr.data[k])
                self.assertEqual(oldNvr.data[k], nvr.data[k])
        self.assertNotEqual(oldNvr.crcInfo['crcAccum'], nvr.crcInfo['crcAccum'])   
        print('NVR checked OK ...\n\n')

        print('prepare to restore NVR...')
        nvr.data[0x21] = oldNvr.data[0x21]
        nvr.data[0x22] = oldNvr.data[0x22]
        nvr.data[0x23] = oldNvr.data[0x23]
        nvr.data[0x4d] = oldNvr.data[0x4d] 
        nvr.data[0x4e] = oldNvr.data[0x4e]
        nvr.data[0x81] = oldNvr.data[0x81]
        nvr.data[0x101] = oldNvr.data[0x101]
        nvr.data[0x181] = oldNvr.data[0x181]
        self.assertEqual(nvr.save(), True)
        print('NVR changed and saved ...\n\n')

        power_cycle(1)
        time.sleep(1)
        flash.read(0x307000, 0x300)
        nvr.load()
        nvr.show()        
        for k, v in enumerate(list(nvr.data)):
            self.assertEqual(oldNvr.data[k], nvr.data[k])
        self.assertEqual(oldNvr.crcInfo['crcAccum'], nvr.crcInfo['crcAccum'])   
        print('NVR checked OK ...\n\n')

    def est_save_nvr1(self):
        # nvr.erase()
        # flash.read(0x307000, 0x300)
        nvr.load()
        oldNvr = copy.deepcopy(nvr)
        nvr.show()

        print('prepare to modify NVR')
        nvr.data[0xa8] = 0x12
        nvr.data[0xa9] = 0x5C
        nvr.data[0xaa] = 0xF
        nvr.data[0xab] = 0xA0
        nvr.data[0xac] = 0x1
        nvr.data[0xad] = 0xF4
        nvr.data[0xae] = 0x0
        nvr.data[0xaf] = 0xC8
        self.assertEqual(nvr.save(), True)
        print('NVR changed and saved ...\n\n')

        power_cycle(1)
        time.sleep(1)
        # flash.read(0x307000, 0x300)
        nvr.load()
        nvr.show()        
        for k, v in enumerate(list(nvr.data)):
            if k in [0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf]:                
                # self.assertNotEqual(oldNvr.data[k], nvr.data[k])
                pass
            elif k in [0x7f, 0xff, 0x180, 0x1ff]:
                pass
            else:
                if oldNvr.data[k] != nvr.data[k]:
                    print(k, oldNvr.data[k], nvr.data[k])
                self.assertEqual(oldNvr.data[k], nvr.data[k])
        # self.assertNotEqual(oldNvr.crcInfo['crcAccum'], nvr.crcInfo['crcAccum'])   

        self.assertEqual(b.mdio_read_nvr_uint16(0x80a8), 4700)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80aa), 4000)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80ac), 500)
        self.assertEqual(b.mdio_read_nvr_uint16(0x80ae), 200)
        print('NVR checked OK ...\n\n')

    def est_read_dsp_temperature(self):  
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        for i in range(5000):
            print('module case temp', ddm.case_temp)
            print('0x9091=', hex(b.mdio_read(0x9091)), b.mdio_read(0x9091) / 256, hex(b.mdio_read(0x900F)), b.mdio_read(0x900F) / 256)
            print('0x9093=', hex(b.mdio_read(0x9093)), b.mdio_read(0x9093) / 256, hex(b.mdio_read(0x9011)), b.mdio_read(0x9011) / 256)
            print('')
            time.sleep(1)

    def est_otuc1(self):  
        self.assertEqual(b.mdio_read(0x9000), 2) # signal_type must be OTUC2
        for channels in [0x0002, 0x0203, 0x0102]:
            b.MOD_LOPWR = 1
            time.sleep(1)
            b.mdio_write(0x9006, channels)
            print('get_channels=', dsp.get_channels())

            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 1) # assert the channels are both OTUC2

            b.MOD_LOPWR = 1
            b.mdio_write(0x9062, 0x4) # otuc1
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 0) # assert the channels are both OTUC1

            b.MOD_LOPWR = 1
            b.mdio_write(0x9062, 0x0) # restore to otuc2
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 1) # OTUC2
        
            b.mdio_write(0x9062, 0x4)
            b.mdio_write_bit(0x902F, 5, 1)
            time.sleep(2)
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 0) # OTUC1

            ch1, ch2 = dsp.get_channels()
            # b.mdio_write(0x9062, 0x50) # 0x50 for frame:A+C
            b.mdio_write(0x9062, (1 << (3- ch1) | 1 << (3- ch2)) << 3) 
            print('0x9062=', hex(b.mdio_read(0x9062)))
            b.mdio_write_bit(0x902F, 5, 1)
            time.sleep(2)
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 1) # OTUC2

            b.mdio_write(0x9062, 0x0)
            b.mdio_write_bit(0x902F, 5, 1)
            time.sleep(2)
            rsp = ca.GetFlexoGroupConfig()
            print(rsp)
            for ch in dsp.get_channels():
                self.assertEqual(rsp['channel_sync'][3-ch], 0) # OTUC1

    def est_GetLineOpticalChannelMonitorsAll(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        for cycle in range(5):
            print('cycle=', cycle)
            print('current CD(ps/nm)-0xB800=', b.mdio_read_int32(0xB800, Broker.BIG_ENDIAN, 0x10))
            print('current DGD(ps)-0xB880=', b.mdio_read(0xB880))
            print('Current PDL(db)-0xB940=', b.mdio_read(0xB940) / 10)
            print('Current Q(db)-0xB980=', b.mdio_read(0xB980) / 10)
            print('Current CFO(MHZ)-0xB9C0=', b.mdio_read_int16(0xB9C0))
            print('Current oSNR(db)-0xBA00=', b.mdio_read(0xBA00) / 10)
            print('Current RX X eSNR(db)-0x905C=', b.mdio_read(0x905C) / 10)
            print('Current RX Y eSNR(db)-0x905D=', b.mdio_read(0x905D) / 10)
            print('')

    def est_ddm_tmp(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        print('k=',cfg.config['Common']['rxK'], 'b=', cfg.config['Common']['rxB'])
        for _ in range(100):
            rxpower_real_adc = ddm.get_rx_power_adc(cfg.config['Common']['rxK'], cfg.config['Common']['rxB'])
            print('module_rx_power(dbm)-B4E0=', ddm.rx_power, 'rxpower_real_adc=', rxpower_real_adc)

    def est_ddm(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked

        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + nvr.SN + '-' + log_name + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
        monitor_items = [
            # title, register, is_signed, ratio, min, max
            ('laser_tec_tx_temperature(C)-B340', 0xB340, True, 256, 40, 60), # uint 1/256C
            ('laser_tec_rx_temperature(C)-B380', 0xB380, True, 256, 40, 60),
            ('laser_case_temperature(C)-9094', 0x9094, True, 256, 30, 60), 
            ('laser_rx_power(dbm)-B390', 0xB390, True, 100, 12.5, 19.5), # unit 0.01dbm 
            ('laser_rx_bias_current(mA)-B360', 0xB360, False, 10, 18, 480), # 0xB360/0xB370, unit 0.1mA
            ('laser_rx_bias_tec_current(mA)-90C8', 0x90C8, True, 10, -100, 100), # unit 0.1mA
            ('module_tx_power(dbm)-B4A0', 0xB4A0, True, 100, -12, -3), # 0xB4A0(unit 0.01dbm), 0xB330 (unit 0.01dbm)
            ('module_tx_avg_power(dbm)-B4B0', 0xB4B0, True, 100, -40, -1), 
            ('module_tx_min_power(dbm)-B4C0', 0xB4C0, True, 100, -40, -1), 
            ('module_tx_max_power(dbm)-B4D0', 0xB4D0, True, 100, -40, -1), 

            ('module_rx_power(dbm)-B4E0', 0xB4E0, True, 100, -15, -3), # 0xB4E0(unit 0.01dbm), 0xB350 (unit 0.1uw) 
            ('module_rx_avg_power(dbm)-B4F0', 0xB4F0, True, 100, -40, -1), 
            ('module_rx_min_power(dbm)-B500', 0xB500, True, 100, -40, -1), 
            ('module_rx_max_power(dbm)-B510', 0xB510, True, 100, -40, -1), 

            ('module_case_temperature(C)-B02F', 0xB02F, True, 256, 20, 60), 
            ('module_power_supply(V)-B030', 0xB030, False, 1000, 3.1, 3.6), # 0xB030 (unit 1mv)
            ('module_siop(dbm)-B5CF', 0xB5CF, True, 100, -8, -3), # 0xB5CF (unit 0.01dbm)
            ('dsp_temperature_0(C)', 0x9090, True, 256, 30, 80),
            ('dsp_temperature_1(C)', 0x9091, True, 256, 30, 80),
            ('dsp_temperature_2(C)', 0x9092, True, 256, -999999999, 999999999),
            ('dsp_temperature_3(C)', 0x9093, True, 256, 30, 80),
        ]

        tmp = np.array(monitor_items)
        titles = tmp[:, 0]
        titles = np.concatenate((['Time'], titles, ['errorresult', '\n']))
        log_file.write(','.join([str(i) for i in titles]))

        for i in range(200000000):
            errorresult = 0
            PH_XI_DAC = Aout(b,'PH_XI_DAC').aval

            values = []
            values.append(time.strftime("%Y%m%d %H:%M:%S"))
            errorresult = 0
            for j in range(len(monitor_items)):
                item = monitor_items[j]
                title = item[0]
                addr = item[1]
                is_signed = item[2]
                ratio = item[3]
                limit_min = item[4]
                limit_max = item[5]
                value = ctypes.c_short(b.mdio_read(addr)).value / ratio if is_signed else b.mdio_read(addr) / ratio
                values.append(value)

                if value < limit_min or value > limit_max:
                    print('error', title, hex(addr), value, limit_min, limit_max)
                    errorresult = j + 1

            values.extend([errorresult, '\n'])
            print(i, values)
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            if errorresult > 0:
                log_file.close()
                sys.exit(0)

        log_file.close()

    def est_ddm_old(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0    
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        time.sleep(3)
        for i in range(50):
            b.mdio_write_nowait(0xB400, 0xA001 + i)

        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + nvr.SN + '-' + log_name + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'laser_tec_tx_temperature',
            'laser_tec_rx_temperature',
            'laser_case_temperature',
            'laser_rx_power',
            'laser_rx_bias_current',
            'laser_rx_bias_tec_current',
            'module_tx_power',
            'module_rx_power',
            'module_case_temperature',
            'module_power_supply',
            'module_siop',
            'dsp_temperature_0',
            'dsp_temperature_1',
            'dsp_temperature_2',
            'dsp_temperature_3',
            'errorresult',
            '\n'
        ]]))

        for i in range(200000000):
            errorresult = 0

            PH_XI_DAC = Aout(b,'PH_XI_DAC').aval

            laser_tec_tx_temperature = ctypes.c_short(b.mdio_read(0xb340)).value / 256
            laser_tec_rx_temperature = ctypes.c_short(b.mdio_read(0xB380)).value / 256
            laser_case_temperature = ctypes.c_short(b.mdio_read(0x9094)).value / 256
            laser_rx_power = ctypes.c_short(b.mdio_read(0xB390)).value / 100 #unit 0.01dbm 
            laser_rx_bias_current = b.mdio_read(0xB360) / 10 # 0xB360/0xB370, unit 0.1mA
            laser_rx_bias_tec_current = ctypes.c_short(b.mdio_read(0x90C8)).value / 10 # unit 0.1mA

            module_tx_power = ctypes.c_short(b.mdio_read(0xB4A0)).value / 100 # 0xB4A0(unit 0.01dbm), 0xB330 (unit 0.01dbm)
            module_rx_power = ctypes.c_short(b.mdio_read(0xB4E0)).value / 100 # 0xB4E0(unit 0.01dbm), 0xB350 (unit 0.1uw) 
            module_case_temperature = ctypes.c_short(b.mdio_read(0xB02F)).value / 256
            module_power_supply = b.mdio_read(0xB030) / 1000 # 0xB030 (unit 1mv)
            module_siop = ctypes.c_short(b.mdio_read(0xB5CF)).value / 100  # 0xB5CF (unit 0.01dbm)

            dsp_temperatures_0 = ctypes.c_short(b.mdio_read(0x9090)).value / 256
            dsp_temperatures_1 = ctypes.c_short(b.mdio_read(0x9091)).value / 256
            dsp_temperatures_2 = ctypes.c_short(b.mdio_read(0x9092)).value / 256
            dsp_temperatures_3 = ctypes.c_short(b.mdio_read(0x9093)).value / 256

            if laser_tec_tx_temperature < 40 or laser_tec_tx_temperature > 60:
                errorresult = 1
                print("laser_tec_tx_temperature error")
            if laser_tec_rx_temperature < 40 or laser_tec_rx_temperature > 60:
                errorresult = 2
                print("laser_tec_rx_temperature error")
            if laser_case_temperature < 40 or laser_case_temperature > 60:
                errorresult = 3
                print("laser_case_temperature error")
            if laser_rx_power < 12.5 or laser_rx_power > 19.5:
                errorresult = 4
                print("laser_rx_power error")
            if laser_rx_bias_current < 18 or laser_rx_bias_current > 480:
                errorresult = 5
                print("laser_rx_bias_current error")
            if laser_rx_bias_tec_current < 100 or laser_rx_bias_tec_current > -100:
                errorresult = 6
                print("laser_rx_bias_tec_current error")
            if module_tx_power < -12 or module_tx_power > -3:
                errorresult = 7
                print("module_tx_power error")
            if module_rx_power < -15 or module_rx_power > -3:
                errorresult = 8
                print("module_rx_power error")
            if module_case_temperature < 20 or module_case_temperature > 60:
                errorresult = 9
                print("module_case_temperature error")
            if module_power_supply < 3.1 or module_power_supply > 3.6:
                errorresult = 10
                print("module_power_supply error")
            if module_siop < -8 or module_siop > -3:
                errorresult = 11
                print("module_siop error")
            if dsp_temperatures_0 < 30 or dsp_temperatures_0 > 80:
                errorresult = 12
                print("dsp_temperatures_0 error")
            if dsp_temperatures_1 < 30 or dsp_temperatures_1 > 80:
                errorresult = 13
                print("dsp_temperatures_1 error")
            if dsp_temperatures_3 < 30 or dsp_temperatures_3 > 80:
                errorresult = 15
                print("dsp_temperatures_3 error")

            values = [
                time.strftime("%Y%m%d %H:%M:%S"),
                laser_tec_tx_temperature,
                laser_tec_rx_temperature,
                laser_case_temperature,
                laser_rx_power,
                laser_rx_bias_current,
                laser_rx_bias_tec_current,
                module_tx_power,
                module_rx_power,
                module_case_temperature,
                module_power_supply,
                module_siop,
                dsp_temperatures_0,
                dsp_temperatures_1,
                dsp_temperatures_2,
                dsp_temperatures_3,
                errorresult,
                '\n'
            ]
            print(i, values)
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            # if errorresult > 0:
            #     log_file.close()
            #     sys.exit(0)

        log_file.close()

    def est_prbs_big_loop(self):    
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)
        # set_prbs_big_loop(ch1, ch2, Framer_Gen_Check_Signal_Type.FRAMER_AIS, 1, True)    
        set_prbs_big_loop(ch1, ch2, Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, 1, False)    
        for i in range(5):
            power = itla.power
            print('i=', i, 'power=', power)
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

            print(cha_egr_prbs)
            print(chc_egr_prbs)
            print(cha_ingr_prbs)
            print(chc_ingr_prbs)

        # set_prbs_big_loop(ch1, ch2, Framer_Gen_Check_Signal_Type.FRAMER_AIS, 0, True)
        set_prbs_big_loop(ch1, ch2, Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, 0, False)

    def est_my_prbs(self):    
        b.disable_pm(True)
        check_module_ready()
        wait_dsp_locked(dsp, 200)        
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)

        for i in range(10):
            ca.TriggerMonitors()
            time.sleep(1)
            ca.TriggerMonitors()

            cha_ingr = ca.GetErrorCorrectionStatistics(ch1, 1)
            print('ingress', cha_ingr)

            chc_ingr = ca.GetErrorCorrectionStatistics(ch2, 1)
            print('ingress', chc_ingr)

            cha_egr = ca.GetErrorCorrectionStatistics(ch1, 2)
            print(cha_egr)

            chc_egr = ca.GetErrorCorrectionStatistics(ch2, 2)
            print(chc_egr)

        b.disable_pm(False)

    def est_my_prbs1(self):    
        b.disable_pm(True)
        check_module_ready()        
        b.mdio_write(0xb011, 0x7200) # open network generator
        b.mdio_write(0xb012, 0x7200) # open network checker

        wait_dsp_locked(dsp, 200)        
        ch1 = dsp.get_ch1_id()
        ch2 = dsp.get_ch2_id()
        print('dsp_use_channel:', ch1, ch2)

        for i in range(5):
            ca.TriggerMonitors()
            time.sleep(1)
            ca.TriggerMonitors()

            cha_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 1)
            print(cha_ingr_prbs)
            chc_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 1)
            print(chc_ingr_prbs)

            # cha_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 2)
            # print(cha_egr_prbs)
            # chc_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 2)
            # print(chc_egr_prbs)

        ddm.tx_power_target = -33.5
        print('-------------set tx power------------------')

        time.sleep(1)
        for i in range(5):
            ca.TriggerMonitors()
            time.sleep(1)
            ca.TriggerMonitors()

            cha_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 1)
            print(cha_ingr_prbs)
            chc_ingr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 1)
            print(chc_ingr_prbs)

            # cha_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch1, 2)
            # print(cha_egr_prbs)
            # chc_egr_prbs = ca.GetOtuTestPatternCheckerStatistics(ch2, 2)
            # print(chc_egr_prbs)

        b.disable_pm(False)
        b.mdio_write(0xb011, 0x0) # close network generator
        b.mdio_write(0xb012, 0x0) # close network checker
        ddm.tx_power_target = -8

    def est_flash(self):
        # flash = Flash(b)
        self.assertEqual(flash.id, '016017ff')
        TMP_SECTOR = 2047
        flash.erase_sector(TMP_SECTOR)
        self.assertEqual(flash.status, '00')
        data = secrets.token_bytes(256)
        flash.program(TMP_SECTOR * 16 * 256, data)
        self.assertEqual(flash.status, '00')
        data = ''.join(format(b, '02x') for b in data)
        rb_data = flash.read(TMP_SECTOR * 16 * 256, 256)
        self.assertEqual(data, rb_data)
        flash.erase_sector(TMP_SECTOR)
        self.assertEqual(flash.status, '00')
        pass

    def est_vendor_nvr(self):      
        flash.erase_sector(Flash.VENDOR_NVR_ADDR // Flash.SECTOR_SIZE)
        data = secrets.token_bytes(0x100)
        dumpHex('data=', data)
        flash.program(Flash.VENDOR_NVR_ADDR, data)
        data1 = flash.rb(Flash.VENDOR_NVR_ADDR, 0x100)
        # dumpHex('data1=', data1)
        self.assertEqual(data, data1) 

        power_cycle(1)
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x8400), 0xffff) # vendor data
        clear_user_password()        
        print('0x8400 = ', hex(b.mdio_read(0x8400)))
        self.assertEqual(b.mdio_read(0x8400), 0xffff) # wrong password can not read vendor data
        enter_vendor_password()
        print('0x8400 = ', hex(b.mdio_read(0x8400)))
        self.assertNotEqual(b.mdio_read(0x8400), 0xffff) # vendor password should can read vendor data
        self.assertEqual(b.mdio_read(0x8400), data[0]) 

        power_cycle(1)
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x8400), 0xffff) # vendor data
        clear_user_password()        
        print('0x8400 = ', hex(b.mdio_read(0x8400)))
        self.assertEqual(b.mdio_read(0x8400), 0xffff) # wrong password can not read vendor data
        enter_user_password()
        print('0x8400 = ', hex(b.mdio_read(0x8400)))
        self.assertNotEqual(b.mdio_read(0x8400), 0xffff) # user password should can read vendor data
        self.assertEqual(b.mdio_read(0x8400), data[0]) 

    def est_user_nvr(self):
        for newval in range(201, 250):
            clear_user_password()        
            print('newval=', hex(newval))
            for i in range(128):
                b.mdio_write(0x8000+i, newval)
            for i in range(128):
                b.mdio_write(0x8400+i, newval)
            for i in range(128):
                b.mdio_write(0x8800+i, newval)
            b.mdio_write(0xb004, 0b100011)  # save user nvr
            while (b.mdio_read(0xb004) >> 2 & 0b11) != 0b01:
                pass

            power_cycle(1)
            time.sleep(1)
            enter_user_password()            
            for i in range(128):
                self.assertNotEqual(b.mdio_read(0x8800+i), newval)
            for i in range(128):
                b.mdio_write(0x8800+i, newval)

            b.mdio_write(0xb004, 0b100011)  # save user nvr
            while (b.mdio_read(0xb004) >> 2 & 0b11) != 0b01:
                pass

            power_cycle(1)
            time.sleep(1)
            enter_user_password()            

            for i in range(128):
                self.assertEqual(b.mdio_read(0x8800+i), newval)
            power_cycle(1)
            time.sleep(1)

    def est_user_nvr_basic(self):
        enter_user_password()
        print('old=', hex(b.mdio_read(0x8800)))
        newval = random.randint(1, 50)
        print('new=', hex(newval))
        for i in range(0x100):
            b.mdio_write(0x8800 + i, (i + newval) & 0xff)

        b.mdio_write(0xb004, 0b100011)  # 0x23, save user nvr
        val = b.mdio_read(0xb004)  # bit2~3 will be clear after read
        while (val >> 2 & 0b11) != 0b01:
            print('wait..., b004=', bin(val), val >> 2 & 0b11)
            val = b.mdio_read(0xb004)

        power_cycle(1)
        time.sleep(1)
        enter_user_password()
        for i in range(0x100):
            self.assertEqual(b.mdio_read(0x8800 + i), (i + newval) & 0xff)

    def est_change_user_password(self):
        power_cycle(1)
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x8800), 0xffff)
        enter_user_password()
        self.assertNotEqual(b.mdio_read(0x8800), 0xffff)
        b.mdio_write(0xb002, 0x1111)
        b.mdio_write(0xb003, 0x0000)
        b.mdio_write(0xb004, 0x22) # save new password
        while (b.mdio_read(0xb004) >> 2 & 0b11) != 0b01:
            pass

        power_cycle(1)
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x8800), 0xffff)
        enter_user_password()
        self.assertEqual(b.mdio_read(0x8800), 0xffff)

        b.mdio_write(0xb000, 0x1111)
        b.mdio_write(0xb001, 0x0000)  # enter new password
        while not b.mdio_write_is_ready():
            pass
        self.assertNotEqual(b.mdio_read(0x8800), 0xffff)

        b.mdio_write(0xb002, 0x0101)
        b.mdio_write(0xb003, 0x1100)
        b.mdio_write(0xb004, 0x22) # save default password
        while (b.mdio_read(0xb004) >> 2 & 0b11) != 0b01:
            pass

        power_cycle(1)
        time.sleep(1)
        self.assertEqual(b.mdio_read(0x8800), 0xffff)
        enter_user_password()
        self.assertNotEqual(b.mdio_read(0x8800), 0xffff)


    def est_user_nvr_basic_1(self):
        for i in range(10):
            clear_user_password()
            self.assertEqual(b.mdio_read(0x8800), 0xffff)
            enter_user_password()
            self.assertNotEqual(b.mdio_read(0x8800), 0xffff)

    def est_cfppwr(self):
        vdd = Ain(b, 'DSP_VDD_ADC')
        for i in range(10):
            print('ready to power cycle...', i)
            power_cycle(1)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            # target = -3200
            # print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value, 'target=', target)
            # b.mdio_write(0xb410, target)
            check_module_ready()
            stm = ca.GetTransceiverMode()
            self.assertEqual(stm['bcd_mode'], 22100)  # 16QAM-PS
            for j in range(30):
                cfppwr = b.btn_get_cfppwr()
                print("16QAM-PS, cfppwr=", cfppwr, 'vdd=', vdd.val,
                      'ltc3884=', hex(ltc.read_word(0x21)))
                time.sleep(1)
            wait_dsp_locked(dsp)
            b.MOD_LOPWR = 1
            time.sleep(1)
            while b.mdio_read(0xb016) != 0x2:
                pass

            b.mdio_write(0x900b, 0x405)
            time.sleep(1)
            b.MOD_LOPWR = 0
            check_module_ready()
            stm = ca.GetTransceiverMode()
            self.assertEqual(stm['bcd_mode'], 17000)  # QPSK
            print('switch QPSK mode OK')
            vdd_aval_first = vdd.aval
            for j in range(30):
                cfppwr = b.btn_get_cfppwr()
                print("QPSK, cfppwr=", cfppwr, 'vdd=', vdd.val,
                      'ltc3884=', hex(ltc.read_word(0x21)))
                time.sleep(1)
            self.assertGreaterEqual(vdd_aval_first - vdd.aval, 0.04)
            wait_dsp_locked(dsp)
            print('dsp locked')
            for j in range(30):
                cfppwr = b.btn_get_cfppwr()
                print("QPSK, cfppwr=", cfppwr, 'vdd=', vdd.val,
                      'ltc3884=', hex(ltc.read_word(0x21)))
                time.sleep(1)
            self.assertGreaterEqual(vdd_aval_first - vdd.aval, 0.04)

    def est_command_error(self):
        b.mdio_write(0x9ce0, 0)
        print(bin(b.mdio_read(0x9ce0)))
        b.mdio_write_bits_x(0x9ce0, 0, 5, 0b1111)
        print(bin(b.mdio_read(0x9ce0)))
        return

        for index in range(50):
            print('index=', index)
            power_cycle(1)
            time.sleep(1)
            b.MOD_LOPWR = 1
            time.sleep(1)        
            self.assertEqual(b.mdio_read(0xb016), 0x2)
            self.assertEqual(b.mdio_read(0xb050) >> 14 & 1, 0)
            b.mdio_write(0xb012, 1)
            b.mdio_write_wait_ready(3)            
            self.assertEqual(b.mdio_read(0xb050) >> 14 & 1, 1)
            self.assertEqual(b.mdio_read(0xb054) >> 14 & 1, 1)
            self.assertEqual(b.mdio_read(0xb054) >> 14 & 1, 0)

            b.mdio_write(0x9000, 1)
            b.mdio_write_wait_ready(3)            
            self.assertEqual(b.mdio_read(0xb050) >> 14 & 1, 0)
            self.assertEqual(b.mdio_read(0xb054) >> 14 & 1, 0)

    def est_power_supply_fault_high_vcc(self): # Power Supply Fault
        for index in range(10):
            print('index=', index)
            power_cycle(1)
            time.sleep(2)
            self.assertEqual(b.mdio_read(0xb01e) >> 5 & 1, 0) 
            self.assertEqual(b.mdio_read(0xb024) >> 5 & 1, 0)
            b.voltage = 3.595
            epoch = time.time()
            while b.mdio_read(0xb016) != 0x40:  # fault
                print('b016=', hex(b.mdio_read(0xb016)))
                print('b01e=', hex(b.mdio_read(0xb01e)))            
                if (time.time() - epoch > 30):
                    break
                time.sleep(1)
            self.assertEqual(b.mdio_read(0xb016), 0x40)
            self.assertEqual(b.mdio_read(0xb01e) >> 5 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 5 & 1, 1)
            time.sleep(2)
            self.assertEqual(b.mdio_read(0xb01e) >> 5 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 5 & 1, 0)
            b.voltage = 3.3


    def est_high_temperature_protect_fault(self):
        cfg.load()
        oldCfg = copy.deepcopy(cfg)

        cfg.config['Common']['temp_protect_enable'] = 1
        cfg.config['Common']['max_module_case_temp'] = 10
        cfg.save()
        for index in range(2):
            print('case temp test, index=', index)
            power_cycle(1)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            cfg.load()
            self.assertEqual(cfg.config['Common']['temp_protect_enable'], 1)
            self.assertEqual(cfg.config['Common']['max_module_case_temp'], 10)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            # check_module_ready()
            epoch = time.time()
            while b.mdio_read(0xb016) != 0x40:  # fault
                print('b016=', hex(b.mdio_read(0xb016)), 'b01e=', hex(b.mdio_read(0xb01e)), 'case temp', b.mdio_read(0xB02F) / 256)
                if (time.time() - epoch > 160):
                    break
                time.sleep(1)
            print('b016=', hex(b.mdio_read(0xb016)))
            self.assertEqual(b.mdio_read(0xb016), 0x40)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            self.assertEqual(b.mdio_read(0xb01e) >> 9 & 1, 1) # status
            self.assertEqual(b.mdio_read(0xb024) >> 9 & 1, 1) # latch
            self.assertEqual(b.mdio_read(0xb024) >> 9 & 1, 0)

        cfg.config['Common']['max_module_case_temp'] = oldCfg.config['Common']['max_module_case_temp']
        cfg.config['Common']['max_dsp_junction_temp'] = 10
        cfg.save()
        for index in range(2):
            print('dsp temp test, index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            cfg.load()
            self.assertEqual(cfg.config['Common']['temp_protect_enable'], 1)
            self.assertEqual(cfg.config['Common']['max_dsp_junction_temp'], 10)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            # check_module_ready()
            # b.mdio_write_bit(0x9016,9,1)
            epoch = time.time()
            while b.mdio_read(0xb016) != 0x40:  # fault
                print('b016=', hex(b.mdio_read(0xb016)), 'b01e=', hex(b.mdio_read(0xb01e)), 'dsp temp', b.mdio_read(0x9090) / 256)
                if (time.time() - epoch > 160):
                    break
                time.sleep(1)
            print('b016=', hex(b.mdio_read(0xb016)))                
            self.assertEqual(b.mdio_read(0xb016), 0x40)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            self.assertEqual(b.mdio_read(0xb01e) >> 7 & 1, 1) # status
            self.assertEqual(b.mdio_read(0xb024) >> 7 & 1, 1) # latch
            self.assertEqual(b.mdio_read(0xb024) >> 7 & 1, 0)

        oldCfg.save()
        power_cycle(1)
        time.sleep(1)
        cfg.load()
        self.assertEqual(cfg.config['Common']['temp_protect_enable'], 0)
        self.assertEqual(cfg.config['Common']['max_module_case_temp'], 80)
        self.assertEqual(cfg.config['Common']['max_laser_case_temp'], 85)
        self.assertEqual(cfg.config['Common']['max_dsp_junction_temp'], 105)

    def est_python(self):
        limit = 5
        result = []
        for i in range(limit):
            result.append(i)
        del result[2]
        # result.insert(0, 'abc')
        print(result)
        print(sum(result), max(result), min(result))
        str = '01, 02, ab, cd, ef'
        arr = [x.strip() for x in str.split(',')]
        print(arr)
        arr1 = [int(str, 16) for str in str.split(',')]
        print(arr1)
        bytes_arr = bytearray()
        for str in arr:
           bytes_arr.append(int(str, 16))
        print(bytes_arr)
        return

    def test_mdio_write_stress(self):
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

    def est_timing_module_ready(self):  
        result = []      
        limit = 1
        for index in range(limit):
            print('index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertEqual(b.mdio_read(0x900b) >> 8 & 0b1111, 4) # assert qpsk
            result.append(wait_module_ready(300))
            self.assertEqual(b.mdio_read(0x900b) >> 8 & 0b1111, 4)
            rsp = ca.GetTransceiverMode()
            self.assertEqual(rsp['bcd_mode'], 17000)

        print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))


    def est_avs_timing(self):
        vdd = Ain(b, 'DSP_VDD_ADC')
        limit = 5
        result = []
        for i in range(limit):
            print('ready to power cycle...', i)
            power_cycle(1)
            time.sleep(1)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            # wait_dsp_is_ready()
            check_module_ready()
            epoch_start = time.time()
            for j in range(300):
                print(j, 'vdd=', vdd.val, 'ltc3884=', hex(ltc.read_word(0x21)))
                if b.mdio_read(0x901e) >> 1 & 1:  # avs say good
                    break
                time.sleep(1)
            print(j, 'vdd=', vdd.val, 'ltc3884=', hex(ltc.read_word(0x21)))
            elapsed_time = time.time() - epoch_start
            print('after module ready: {:.3f} s'.format(elapsed_time))
            # sum += elapsed_time
            result.append(elapsed_time)
        print(result)
        print('sum={:.3f}, max={:.3f}, min={:.3f}, avg={:.3f}'.format(
            sum(result), max(result), min(result), sum(result) / limit))

    def est_tx_power_after_ready(self):
        for i in range(1):
            print('index=', i)
            # from_lopwr_to_ready()
            from_txoff_to_ready()
            check_module_ready_nowait("est_tx_power_after_ready")
            for i in range(20):
                real_pwr = ctypes.c_int16(b.mdio_read(0xb4a0)).value
                print(real_pwr, bin(b.mdio_read(0x9008)))

    def est_prg_alarm_fault(self):
        for alarm_source in [1, 2, 3, 4, 10, 11]: # 1, 2, 3, 4, 10, 11
            print('alarm_source=', alarm_source)
            # power_cycle(1)
            time.sleep(1)
            prg_alarm_src = alarm_source # 1:HIPWR_ON, 2:READY, 3:Fault, 4:RX_LOS, 10:Module Write Ready, 11: RX LOF
            b.mdio_write(0xb008, prg_alarm_src)
            b.mdio_write(0xb009, prg_alarm_src)
            b.mdio_write(0xb00a, prg_alarm_src)
            time.sleep(1)
            self.assertEqual(b.mdio_read(0xb008), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb009), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb00a), prg_alarm_src)

            if prg_alarm_src == 1:
                b.MOD_LOPWR = 0
                self.assertNotEqual(wait_module_to_txoff(200), False)
            elif prg_alarm_src == 2:
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                self.assertNotEqual(wait_module_ready(200), False)
            elif prg_alarm_src == 3:
                val = b.mdio_read(0x9013)
                b.mdio_write(0x9013, val + 1)
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                time.sleep(3)
                self.assertEqual(b.mdio_read(0xb018) >> 7 & 1, 1)
                self.assertGreater(b.mdio_read(0xb022), 0)
                self.assertEqual(b.mdio_read(0xb022), 0)
                time.sleep(1)
                self.assertEqual(b.mdio_read(0xb018) >> 7 & 1, 0)
                self.assertTrue(trap_into_fault(10, 0)) # software enter fault
                # self.assertTrue(trap_into_fault(10, 1)) # high vcc
                time.sleep(3)
                self.assertTrue(b.mdio_read(0x9013), val + 1)

                self.assertEqual(b.mdio_read(0xb018) >> 7 & 1, 1)
                self.assertGreater(b.mdio_read(0xb022), 0)
                self.assertEqual(b.mdio_read(0xb022), 0)
                time.sleep(1)
                self.assertEqual(b.mdio_read(0xb018) >> 7 & 1, 0)

            elif prg_alarm_src == 4:
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                self.assertNotEqual(wait_module_ready(200), False)
                b.TX_DIS = 1
                self.assertNotEqual(wait_module_to_lopwr(200), False)
                self.assertEqual(b.RX_LOS, 1)
            elif prg_alarm_src == 10:
                pass
            elif prg_alarm_src == 11:
                b.mdio_write_bit(0xB013, 0, 1) # shutdown TX_VOA
                time.sleep(1)
                self.assertEqual(b.PRG_ALRM1, 1)
                b.mdio_write_bit(0xB013, 0, 0) # open TX_VOA
                time.sleep(1)
                self.assertEqual(b.PRG_ALRM1, 0)
                continue
            else:
                print('invalid prg_alarm_src=', prg_alarm_src)
                self.assertTrue(False)

            self.assertEqual(b.mdio_read(0xb008), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb009), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb00a), prg_alarm_src)
            self.assertEqual(b.PRG_ALRM1, 1)
            self.assertEqual(b.PRG_ALRM2, 1)
            self.assertEqual(b.PRG_ALRM3, 1)

    def est_timing_reset(self):
        print(' start the test of b016 recover time')
        result = []
        for i in range(10):
            b.MOD_RSTn = 0
            time.sleep(2)
            b.MOD_RSTn = 1
            elapse_time = b.wait_register_bit(0xB016, 5, 0, 10, 0)
            self.assertNotEqual(elapse_time, Broker.WAIT_REGISTER_TIMEOUT)
            result.append(elapse_time)
            b.mdio_hex(0x9321)
            # T_Start = time.time()
            # T_Stop = 0
            # while time.time() - T_Start  <  10:
            #     time.sleep(0.1)
            #     # if get_reg_bitval(0xb016,5) == 0:
            #     if (b.mdio_read(0xb016) >> 5 & 1) == 0:
            #         T_Stop = time.time()
            #         break
            # if T_Stop == 0:
            #     print('b016.5 can not become 0 in 10s')
            # B016recovertime = T_Stop - T_Start
            # print('the b016 recover time is :',B016recovertime)
            # testresult.append(B016recovertime)
            time.sleep(5)
        print(result)
        # print('the test is finished')

    def est_evm(self):
        for i in range(100):
            print('0x908e=', b.mdio_read(0x908e), '0x908f=', b.mdio_read(0x908f))
            time.sleep(0.5)

    def est_txpowercheck_after_channelswitch_and_powerset_hhb(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        result = []
        max_channel = itla.channels_count
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        for cycle in range(10):
            b.TX_DIS = 1
            self.assertNotEqual(b.wait_register(0xb016, 8, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to txoff
            print('cycle=', cycle)
            # tx_power_target = random.choice(['-10','-11','-12','-13','-14','-15']) 
            tx_power_target = -10 if cycle % 2 == 0 else -15
            print("set tx_power_target:", tx_power_target)
            ddm.tx_power_target = int(tx_power_target)
            # if cycle % 2 == 0:                
            #     channel = 0xA000 + random.randint(max_channel - 20, max_channel)     
            # else:
            #     channel = 0xA000 + random.randint(1, 20)  
            channel = 0xA000 + random.randint(1, max_channel) 
            print('set channel:', hex(channel))     
            b.mdio_write(0xb400, channel)
            self.assertNotEqual(b.mdio_read(0xb00c), 0xb400)
            time.sleep(1)  
            b.TX_DIS = 0     
            # self.assertNotEqual(b.wait_register_bits(0x9008, 5, 3, 0b111, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
            get_laser_abc_abc_dsp_time(time.time())
            outputpowerlist = []
            errorlist = []
            for i in range(500):
                outputpower = ddm.tx_power
                outputpowerlist.append(outputpower)
                if abs(float(outputpower) - float(tx_power_target)) > 0.3:
                    errorlist.append(outputpower)
                time.sleep(0.001) 

            print('outputpowerlist:',outputpowerlist)
            print('errorlist:',errorlist)
            result.append(0 if len(errorlist) == 0 else 1)
            time.sleep(1)
        print(result)

    def est_timing_prg_alarm1(self):
        power_cycle(1)
        time.sleep(1)
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        while (b.mdio_read(0xb01d) >> 1 & 1) == 0:
            pass
        epoch = time.time()
        print('wait PRG_ALRM1')
        while b.PRG_ALRM1 != 1:
            print(b.mdio_read(0xb016), b.PRG_ALRM1)
            pass
        print(b.mdio_read(0xb016), b.PRG_ALRM1)
        print('prg_alarm1 assert timing=', time.time() - epoch)

    def est_glb_alarm(self):
        # from_lopwr_to_ready()
        # check_module_ready("est_tx_power_after_ready")
        addrs = [0xb028, 0xb029, 0xb02a, 0xb02b, 0xb02c,
                 0xb02d, 0xb057, 0xb230, 0x270, 0x670]
        addrs.extend(range(0xb1e0, 0xb210))
        addrs.extend(range(0xb5a0, 0xb5b0))
        addrs.extend(range(0xb620, 0xb630))
        for addr in addrs:
            b.mdio_write(addr, 0x0)
        b.mdio_write_bit(0xb029, 15, 1)  # close all enable except b029.bit15

        time.sleep(1)
        self.assertEqual(b.GLB_ALRMn, 1)  # no alarm
        self.assertEqual(b.mdio_read(0xb018) >> 15, 0)

        b.TX_DIS = 1  # make a RX_LOS
        time.sleep(1)
        self.assertEqual(b.RX_LOS, 1)
        # self.assertTrue(is_TxOff_MSA())
        b.mdio_write_bit(0xb029, 5, 1)  # enable RX_LOS

        time.sleep(0.15)
        self.assertEqual(b.mdio_read(0xb018) >> 15, 1)
        self.assertEqual(b.GLB_ALRMn, 0)

    def est_hardware_reset(self):
        for i in range(10):
            module_hardware_reset()
            time.sleep(5)
            check_module_ready("Hardware_reset")

    def est_software_reset(self):
        for i in range(500):
            b.mdio_write_bit(0xb010, 15, 0)
            time.sleep(5)
            check_module_ready("soft_reset")

    def est_software_low_power(self):
        for i in range(50):
            print('index=', i)
            b.mdio_write_bit(0xb010, 14, 1)
            print("After lower power ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.01)
            b.mdio_write_bit(0xb010, 14, 0)
            check_module_ready("soft_low_power")
            time.sleep(2)
            sys.exit(0)

    def est_GetLineOpticalChannelMonitorsAll(self):
        b.mdio_write(0x906A, 0)  # disable PM
        ca.ControlTask(26, 1, [0]*4)
        ca.ControlTask(27, 1, [0]*4)
        ca.ControlTask(28, 1, [0]*4)
        ca.ControlTask(31, 1, [0]*4)

        ca.SetOpticalMonitorTriggerSource(0, 0)
        #dsp.SetOpticalMonitorTriggerSource(1, 1)
        #rsp = dsp.get_OpticalMonitorTriggerSource()
        rsp = ca.GetOpticalMonitorTriggerSource()
        print(rsp)
        for index in range(0, 5):
            ca.TriggerMonitors()
            # rsp = dsp.get_LineOpticalChannelMonitorsAll()
            rsp = ca.GetLineOpticalChannelMonitorsAll()
            # print(rsp)
            print(rsp['cd_average'], rsp['dgd_average'], rsp['pdl_average'],
                  rsp['q_average'], rsp['cfo_average'], rsp['osnr_average'])
            print(rsp['cd_min'], rsp['dgd_min'], rsp['pdl_min'],
                  rsp['q_min'], rsp['cfo_min'], rsp['osnr_min'])
            print(rsp['cd_max'], rsp['dgd_max'], rsp['pdl_max'],
                  rsp['q_max'], rsp['cfo_max'], rsp['osnr_max'])
            # print(rsp['rx_angle_max_h'], rsp['mer_max'])
            print("\n")
            time.sleep(3)
        b.mdio_write(0x906A, 1)  # enable PM

    def est_hardware_low_power(self):
        for i in range(500):
            print('index=', i)
            from_lopwr_to_ready()
            check_module_ready("hardware_low_power")
            time.sleep(2)

    def est_software_tx_off(self):
        for i in range(100):
            print('index=', i)
            b.mdio_write_bit(0xb010, 13, 1)
            time.sleep(0.1)
            print("After tx off ,the current status is: ",
                  hex(b.mdio_read(0xb016)))
            self.assertEqual(b.mdio_read(0xb016), 0x8)
            b.mdio_write_bit(0xb010, 13, 0)
            check_module_ready("tx_off")
            self.assertEqual(b.mdio_read(0xb016), 0x20)
            print(ddm.tx_power)
            time.sleep(1)

    def est_avoid_overshoot(self):
        for i in range(10):
            check_module_ready()
            print('index=', i)
            epoch = time.time()
            b.mdio_write_bit(0x905f, 1, 1)
            while ddm.tx_power > -39:
                pass
            print('time=', time.time() - epoch)
            apc.service = 1
            time.sleep(1)

    def estbugtxPower(self):
        orival = b.mdio_read(0xb410)
        # secval = b.mdio_write(0xb410,0xfc17)
        b.mdio_write(0xb410, 0xfc17)
        for i in range(10):
            secval = b.mdio_read(0xb4a0)
            begval = time.time()
            print(begval)
            if int(secval) == 64535:
                runtime = time.time()
                print(runtime)
                print(int(runtime-begval))
                break
            else:
                runtime = time.time()
                print(runtime)
                print(int(runtime-begval))

    def estServiceSwitch(self):
        for i in range(20):
            b.pin_set('LPW', 1)
            time.sleep(1)
            b.mdio_write(0x900B, 0xf00)
            b.pin_set('LPW', 0)
            check_module_ready()
            wait_dsp_locked(dsp)
            zr_ber()
            b.pin_set('LPW', 1)
            time.sleep(1)
            b.mdio_write(0x900B, 0x400)
            b.pin_set('LPW', 0)
            check_module_ready()
            wait_dsp_locked(dsp)
            ber()

    @classmethod
    def tearDownClass(cls):
        pass

    def est_905f(self):
        txK = cfg.config['Common']['txK']
        txB = cfg.config['Common']['txB']
        check_module_ready()                
        b.mdio_write_bit(0x905f, 1, 1)
        for i in range(500):
            print('txpower=', ddm.tx_power, 'txpower_adc=', ddm.get_tx_power_adc(txK, txB))        

    def est_switch_channel(self):
        if b.mdio_read(0xb016) == 2:
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
        check_module_ready()        
        # self.assertNotEqual(wait_dsp_locked(dsp, 200), False)
        stat = []
        count = itla.channels_count
        count = 22
        print('channel count=', count)
        try:      
            for i in range(21, count):
                epoch = time.time()
                print('switch to channel=', (0xa001 + i) & 0b1111111111)
                b.mdio_write(0xb400, 0xa001 + i)
                # for j in range(20):
                #     print('before 9008=', bin(b.mdio_read(0x9008) >> 3 & 0b111))
                #     time.sleep(1)
                self.assertEqual(b.mdio_read(0xb400), 0xa001 + i)
                # self.assertNotEqual(wait_9008_ready(), False)    
                self.assertNotEqual(wait_abc_locked(abc, 200), False)                              
                consume_time = time.time() - epoch
                print('consume_time={:.3f}'.format(consume_time))
                stat.append(consume_time) 
                # print('frequency = {}.{} THZ \n'.format(b.mdio_read(0xb450), b.mdio_read(0xb460)))
                expect_mhz = itla.min_frequency + i * 6.25 * 1000
                real_mhz = b.mdio_read(0xb450) * 1000000 + b.mdio_read(0xb460) / 20 * 1000
                # self.assertEqual(expect_mhz - real_mhz)
                self.assertLessEqual(abs(expect_mhz - real_mhz), 50)
                print('9008=', bin(b.mdio_read(0x9008) >> 3 & 0b111))
                self.assertNotEqual(wait_txpower_steady(), False)
                # for j in range(200):
                #     print('9008=', bin(b.mdio_read(0x9008) >> 3 & 0b111))
                #     time.sleep(1)

        except:
            print('test failed!')
            pass        

        if len(stat) != 0:
            print(stat)
            print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(stat), min(stat), sum(stat) / len(stat)))

    def est_rx_power(self):
        rxK = cfg.config['Common']['rxK']
        rxB = cfg.config['Common']['rxB']
        txvoa = Aout(b, 'TX_VOA_DAC')
        txpwr = Ain(b, 'MPD_DC_ADC')
        rxpwr = Ain(b, 'RX_MPD_ADC')
        tx_power_target = ddm.tx_power_target
        if b.mdio_read(0xb016) == 0x8:
            b.TX_DIS = 0
        print('tx_power_target=', tx_power_target)
        for i in range(100):            
            check_module_ready()        
            self.assertLessEqual(abs(ddm.tx_power - tx_power_target), 0.3)
            b.TX_DIS = 1
            while b.mdio_read(0xb016) != 0x8:
                pass

            rxpwr_kb = rxK * rxpwr.dval + rxB
            self.assertLessEqual(rxpwr_kb, -30)
            # self.assertLessEqual(ddm.rx_power, -39) # too slow
            print('rx power=', ddm.rx_power)
            b.TX_DIS = 0      
        return

    def est_power_meter(self):
        txvoa = Aout(b, 'TX_VOA_DAC')
        txpwr = Ain(b, 'MPD_DC_ADC')
        rxpwr = Ain(b, 'RX_MPD_ADC')
        check_module_ready()        
        # apc.service = 0
        b.mdio_write(0x907b, 0)
        time.sleep(3)
        print('txvoa=', txvoa.aval, 'txadc=', txpwr.aval, 'txpwr=', ddm.tx_power)
        txvoa.aval = 7 # shutdown
        epoch = time.time()
        for i in range(100):
            pwvalue = n74A.get_power_value()
            print('txvoa=', txvoa.aval, 'txadc=', txpwr.aval, 'txpwr=', ddm.tx_power, 'pmeter=', pwvalue)
            if pwvalue < -39:
                break
        print('timing=', time.time() - epoch)
        return

    def est_tx_dis_with_oscilloscope(self):
        txvoa = Aout(b, 'TX_VOA_DAC')
        txpwr = Ain(b, 'MPD_DC_ADC')
        rxpwr = Ain(b, 'RX_MPD_ADC')
        pin = DPin(b, 'CLK_SEC')
        check_module_ready()        
        # apc.service = 0
        b.mdio_write(0x907b, 0)
        time.sleep(3)
        print('txvoa=', txvoa.aval, 'txadc=', txpwr.aval, 'txpwr=', ddm.tx_power, 'rxadc=', rxpwr.aval, 'rxpwr=', ddm.rx_power)
        self.assertEqual(pin.state, 0)
        pin.state = 1
        txvoa.aval = 7 # shutdown
        return

    def est_timing_lowpwr(self):
        check_module_ready()     
        time.sleep(3)   
        b.MOD_LOPWR = 1
        epoch = time.time()
        while(True):
            cfppwr = b.cfppwr
            if cfppwr < 2:
                break
        print('timing=', time.time() - epoch)
        return

    def est_timing_nvr_8073(self):
        mdio_read_timing = get_mdio_read_timing(10)
        print(mdio_read_timing)
        return

    def est_network_prbs(self):
        b.mdio_write(0xb011,0x200) # disable generator
        b.mdio_write(0xb012,0x200) # disable checker

        b.mdio_write(0xb012, 0x7200) # enable checker
        time.sleep(3)
        rsp = ca.GetOtuTestPatternCheckerStatistics(0, 1)
        print(rsp)
        self.assertGreater(rsp['accum_prbs_bit_count'], 0)
        self.assertGreater(rsp['accum_prbs_error_count'], 0) # has bit error
        self.assertGreater(b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN), 0)
        self.assertGreater(b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN), 0) # has bit error

        b.mdio_write(0xb011,0x200)  # disable generator first
        b.mdio_write(0xb011, 0x7200) # enable generator checker with right pattern
        time.sleep(3)
        rsp = ca.GetOtuTestPatternCheckerStatistics(0, 1)
        print(rsp)
        self.assertGreater(rsp['accum_prbs_bit_count'], 0)
        self.assertEqual(rsp['accum_prbs_error_count'], 0) # no bit error
        self.assertGreater(b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN), 0)
        self.assertEqual(b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN), 0) # no bit error

        b.mdio_write(0xb011,0x200)
        b.mdio_write(0xb011,0x4200) # enable generator checker with wrong pattern
        time.sleep(3)
        rsp = ca.GetOtuTestPatternCheckerStatistics(0, 1)
        print(rsp)
        self.assertGreater(rsp['accum_prbs_bit_count'], 0)
        self.assertGreater(rsp['accum_prbs_error_count'], 0) # has bit error
        self.assertGreater(b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN), 0)
        self.assertGreater(b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN), 0) # has bit error

        b.mdio_write(0xb011,0x200)
        b.mdio_write(0xb011, 0x7200)
        time.sleep(3)
        rsp = ca.GetOtuTestPatternCheckerStatistics(0, 1)
        print(rsp)
        self.assertGreater(rsp['accum_prbs_bit_count'], 0)
        self.assertEqual(rsp['accum_prbs_error_count'], 0) # no bit error
        self.assertGreater(b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN), 0)
        self.assertEqual(b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN), 0) # no bit error

        b.mdio_write(0xb011,0x200) # disable generator
        b.mdio_write(0xb012,0x200) # disable checker

    def est_modify_config(self):
        if cfg.config['Common']['dsp_mode'] == Canopus.DSP_MODE_200G_QPSK:
            print('old line_fec', cfg.config['200G-QPSK']['line_fec'])
            print('old avs_ratio', cfg.config['200G-QPSK']['avs_ratio'])
            # cfg.config['200G-QPSK']['line_fec'] = 9
            # cfg.config['200G-QPSK']['avs_ratio'] = 90
            cfg.config['200G-QPSK']['line_fec'] = 1
            cfg.config['200G-QPSK']['avs_ratio'] = 35
            cfg.save()
            power_cycle(1)
            time.sleep(1)
            cfg.load()
            # self.assertEqual(cfg.config['200G-QPSK']['line_fec'], 9)
            # self.assertEqual(cfg.config['200G-QPSK']['avs_ratio'], 90)
            self.assertEqual(cfg.config['200G-QPSK']['line_fec'], 1)
            self.assertEqual(cfg.config['200G-QPSK']['avs_ratio'], 35)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            check_module_ready()
            stm = ca.GetTransceiverMode()
            print(stm)
            self.assertEqual(stm['line_modulation'], 4)
            # self.assertEqual(stm['line_fec'], 9)
            self.assertEqual(stm['line_fec'], 1)
        return        

    def est_zte_network_ber(self):
        check_module_ready()
        b.mdio_write(0x9f02, 0) # close PRBS
        time.sleep(0.5)
        b.mdio_write(0x9f02, 0x4080) # enable PRBS
        time.sleep(0.5)
        b.mdio_write(0x9f02, 0) #close PRBS
        time.sleep(0.5)
        for i in range(50):
            print(b.mdio_read_uint64(0x9030, 0))
            rsp = ca.GetErrorCorrectionStatistics(0, 2)
            print(rsp)
            time.sleep(1)
    
    def est_xxx(self):
        with open('../../Release/flash_image_normal_v0_17_4_1_N.bin', 'rb') as f:
            dsp_str = f.read()
            print('origin Size={} bytes \n'.format(len(dsp_str)))        
        # dsp_len = len(dsp_str)
        # tail_len = dsp_len % 256
        # if tail_len != 0:
        #     tail_padding = b'\x00' * (256 - tail_len)
        #     dsp_str = dsp_str + tail_padding
        #     print('Can not div 256 and adjust its len,', dsp_len, 256 - tail_len, len(dsp_str), '\n')            
                
        # crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, dsp_str, len(dsp_str))   
        # print('len=0x{:x}, crc32=0x{:x}'.format(len(dsp_str), crc32))     
        stream = bytearray()        
        stream.extend(dsp_str[0:0x60000])
        with open('../../Release/bad_fw_0x60000.bin', 'wb') as f:
            f.write(stream)        


    def est_export_flash_from_module(self):
        # export main FW code
        with open('../tmp/{}-main-image-A.bin'.format(nvr.SN), 'wb') as f:
            for i in range(0, 0x200): # 0x1e0 (120k,includeing code+key1+key2), 0x200
                print(hex(i))
                arr = flash.mem_read(i * 0x100, 0x100 // 2)
                f.write(arr)     

        with open('../tmp/{}-main-image-B.bin'.format(nvr.SN), 'wb') as f:
            for i in range(0, 0x200): # 0x1e0, 0x200
                print(hex(i))
                arr = flash.mem_read(0x20000 + i * 0x100, 0x100 // 2)
                f.write(arr)     

        # export slave FW code
        with open('../tmp/{}-slave-image-A.bin'.format(nvr.SN), 'wb') as f:
            for i in range(0, 0x5): # 0x1e0 (120k,includeing code+key1+key2), 0x200
                print(hex(i))
                arr = imc.mem_read(i * 0x100, 0x100 // 2)
                f.write(arr)     

        with open('../tmp/{}-slave-image-B.bin'.format(nvr.SN), 'wb') as f:
            for i in range(0, 0x5): # 0x1e0, 0x200
                print(hex(i))
                arr = imc.mem_read(0x20000 + i * 0x100, 0x100 // 2)
                f.write(arr)     

    def est_te_registers_1(self):
        check_module_ready()   
        wait_dsp_locked(dsp)   
        for i in range(10):
            print('Network RX TOTAL uncorrect count(0x9064)=', b.mdio_read_uint64(0x9064, Broker.BIG_ENDIAN))
            print('Host interface#0 TOTAL uncorrect count(0x9272)=', b.mdio_read_uint32(0x9272, Broker.BIG_ENDIAN))
            print('Host interface#1 TOTAL uncorrect count(0x9274)=', b.mdio_read_uint32(0x9274, Broker.BIG_ENDIAN))

        sys.exit(0)
        b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        b.mdio_write(0xb012, 0x7200) # open network checker
        self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready

        # time.sleep(1)
        for i in range(0, 100):
            print('private Network PRBS accum_prbs_error_count(0xb5d4)=', b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN), 'valid=', b.mdio_read(0x901e) >> 4 & 1)
            resp1 = ca.GetOtuTestPatternCheckerStatistics(0, 1)
            resp2 = ca.GetOtuTestPatternCheckerStatistics(2, 1)
            print(resp1['accum_prbs_error_count'], resp2['accum_prbs_error_count'], resp1['accum_prbs_error_count'] + resp2['accum_prbs_error_count'])
            # time.sleep(0.01)

    def est_te_registers_2(self):
        check_module_ready()   
        wait_dsp_locked(dsp)   
        b.mdio_write(0xb014, 0x70e0) # enable host unframe PRBS
        for cycle in range(3):
            print('clear host unframed prbs data, cycle=', cycle)
            b.mdio_write_bit(0x901F, 1, 1) # clear host unframed prbs data
            for i in range(5):
                for j in range(8):
                    print('Host unframed PRBS TOTAL accum_prbs_error_count, lane=', j, 'error=', b.mdio_read_exponent_mantissa(0xB630 + j), 'bit_count=', b.mdio_read_exponent_mantissa(0x928A + j))
                time.sleep(1)
                print('---')

        sys.exit(0)

    def est_otn_alarm1(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0x9f02, 0x70e0) # open host generator and checker,  0x4080/0x70e0
        for i in range(30):
            print('Host interface#0 PRBS TOTAL error count(0x9212)=', b.mdio_read_exponent_mantissa(0x9212))
            print('private Host interface#0 PRBS accum_prbs_bit_count(0x9040)=', b.mdio_read_uint64(0x9040, Broker.BIG_ENDIAN))
            print('private Host interface#0 PRBS accum_prbs_error_count(0x9044)=', b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN))
            print('Host interface#1 PRBS TOTAL error count(0x9213)=', b.mdio_read_exponent_mantissa(0x9213))
            print('private Host interface#1 PRBS accum_prbs_bit_count(0x9048)=', b.mdio_read_uint64(0x9048, Broker.BIG_ENDIAN))
            print('private Host interface#1 PRBS accum_prbs_error_count(0x904c)=', b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN))
            time.sleep(1)

        log_name = os.path.splitext(os.path.basename(__file__))[0]
        log_file = open(('./logs/' + log_name + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write(','.join([str(i) for i in [
            'Time',
            '0xB580',
            '0xB590',
            '0xB602',
            '0xB603',
            '0xB604',
            '0xB605',
            '0x9080',
            '0x9081',
            '0x9082',
            '\n'
        ]]))

        for i in range(2000):
            values = [
                time.strftime("%Y%m%d %H:%M:%S"),
                bin(b.mdio_read(0xB580)),
                bin(b.mdio_read(0xB590)),
                bin(b.mdio_read(0xB602)),
                bin(b.mdio_read(0xB603)),
                bin(b.mdio_read(0xB604)),
                bin(b.mdio_read(0xB605)),
                bin(b.mdio_read(0x9080)),
                bin(b.mdio_read(0x9081)),
                bin(b.mdio_read(0x9082)),
                '\n'
            ]
            print(values)
            log_file.write(','.join([str(i) for i in values]))
            log_file.flush()
            time.sleep(20)

        log_file.close()

    def est_otn_alarm2(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        b.disable_pm(True)
        b.disable_polling(True)
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        while dsp.get_ism_status() != 0xff:
            time.sleep(1)

        stm = ca.GetTransceiverMode()
        print(stm)
        for i in range(1000):
            ca.TriggerMonitors()
            print('trigger')            
            time.sleep(20)
            ca.TriggerMonitors()

            otn0 = ca.GetOtnAlarms(0, 1)
            print(otn0)
            otn1 = ca.GetOtnAlarms(2, 1)
            print(otn1)

            gmp0 = ca.GetOtnGmpAlarms(0)
            print(gmp0)
            gmp2 = ca.GetOtnGmpAlarms(2)
            print(gmp2)

            print('------------')


    def est_cd_range_power(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) 

        arr1 = ca.GetLineEgressHighSrPreEmphasis(0)
        for i in range(1, 6):
            print('i=', i)
            # prepare LineEgressHighSrPulseShaping parameters
            b.mdio_write(0x9024, i) # set roll_off_factor = i
            b.mdio_write(0x9025, 1) # set pulse_shaping_filter

            # prepare LineEgressHighSrPreEmphasis parameters
            b.mdio_write(0x9026, 0)                              # coefficients[26]
            b.mdio_write(0x9027, 0)                              # coefficients[27]
            b.mdio_write(0x9028, (-20 + i) & 0xff)               # coefficients[28]
            b.mdio_write(0x9029, (115 + i))                      # coefficients[29]
            b.mdio_write(0x902A, (-20 + i) & 0xff)               # coefficients[30]
            b.mdio_write(0x902B, 0)                              # coefficients[31]
            b.mdio_write(0x902C, 0)                              # coefficients[32]
            b.mdio_write(0x902D, 1)                              # enable
            
            # trigger to SetLineEgressHighSrPulseShaping() and SetLineEgressHighSrPreEmphasis()
            b.mdio_write(0x902e, 0x200)

            time.sleep(10)
            self.assertEqual(ca.GetLineEgressHighSrPulseShaping(0)['roll_off_factor'], i) 
            coefficients = ca.GetLineEgressHighSrPreEmphasis(0)['coefficients']
            self.assertEqual(coefficients[28], (-20 + i) & 0xff)
            self.assertEqual(coefficients[29], (115 + i))
            self.assertEqual(coefficients[30], (-20 + i) & 0xff)

        return

        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        time.sleep(5)
        print(ca.GetTransceiverMode())
        print(ca.GetLineIngressFleCdRange())
        sum = 0
        for i in range(10):
            sum += b.cfppwr
            time.sleep(1)
        power1 = sum / 10
        print(power1)

        b.MOD_LOPWR = 1
        time.sleep(1)
        b.mdio_write(0x9015, 0x190) # 40000
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) 
        time.sleep(5)
        print(ca.GetTransceiverMode())
        print(ca.GetLineIngressFleCdRange())
        sum = 0
        for i in range(10):
            sum += b.cfppwr
            time.sleep(1)
        power2 = sum / 10
        print(power2)

        ca.SetLineIngressFleCdRange(-17000, 17000)
        print(ca.GetLineIngressFleCdRange())
        time.sleep(5)
        sum = 0
        for i in range(10):
            sum += b.cfppwr
            time.sleep(1)
        power3 = sum / 10
        print(power3)

        print('power2 - power1=', power2 - power1)

        print('power2 - power3=', power2 - power3)


    def est_zte_registers(self):
        for cycle in range(500):
            print('cycle=', cycle)
            # self.CodeBeforeOneLoop()

            self.assertEqual(b.mdio_read(0x9216), 100 * 256)
            self.assertEqual(b.mdio_read(0x9217), 98 * 256)
            self.assertEqual(b.mdio_read(0x9218), 95 * 256)
            self.assertEqual(b.mdio_read(0x9219), 0 * 256)
            self.assertEqual(b.mdio_read(0x921A), (-3 * 256) & 0xffff)
            self.assertEqual(b.mdio_read(0x921B), (-5 * 256) & 0xffff)
            self.assertEqual(b.mdio_read(0x921C), 82 * 256)
            self.assertEqual(b.mdio_read(0x921D), 80 * 256)
            self.assertEqual(b.mdio_read(0x921E), 75 * 256)
            self.assertEqual(b.mdio_read(0x921F), (-5 * 256) & 0xffff)
            self.assertEqual(b.mdio_read(0x9220), (-10 * 256) & 0xffff)
            self.assertEqual(b.mdio_read(0x9221), (-12 * 256) & 0xffff)
            check_module_ready()   
            # wait_dsp_locked(dsp)   
            b.mdio_write(0x9f02, 0x70e0) # open host PRBS generator & checker, for example, 0x70e0:PRBS_2^31, 0x4080:PRBS_2^7
            # b.mdio_write(0x9f02, 0x40e0) # open dismateched pattern for host generator and checker 
            b.mdio_write(0xb011, 0x7200) # open network PRBS generator
            b.mdio_write(0xb012, 0x7200) # open network PRBS checker

            b.mdio_write_bit(0x905f, 0, 1) # clear statistics of network
            b.mdio_write_bit(0x9270, 0, 1) # clear statistics of host interface #0 
            b.mdio_write_bit(0x9271, 0, 1) # clear statistics of host interface #1
            time.sleep(5)

            # for i in range(0, 100000):
            #     print('0x9292=', b.mdio_read(0x9292), '0x9293=', b.mdio_read(0x9293), 'valid=', b.mdio_read(0x901e) >> 2 & 1 )
            #     print('Host interface#0 TX Pre-FEC BER(0x9292)=', b.mdio_read_float(0x9292, Broker.BIG_ENDIAN))

            #     print('0x9070=', b.mdio_read(0x9070), '0x9071=', b.mdio_read(0x9071), 'valid=', b.mdio_read(0x901e) >> 0 & 1 )
            #     print('Host interface#0 TX Pre-FEC BER(0x9070)=', b.mdio_read_float(0x9070, Broker.LITTLE_ENDIAN))

            for i in range(0, 200):
                # b.mdio_write_bit(0x905f, 0, 1) # clear network
                # b.mdio_write_bit(0x9270, 0, 1) # clear host interface #0
                # b.mdio_write_bit(0x9271, 0, 1) # clear host interface #1
                # time.sleep(5)
                # print('Network RX Pre-FEC BER(0x9070)(DEPRECATED)=', b.mdio_read_float(0x9070, Broker.BIG_ENDIAN))
                print('Network RX Pre-FEC BER(0x9050)=', b.mdio_read_float(0x9050, Broker.BIG_ENDIAN)) # valid_flag = b.mdio_read(0x901e) >> 0 & 1
                print('Network RX TOTAL uncorrect count(0x9064)=', b.mdio_read_uint64(0x9064, Broker.BIG_ENDIAN))
                print('Network RX corrected_error_count(0xB5C0)=', b.mdio_read_uint48(0xb5c0, Broker.BIG_ENDIAN))
                print('Network RX uncorrect count(0xB5C3)=', b.mdio_read_uint32(0xB5C3, Broker.BIG_ENDIAN))
                print('Network RX accum_bit_count(0xB5CB)=', b.mdio_read_uint64(0xB5CB, Broker.BIG_ENDIAN))
                print('OSNR(0xba00)=', b.mdio_read(0xba00) / 10) # uint 1 db 

                print('Host interface#0 TX Pre-FEC BER(0x9292)=', b.mdio_read_float(0x9292, Broker.BIG_ENDIAN)) # valid_flag = b.mdio_read(0x901e) >> 2 & 1
                print('Host interface#0 TOTAL uncorrect count(0x9272)=', b.mdio_read_uint32(0x9272, Broker.BIG_ENDIAN))
                print('private Host interface#0 accum_bit_count(0x9030)=', b.mdio_read_uint64(0x9030, Broker.LITTLE_ENDIAN)) # private
                print('private Host interface#0 accum_corrected_error_count(0x9034)=', b.mdio_read_uint64(0x9034, Broker.LITTLE_ENDIAN)) # private
                print('private Host interface#0 uncorrect count(0x906e)=', b.mdio_read(0x906e)) # private

                print('Host interface#1 TX Pre-FEC BER(0x9294)=', b.mdio_read_float(0x9294, Broker.BIG_ENDIAN))
                print('Host interface#1 TOTAL uncorrect count(0x9274)=', b.mdio_read_uint32(0x9274, Broker.BIG_ENDIAN))
                print('private Host interface#1 accum_bit_count(0x9038)=', b.mdio_read_uint64(0x9038, Broker.LITTLE_ENDIAN)) # private
                print('private Host interface#1 accum_corrected_error_count(0x903c)=', b.mdio_read_uint64(0x903c, Broker.LITTLE_ENDIAN)) # private
                print('private Host interface#1 uncorrect count(0x906f)=', b.mdio_read(0x906f)) # private

                # new
                print('Host interface#2 TX Pre-FEC BER(0x9200)=', b.mdio_read_float(0x9200, Broker.BIG_ENDIAN))
                print('Host interface#2 TOTAL uncorrect count(0x9204)=', b.mdio_read_uint32(0x9204, Broker.BIG_ENDIAN))

                print('Host interface#3 TX Pre-FEC BER(0x9202)=', b.mdio_read_float(0x9202, Broker.BIG_ENDIAN))
                print('Host interface#3 TOTAL uncorrect count(0x9206)=', b.mdio_read_uint32(0x9206, Broker.BIG_ENDIAN))

                print('Host interface#0 PRBS TOTAL error count(0x9212)=', b.mdio_read_exponent_mantissa(0x9212))
                print('private Host interface#0 PRBS accum_prbs_bit_count(0x9040)=', b.mdio_read_uint64(0x9040, Broker.BIG_ENDIAN))
                print('private Host interface#0 PRBS accum_prbs_error_count(0x9044)=', b.mdio_read_uint64(0x9044, Broker.BIG_ENDIAN))
                print('Host interface#1 PRBS TOTAL error count(0x9213)=', b.mdio_read_exponent_mantissa(0x9213))
                print('private Host interface#1 PRBS accum_prbs_bit_count(0x9048)=', b.mdio_read_uint64(0x9048, Broker.BIG_ENDIAN))
                print('private Host interface#1 PRBS accum_prbs_error_count(0x904c)=', b.mdio_read_uint64(0x904c, Broker.BIG_ENDIAN))

                print('Network PRBS TOTAL accum_prbs_bit_count(0xB038)=', b.mdio_read_exponent_mantissa(0xB038))
                print('Network PRBS TOTAL accum_prbs_error_count(0xB310)=', b.mdio_read_exponent_mantissa(0xB310))
                print('private Network PRBS accum_prbs_bit_count(0xb5d0)=', b.mdio_read_uint64(0xb5d0, Broker.BIG_ENDIAN))
                print('private Network PRBS accum_prbs_error_count(0xb5d4)=', b.mdio_read_uint64(0xb5d4, Broker.BIG_ENDIAN))

                print('host interface #0 PRBS check sync=', b.mdio_read(0x9214) & 1)
                print('host interface #1 PRBS check sync=', b.mdio_read(0x9215) & 1)

                print('------')

                if (i % 100) == 0:
                    b.mdio_write_bit(0x905f, 0, 1) # clear network
                    b.mdio_write_bit(0x9270, 0, 1) # clear host interface #0
                    b.mdio_write_bit(0x9271, 0, 1) # clear host interface #1

                time.sleep(1)

            b.mdio_write(0x9f02, 0)
            b.mdio_write(0xb012, 0x200) # close rx checker
            print('host interface #0 PRBS check sync=', b.mdio_read(0x9214) & 1)
            print('host interface #1 PRBS check sync=', b.mdio_read(0x9215) & 1)

    def read_pm_ethernet_msa(self, start_addr, start_addr_ext, log_file):
        rsp = {}
        rsp['pkts'] = b.mdio_read_uint32(start_addr + 0 * 2, 1)
        rsp['octets'] = (b.mdio_read(start_addr_ext) << 32) | b.mdio_read_uint32(start_addr + 1 * 2, 1)
        rsp['pkts_64_octets'] = b.mdio_read_uint32(start_addr + 2 * 2, 1)
        rsp['pkts_65_to_127_octets'] = b.mdio_read_uint32(start_addr + 3 * 2, 1)
        rsp['pkts_128_to_255_octets'] = b.mdio_read_uint32(start_addr + 4 * 2, 1)
        rsp['pkts_256_to_511_octets'] = b.mdio_read_uint32(start_addr + 5 * 2, 1)
        rsp['pkts_512_to_1023_octets'] = b.mdio_read_uint32(start_addr + 6 * 2, 1)
        rsp['pkts_1024_to_1518_octets'] = b.mdio_read_uint32(start_addr + 7 * 2, 1)
        rsp['pkts_1519_to_max_octets'] = b.mdio_read_uint32(start_addr + 8 * 2, 1)
        rsp['oversize_pkts'] = b.mdio_read_uint32(start_addr + 9 * 2, 1)
        rsp['undersize_pkts'] = b.mdio_read_uint32(start_addr + 10 * 2, 1)
        rsp['broadcast_pkts'] = b.mdio_read_uint32(start_addr + 11 * 2, 1)
        rsp['multicast_pkts'] = b.mdio_read_uint32(start_addr + 12 * 2, 1)
        rsp['jabbers'] = b.mdio_read_uint32(start_addr + 13 * 2, 1)
        rsp['crcalignerrors'] = b.mdio_read_uint32(start_addr + 14 * 2, 1)
        rsp['packet_trap'] = b.mdio_read_uint32(start_addr + 15 * 2, 1)
        rsp['fragments'] = b.mdio_read_uint32(start_addr + 16 * 2, 1)
        log_file.write(time.strftime("%Y%m%d %H:%M:%S") + ',')
        log_file.write(','.join([str(rsp[key]) for key in rsp]))
        log_file.write(',\n')
        log_file.flush()
        # print(rsp)
        print('CURRENT', 'pkts=', rsp['pkts'], 'octets=', rsp['octets'])
        return rsp

    def est_pm_ethernet_msa(self):
        b.enter_vendor_password()
        # b.mdio_write_bit(0x9063, 2, 1) # enable PM_DATA_SYNC feature
        b.mdio_write_bitx(0xB00B, 9, 4, 4) # 4 + 1 sec
        b.mdio_write_bit(0x90ee, 0, 0)
        time.sleep(1)
        # if b.mdio_read(0xb400) != 0xa355:
        #     b.mdio_write(0xb400, 0xa355)
        # self.assertNotEqual(b.wait_register_bit(0xB050, 15, 1, 60, 0), Broker.WAIT_REGISTER_TIMEOUT) # wait to MDIO write ready        
        # self.assertEqual(b.mdio_read(0xb400), 0xa355)        
        # time.sleep(1)
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        log_file = get_log_file('item')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'pkts',
            'octets',
            'pkts_64_octets',
            'pkts_65_to_127_octets',
            'pkts_128_to_255_octets',
            'pkts_256_to_511_octets',
            'pkts_512_to_1023_octets',
            'pkts_1024_to_1518_octets',
            'pkts_1519_to_max_octets',
            'oversize_pkts',
            'undersize_pkts',
            'broadcast_pkts',
            'multicast_pkts',
            'jabbers',
            'crcalignerrors',
            'packet_trap',
            'fragments',
            '\n'
        ]]))

        log_file_sum = get_log_file('sum')
        log_file_sum.write(','.join([str(i) for i in [
            'Time',
            'pkts',
            'octets',
            'pkts_64_octets',
            'pkts_65_to_127_octets',
            'pkts_128_to_255_octets',
            'pkts_256_to_511_octets',
            'pkts_512_to_1023_octets',
            'pkts_1024_to_1518_octets',
            'pkts_1519_to_max_octets',
            'oversize_pkts',
            'undersize_pkts',
            'broadcast_pkts',
            'multicast_pkts',
            'jabbers',
            'crcalignerrors',
            'packet_trap',
            'fragments',
            '\n'
        ]]))

        time.sleep(1)
        frame = 0
        sum = {}
        sum_egress = {}
        item = {}
        b.mdio_write_bit(0x901f, 0, 1) # reset_total_octets
        while True:
            if b.mdio_read(0x9063) >> 2 & 1:
                while (b.mdio_read(0x90ee) >> 0 & 1) == 0:
                    time.sleep(1)                

            self.assertNotEqual(b.wait_register_bit(0xB023, 2, 1, 65, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to PM 

            print('Ingress:')
            direction = 0 # 0: ingress, 1: egress
            start_addr = 0x92E0 + frame * 2 * 17 * 2 + direction * 17 * 2
            start_addr_ext = 0x93F0 + frame * 2 + direction
            item = self.read_pm_ethernet_msa(start_addr, start_addr_ext, log_file)

            for key in item:
                if key not in sum:
                    sum[key] = item[key]
                else:
                    sum[key] = sum[key] + item[key]    

            log_file_sum.write(time.strftime("%Y%m%d %H:%M:%S") + ',')
            log_file_sum.write(','.join([str(sum[key]) for key in sum]))
            log_file_sum.write(',\n')
            log_file_sum.flush()
            print('TOTAL', 'pkts=', sum['pkts'], 'octets=', sum['octets'])
            internal_total = b.mdio_read_uint64(0x92B0 + frame * 2 * 4 + direction * 4, 1)
            print('Internal Total', internal_total)
            self.assertEqual(sum['octets'], internal_total)

            # print('')
            # print('Egress:')
            # direction = 1
            # start_addr = 0x92E0 + frame * 2 * 17 * 2 + direction * 17 * 2
            # start_addr_ext = 0x93F0 + frame * 2 + direction
            # item = self.read_pm_ethernet_msa(start_addr, start_addr_ext, log_file)

            # for key in item:
            #     if key not in sum_egress:
            #         sum_egress[key] = item[key]
            #     else:
            #         sum_egress[key] = sum_egress[key] + item[key]    

            # log_file_sum.write(time.strftime("%Y%m%d %H:%M:%S") + ',')
            # log_file_sum.write(','.join([str(sum_egress[key]) for key in sum_egress]))
            # log_file_sum.write(',\n')
            # log_file_sum.flush()
            # print('TOTAL', 'pkts=', sum_egress['pkts'], 'octets=', sum_egress['octets'])
            # internal_total = b.mdio_read_uint64(0x92B0 + frame * 2 * 4 + direction * 4, 1)
            # print('Internal Total', internal_total)
            # self.assertEqual(sum_egress['octets'], internal_total)

            # print('')            
            # print('Max-latch-read-time=', b.mdio_read_uint32(0x92B8, 1) / 1000, '(s)')
            # print('0x90BA=', b.mdio_read(0x92BA))            
            print('------------')
            print('')

            b.mdio_write_bit(0x90ee, 0, 0)

        log_file.close()
        log_file_sum.close()
        
    def est_pm_ethernet_dsp_api(self):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
        self.assertNotEqual(b.wait_register(0xb016, 0x20, 180, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to ready
        self.assertNotEqual(b.wait_register(0x9007, 0xff, 120, 1), Broker.WAIT_REGISTER_TIMEOUT) # wait to DSP locked
        b.mdio_write(0xb000, 0x8765)
        b.mdio_write(0xb001, 0x4321)
        b.mdio_write_bit(0x9016, 12, 1) # close poll
        b.mdio_write_bit(0x9016, 10, 1) # close PM
        time.sleep(1)
        log_file = get_log_file('item-api')
        log_file.write(','.join([str(i) for i in [
            'Time',
            'length',
            'status',
            'info',
            'undersize_pkts',
            'pkts_64_octets',
            'pkts_65_to_127_octets',
            'pkts_128_to_255_octets',
            'pkts_256_to_511_octets',
            'pkts_512_to_1023_octets',
            'pkts_1024_to_1518_octets',
            'pkts_1519_to_max_octets',
            'oversize_pkts',
            'pkts',
            'octets',
            'broadcast_pkts',
            'multicast_pkts',
            'jabbers',
            'fragments',
            'crcalignerrors',
            'packet_trap',
            '\n'
        ]]))

        log_file_sum = get_log_file('sum-api')
        log_file_sum.write(','.join([str(i) for i in [
            'Time',
            'length',
            'status',
            'info',
            'undersize_pkts',
            'pkts_64_octets',
            'pkts_65_to_127_octets',
            'pkts_128_to_255_octets',
            'pkts_256_to_511_octets',
            'pkts_512_to_1023_octets',
            'pkts_1024_to_1518_octets',
            'pkts_1519_to_max_octets',
            'oversize_pkts',
            'pkts',
            'octets',
            'broadcast_pkts',
            'multicast_pkts',
            'jabbers',
            'fragments',
            'crcalignerrors',
            'packet_trap',
            '\n'
        ]]))

        ca.TriggerMonitors()
        time.sleep(1)

        sum = {}
        while True:
            ca.TriggerMonitors()
            item = ca.GetEthernetCounters(0, 1) # frame:0, direction: ingress
            print(item)
            log_file.write(time.strftime("%Y%m%d %H:%M:%S") + ',')
            log_file.write(','.join([str(item[key]) for key in item]))
            log_file.write(',\n')
            log_file.flush()                

            for key in item:
                if key not in sum:
                    sum[key] = item[key]
                else:
                    sum[key] = sum[key] + item[key]    

            log_file_sum.write(time.strftime("%Y%m%d %H:%M:%S") + ',')
            log_file_sum.write(','.join([str(sum[key]) for key in sum]))
            log_file_sum.write(',\n')
            log_file_sum.flush()
            print('TOTAL', sum)

            print('------------')
            time.sleep(5)


        log_file.close()
        log_file_sum.close()

# Function list
def is_Ready_MSA():
    return b.mdio_read(0xB016) == 0x20


def is_TxOff_MSA():
    return b.mdio_read(0xB016) == 1 << 3


def trap_into_fault(timeout = 30, reason = 0):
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
    while(True):
        if b.mdio_read(0xB016) == 0x20:
            break
        if time.time() - epoch > 600:
            raise ValueError("can't enter ready")
    runval = int(time.time() - epoch)
    print("The timing from %s to module ready is: " % op, runval)

def wait_dsp_ready(dsp, timeout):
    start = time.time()
    i = 0
    while b.mdio_read(0x9d7f) != 9:
        time.sleep(1)
        print('wait dsp ready...', i)
        i += 1
        if time.time() - start > timeout:
            return False
    return True

def wait_module_ready(timeout):
    epoch = time.time()
    i = 0
    while b.mdio_read(0xb016) != 0x20: # ready
        time.sleep(1)
        print('\rWait_module_ready, i={}, 9008={},9d7f={} ...'.format(i, bin(b.mdio_read(0x9008)), b.mdio_read(0x9d7f)), end='')
        if time.time() - epoch > timeout:
            print('module can not reach ready!')
            return False
        i += 1
    print('module reach ready')
    return time.time() - epoch

def wait_9008_ready(timeout = 90):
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

def wait_txpower_steady(timeout = 6):
    epoch = time.time()
    while (True):
        if (abs(ddm.tx_power - ddm.tx_power_target)) <= 0.3:
            return time.time() - epoch
        if time.time() - epoch > timeout:
            print('wait_txpower_steady timeout!')
            return False
        time.sleep(0.01)

def wait_dsp_locked(dsp, timeout = 300):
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

def wait_module_to_state(state, timeout, sleep_time = 1):
    return b.wait_register(0xb016, state, timeout, sleep_time)

def wait_module_to_txoff(timeout):
    return wait_module_to_state(0x8, timeout, 0.5)

def wait_module_to_lopwr(timeout):
    return wait_module_to_state(0x2, timeout, 0.5)

def wait_mdio_write_ready(timeout = 60):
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
    b.mdio_write(0xb001, Flash.VENDOR_NVR_PASSWORD_VALUE & 0xffff) # enter vendor password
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
    return (b.mdio_read(start_addr + 3) << 48) | (b.mdio_read(start_addr + 2) << 32) | (b.mdio_read(start_addr + 1) << 16) | b.mdio_read(start_addr)

def est_voa_off_on():
    n7752A = ModelN7752A('GPIB0::20::INSTR', 1)
    # print (n7752A.get_frequency())
    # print (n7752A.is_enabled())
    print("begin to off/on voa and check ber")
    n7752A.enable(False)
    time.sleep(5)
    n7752A.enable(True)
    time.sleep(5)
    wait_dsp_locked(dsp)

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
        # set_prbs_big_loop(ch1, ch2, 1)
        set_prbs_big_loop(ch1, ch2, 7, 1, False)
        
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
            network_corrected_error_count = cha_ingr['accum_corrected_error_count'] + chc_ingr['accum_corrected_error_count']
            network_accum_uncorrected_codeword_count = cha_ingr['accum_uncorrected_codeword_count'] + chc_ingr['accum_uncorrected_codeword_count']
            client_bit_count = cha_egr['accum_bit_count'] + chc_egr['accum_bit_count']
            client_corrected_error_count = cha_egr['accum_corrected_error_count'] + chc_egr['accum_corrected_error_count']
            client_accum_uncorrected_codeword_count = cha_egr['accum_uncorrected_codeword_count'] + chc_egr['accum_uncorrected_codeword_count']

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
            print('index=', index, values, client_bit_count, client_corrected_error_count, client_accum_uncorrected_codeword_count)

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

def set_prbs_big_loop(ch1, ch2, pattern, status, reverse = False):
    b.disable_pm(True)
    for ch in [ch1, ch2]:
        if reverse == False:
            print('big loop')
            ca.SetOtuClientTestPatternGeneratorConfig(ch, 1, pattern, 0, status) # host ingress generator
            ca.SetOtuClientTestPatternCheckerConfig(ch, 2, pattern, status) # host egress checker
            ca.SetOtuClientTestPatternCheckerConfig(ch, 1, pattern, status) # network ingress checker
        else:
            print('reverse big loop')
            ca.SetOtuClientTestPatternGeneratorConfig(ch, 2, pattern, 0, status) # network egress generator
            ca.SetOtuClientTestPatternCheckerConfig(ch, 1, pattern, status) # network ingress checker
            ca.SetOtuClientTestPatternCheckerConfig(ch, 2, pattern, status) # host egress checker        

def bar(t):
    len = 50
    for i in range(len):
        print('\rProgess: {} {:d}%'.format("#" * i, int(i / len * 100)), end='')
        time.sleep(t/len)
    print("\r\n")

def get_mdio_read_timing(count = 1):
    epoch = time.time()
    for i in range(0, count):
        b.mdio_read(0xb016)
    return (time.time() - epoch) / count # about 10ms

def get_module_dsp():    
    ret_txt = ""
    ret = b.mdio_read(0x900c)
    n1 = int('{:016b}'.format(ret)[0:8], 2)
    n2 = int('{:016b}'.format(ret)[8:16], 2)
    ret = b.mdio_read(0x900d)
    n3 = int('{:016b}'.format(ret)[0:8], 2)
    n4 = int('{:016b}'.format(ret)[8:16], 2)
    ret_txt = str(n1) + "." + str(n2) + "." + str(n3) + "." + str(n4)
    return ret_txt

def get_log_file(info = ''):    
    # log_file = open("Channel_Switch_stress{}-{}-{}-{}.csv".format(get_module_sn(),get_module_dsp(),get_module_fw(),time.strftime("%Y%m%d%H%M%S")), 'w')
    log_name = os.path.splitext(os.path.basename(__file__))[0]
    ver = Version(b)
    log_file = open(('./logs/' + nvr.SN + '-' + hex(ver.val['A_image']) + '-' + log_name + '-' + info + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')
    return log_file

def get_laser_abc_abc_dsp_time(begtime):
    resultLaser = 0
    resultABC = 0
    resultAPC = 0
    resultDSP = 0
    timeLaser = -1
    timeABC = -1
    timeAPC = -1
    timeDSP = -1
    for i in range(4500):
        val9008= b.mdio_read(0x9008)
        valDSP= b.mdio_read(0x9007)

        ret = '{:016b}'.format(val9008)
        ret2 = ret[::-1]
        valAPC = (int(ret2[5]))
        valABC = (int(ret2[4]))
        valLaser = (int(ret2[3]))
        if valLaser == 1 and resultLaser == 0:
            print ("laser  are ready ",)
            timeLaser =  time.time() - begtime
            resultLaser = 1

        if valABC == 1 and resultABC == 0:
            print ("ABC  are ready ",)
            timeABC =  time.time() - begtime
            resultABC = 1

        if valAPC == 1 and resultAPC == 0:
            print ("APC  are ready ",)
            timeAPC =  time.time() - begtime
            resultAPC = 1

        if valDSP == 255 and resultDSP == 0:
            print ("DSP  are ready ",)
            timeDSP =  time.time() - begtime
            resultDSP = 1

        # if resultDSP and resultAPC and resultABC and  resultLaser == 1 :
        if resultDSP == 1 and resultAPC == 1 and resultABC == 1 and  resultLaser == 1 :
            print ("Laser ABC APC DSP  are ready ", val9008)
            break
        
        time.sleep(0.01)
                               
    print('timeLaser :',timeLaser,'timeABC',timeABC,'timeAPC',timeAPC,'timeDSP',timeDSP)
    return  [timeLaser,timeABC,timeAPC,timeDSP]

def disable_all_enable_registers():
    enable_registers = [0xB028, 0xB029, 0xB02A, 0xB02B, 0xB02C, 0xB02D]
    for addr in enable_registers:
        b.mdio_write(addr, 0)

    enable_registers_ext = [0xB057, 0xB120, 0xB1E0, 0xB1F0, 0xB200, 0xB230, 0xB270, 0xB5A0]
    for addr in enable_registers_ext:
        b.mdio_write(addr, 0)

    for i in range(0x10):
        b.mdio_write(0xB620 + i, 0)
    for i in range(0x10):
        b.mdio_write(0xB670 + i, 0)
    for i in range(0x10):
        b.mdio_write(0xB6B0 + i, 0)
    for i in range(0x10):
        b.mdio_write(0xB720 + i, 0)

def read_clear_all_latch_registers():
    for i in range(6):
        b.mdio_read(0xb022 + i)
    addrs = [0xb054, 0xb110, 0xb1b0, 0xb1c0, 0xb1d0, 0xB220, 0xB260, 0xB590]
    for addr in addrs:
        b.mdio_read(addr)
    for i in range(0x10):
        b.mdio_read(0xB610 + i)
    for i in range(0x10):
        b.mdio_read(0xB660 + i)
    for i in range(0x10):
        b.mdio_read(0xB6A0 + i)
    for i in range(0x10):
        b.mdio_read(0xB710 + i)


if __name__ == '__main__':
    import configparser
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

    b = Broker()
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
    cfg = Configuration(b)
    
    nvr = NVR(b)
    imc = IMC(b)
    # cfg.load()
    b.enter_vendor_password()

    # b1 = Broker()
    # b1.port = 'COM7'
    # dsp1 = Canopus(b1)
    # ca1 = CanopusApi(dsp1)
    # abc1 = ABC(b1)
    # itla1 = ITLA(b1)
    # ltc1 = LTC(b1)
    # cdm1 = CDM(b1)
    # ddm1 = DDM(b1)
    # apc1 = APC(b1)
    # log1 = Log(b1)
    # flash1 = Flash(b1)
    # cfg1 = Configuration(b1)
    # nvr1 = NVR(b1)
    # imc1 = IMC(b1)

    unittest.main()
