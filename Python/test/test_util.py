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
from chameleon.canopus_api_old import CanopusApi
from chameleon.canopus import Canopus
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.config import Config
from chameleon.configurationOld import ConfigurationOld
from chameleon.configuration import Configuration


class cfpTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        print("This is test suite log!")
        pass

    def setUp(self):
        print("This is test case setup log!")
        self.epoch = time.time()
        b.mdio_write_set_ready()
        # check_module_ready()

    def tearDown(self):
        print('elapse time: {:.3f} s'.format(time.time() - self.epoch))
        pass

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
        txK = cfg.config['txK'] / 10000000
        txB = cfg.config['txB'] / 10000000
        # print(txK, txB)
        txvoa = Aout(b, 'TX_VOA_DAC')
        txpwr_pin = Ain(b, 'MPD_DC_ADC')
        sum_time = 0
        count = 100
        real_count = 0
        for i in range(0, count):
            target = -900 + -100 * random.randint(0, 10)
            print('current=', ctypes.c_int16(b.mdio_read(0xb410)).value,
                  'target=', target, 'initial txvoa=', txvoa.aval)
            if ctypes.c_int16(b.mdio_read(0xb410)).value == target:
                continue

            b.mdio_write(0xb410, target)
            epoch = time.time()
            while(True):
                # real_pwr = ctypes.c_int16(b.mdio_read(0xb4a0)).value  # too slow
                real_pwr = (txK * txpwr_pin.dval + txB) * 100
                diff = abs(real_pwr - target)
                print('target={}, voa={:.3f}, real_pwr={:.3f}, diff={:.3f}, time={:.3f}s'.format(
                    target, txvoa.aval, real_pwr, diff, time.time() - epoch))
                if diff <= 50:
                    sum_time += time.time() - epoch
                    break
            time.sleep(0.5)
            real_count += 1
        print('real_count=', real_count, 'avg_time=', sum_time / real_count)

    def est_apc_ready_timing(self):
        txK = cfg.config['txK'] / 10000000
        txB = cfg.config['txB'] / 10000000
        txpwr_pin = Ain(b, 'MPD_DC_ADC')
        # self.from_lopwr_to_ready()
        target = ctypes.c_int16(b.mdio_read(0xb410)).value
        print('target', target)
        while b.mdio_read(0xB016) != 0x20:
            time.sleep(0.01)
        epoch = time.time()
        while(True):
            # real = ctypes.c_int16(b.mdio_read(0xb4a0)).value  # too slow
            real = (txK * txpwr_pin.dval + txB) * 100
            diff = abs(real - target)
            print('real={}, diff={}, time={:.3f}s'.format(
                real, diff, time.time() - epoch))
            if diff <= 10:
                break
            pass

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

    def est_switch_channel(self):
        min_frequency_part_thz = b.mdio_read(0x818A) << 8 | b.mdio_read(0x818B)
        min_frequency_part_ghz = (b.mdio_read(
            0x818C) << 8 | b.mdio_read(0x818D)) / 20
        min_frequency_mhz = min_frequency_part_thz * \
            1000000 + min_frequency_part_ghz * 1000
        max_frequency_part_thz = b.mdio_read(0x818E) << 8 | b.mdio_read(0x818F)
        max_frequency_part_ghz = (b.mdio_read(
            0x8190) << 8 | b.mdio_read(0x8191)) / 20
        max_frequency_mhz = max_frequency_part_thz * \
            1000000 + max_frequency_part_ghz * 1000
        print('dsp_mode:', cfg.config['dsp_mode'])
        print('current:', hex(b.mdio_read(0xb400)))
        print('frequency = {}.{} THZ \n'.format(
            b.mdio_read(0xb450), b.mdio_read(0xb460)))
        if cfg.config['dsp_mode'] == 2:
            skip = 8  # 16qam, 8 * 6.25 = 50G, max chanel: 0xa001+8*95
        else:
            skip = 12  # qpsk, 12 * 6.25 = 75G
        limit = (max_frequency_mhz - min_frequency_mhz) / 6250
        print('min_frequency=', min_frequency_mhz, 'max_frequency=',
              max_frequency_mhz, 'limit=', limit, 'skip=', skip)

        sum = 0
        count = 3
        for i in range(0, count):
            epoch = time.time()
            # b.mdio_write(0xb400, 0xa001 + skip * n)
            target_channel = 0xa001 + random.randint(0, limit + 1)
            b.mdio_write(0xb400, target_channel)
            print('switch to:', hex(b.mdio_read(0xb400)))
            time.sleep(1)
            while (b.mdio_read(0x9008) >> 3) & 0x7 != 0x7:
                print(bin(b.mdio_read(0x9008)))
                time.sleep(0.01)

            sum += time.time() - epoch
            print('{:.3f}'.format(time.time() - epoch))
            print('frequency = {}.{} THZ \n'.format(
                b.mdio_read(0xb450), b.mdio_read(0xb460)))

        print('avg_time={:.3f}'.format(sum / count))

    def est_switch_dsp_mode(self):
        self.caseB()
        pass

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

    def upgrade_fw(self, filename):
        upgrade_epoch = time.time()
        upgrade = Upgrade(b)
        status = upgrade.start()
        self.assertEqual(status, 'Success!')
        print('start Success')

        status = upgrade.download(filename)
        self.assertEqual(status, 'Success!')
        print('download Success!')

        status = upgrade.complete()
        self.assertEqual(status, 'Success!')
        print('complete Success!')

        # test begin hehbtest
        return
        # test end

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

        print('Upgrade done, time: {:.3f} s'.format(
            time.time() - upgrade_epoch))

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
        # ca.GetHostIngressFilterCoefficients(2)
        # ca.SetHostIngressFilterCoefficients(2, [-60, 800, 60], 1100, 2200)

        # ca.RelinkHostEgress(2)
        # ca.GetHostRxStatus(2)
        # ca.GetHostPulseResponse(2)

        # relink lane 2
        # b.mdio_write_bit(0xb642, 14, 1)

        # trigger to get HostRXStatus & HostPulseResponse & DFE status data
        b.mdio_write_bit(0xb642, 13, 1)

        # see data
        print('cstune=', b.mdio_read(0x90e0))
        print('rstune=', b.mdio_read(0x90e1))
        print('vga_gain1=', b.mdio_read(0x90e2))
        print('vga_gain2=', b.mdio_read(0x90e3))
        print('term_att=', b.mdio_read(0x90e4))

        print('pre1=', hex(b.mdio_read(0x90e5) <<
                           16 | b.mdio_read(0x90e6)))  # pre1
        print('cursor=', hex(b.mdio_read(0x90e7) <<
                             16 | b.mdio_read(0x90e8)))  # CURSOR
        print('post1=', hex(b.mdio_read(0x90e9) <<
                            16 | b.mdio_read(0x90ea)))  # CURSOR

    def est_upgrade_speed(self):
        # print('Starting to testing your fortune')
        # print('Please enter your name')
        # male = ""
        # married = ""
        # name = input('My name is:')
        # if(name == 'Chongjun Lei'):
        #     gender = 'male'
        #     marrige = 'unmarried'
        # elif(name == 'Yajun Hu'):
        #     gender = 'male'
        #     marrige = 'married'
        # elif(name == 'Hao Zheng'):
        #     gender = 'male'
        #     marrige = 'married'
        # elif(name == 'Renming Qu'):
        #     gender = 'female'
        #     marrige = 'married'
        # elif(name == 'Hanli Cai'):
        #     gender = 'female'
        #     marrige = 'married'
        # print('you are {} and {}'.format(gender, marrige))
        # return

        # from_lopwr_to_ready()
        # check_module_ready("hardware_low_power")
        # abc.service = 0x0
        # b.mdio_write_bit(0x9016, 10, 1) #disable PM
        # b.mdio_write_bit(0x9016, 12, 1) #disable POLLing
        time.sleep(2)
        for i in range(1):
            print(i)

            time.sleep(1)

            # b.pin_set('LPW', 1)
            # time.sleep(30)
            # print('b016=', hex(b.mdio_read(0xb016)))
            # self.assertEqual(b.mdio_read(0xb016), 2)
            # b.pin_set('LPW', 0)
            # time.sleep(2)
            # self.assertEqual(b.mdio_read(0xb016), 4)
            # b.pin_set('TXD', 0)
            # time.sleep(50)

            # check_module_ready("hardware_low_power")
            # self.upgrade_fw('../../Release/20d04/MERGE_20d04_o_dsp.bin')
            self.upgrade_fw(
                '../../Release/20d07/chameleon-merged-fw-20d07.bin')
            # self.upgrade_fw('../../Release/20b03/MERGE_20b03_w_dsp.bin')

        print('test OK...')
        return

    def est_downgrade(self):
        filenames = [
            # '../../Release/v270/chameleon-merged-fw-v270.bin',
            # '../../Release/v260/chameleon-merged-fw-v260.bin',
            '../../Release/v24ff/chameleon-merged-fw-v24ff.bin',
            # '../../Release/v250/chameleon-merged-fw-v250.bin',
            '../../Release/v248/chameleon-merged-fw-v248.bin',
        ]
        for filename in filenames:
            print(filename)
            self.upgrade_fw(filename)
        return

    def est_upgrade(self):
        filenames = [
            # '../../Release/v248/chameleon-merged-fw-v248.bin',
            '../../Release/v250/chameleon-merged-fw-v250.bin',
            '../../Release/v252/chameleon-merged-fw-v252.bin',
            '../../Release/v260/chameleon-merged-fw-v260.bin',
            '../../Release/v270/chameleon-merged-fw-v270.bin',
        ]
        for filename in filenames:
            print(filename)
            self.upgrade_fw(filename)
        pass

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
            b.mdio_read(0x901f)
        print((time.time() - start) / 1000)

    def est_mdio_stress(self):
        for i in range(0, 1000):
            b.mdio_write_nowait(0x901f, i)
            self.assertEqual(i, b.mdio_read(0x901f))

    def est_hitless_reset(self):
        # b.pin_set('LPW', 1)
        # time.sleep(2)
        r900b = b.mdio_read(0x900b)
        r9006 = b.mdio_read(0x9006)
        r9005 = b.mdio_read(0x9005)
        r9000 = b.mdio_read(0x9000)

        print('b016=', hex(b.mdio_read(0xb016)))
        b.mdio_write(0x900b, 0x400)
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
        self.assertEqual(0x405, b.mdio_read(0x900b))
        self.assertEqual(0x203, b.mdio_read(0x9006))
        self.assertEqual(0x6, b.mdio_read(0x9005))
        self.assertEqual(0x2, b.mdio_read(0x9000))
        self.assertEqual(target, ctypes.c_int16(b.mdio_read(0xb410)).value)
        self.assertEqual(channel, b.mdio_read(0xb400))

        b.mdio_write_bit(0xb010, 15, 1)    # sort reset
        self.assertEqual(r900b, b.mdio_read(0x900b))
        self.assertEqual(r9006, b.mdio_read(0x9006))
        self.assertEqual(r9005, b.mdio_read(0x9005))
        self.assertEqual(r9000, b.mdio_read(0x9000))

        module_hardware_reset()  # hard reset
        time.sleep(5)
        print('b016=', hex(b.mdio_read(0xb016)))
        self.assertEqual(r900b, b.mdio_read(0x900b))
        self.assertEqual(r9006, b.mdio_read(0x9006))
        self.assertEqual(r9005, b.mdio_read(0x9005))
        self.assertEqual(r9000, b.mdio_read(0x9000))

        power_cycle()        # power off
        time.sleep(5)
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
                time.strftime("%Y%m%d%H%M%S"),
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

    def est_user_nvr(self):
        for newval in range(201, 250):
            b.mdio_write(0xb000, 0x0101)
            b.mdio_write(0xb001, 0x0000)  # clear password

            print('newval=', hex(newval))
            for i in range(128):
                b.mdio_write(0x8000+i, newval)
            for i in range(128):
                b.mdio_write(0x8400+i, newval)
            for i in range(128):
                b.mdio_write(0x8800+i, newval)

            # b.mdio_write(0xb004, 5, 0b11)
            b.mdio_write(0xb004, 0b100011)  # save user nvr
            val = b.mdio_read(0xb004)
            while (val >> 2 & 0b11) != 0b01:
                print('wait..., b004=', bin(val))
                val = b.mdio_read(0xb004)

            power_cycle(1)
            time.sleep(1)
            # while not 0x20 == b.mdio_read(0xb016): pass
            print("module enter ready")
            b.mdio_write(0xb000, 0x0101)
            b.mdio_write(0xb001, 0x1100)  # enter password

            # # for i in range(128):
            # self.assertNotEqual(b.mdio_read(0x8000+i), newval)
            # for i in range(128):
            # self.assertNotEqual(b.mdio_read(0x8400+i), newval)
            for i in range(128):
                self.assertNotEqual(b.mdio_read(0x8800+i), newval)

            # b.mdio_write(0xb000, 0x1234)
            # b.mdio_write(0xb001, 0x4567)
            # for i in range(128):
                # b.mdio_write(0x8000+i, newval)
            # for i in range(128):
                # b.mdio_write(0x8400+i, newval)
            for i in range(128):
                b.mdio_write(0x8800+i, newval)

            # b.mdio_write(0xb004, 5, 0b11)
            b.mdio_write(0xb004, 0b100011)  # save user nvr
            val = b.mdio_read(0xb004)
            while (val >> 2 & 0b11) != 0b01:
                print('wait..., b004=', bin(val))
                val = b.mdio_read(0xb004)

            power_cycle(1)
            time.sleep(1)
            # while not 0x20 == b.mdio_read(0xb016): pass
            print("module enter ready")
            b.mdio_write(0xb000, 0x0101)
            b.mdio_write(0xb001, 0x1100)  # enter password
            # time.sleep(1)
            # b.mdio_write(0x901d, 5 << 8 | 60) # wait ready
            while not b.mdio_write_is_ready():
                pass

            # for i in range(128):
                # self.assertNotEqual(b.mdio_read(0x8000+i), newval)
            # for i in range(128):
                # self.assertNotEqual(b.mdio_read(0x8400+i), newval)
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

        b.mdio_write(0xb004, 0b100011)  # save user nvr
        val = b.mdio_read(0xb004)  # bit2~3 will be clear after read
        while (val >> 2 & 0b11) != 0b01:
            print('wait..., b004=', bin(val), val >> 2 & 0b11)
            val = b.mdio_read(0xb004)

        power_cycle(1)
        time.sleep(1)
        enter_user_password()
        for i in range(0x100):
            self.assertEqual(b.mdio_read(0x8800 + i), (i + newval) & 0xff)

    def est_user_nvr_basic_1(self):
        for i in range(10):
            clear_user_password()
            val = b.mdio_read(0x8800)
            print('before pswd', hex(val))
            self.assertEqual(val, 0xffff)
            enter_user_password()
            val = b.mdio_read(0x8800)
            print('after pswd=', hex(val))
            self.assertNotEqual(val, 0xffff)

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
            wait_dsp_locked()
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
            wait_dsp_locked()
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

    def est_fault_high_vcc(self): # Power Supply Fault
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

    def est_high_temperature_protect(self):
        # from chameleon.common import downloadConfigFile
        # filename = "../tmp/tmp-{}.xlsx".format(time.strftime("%Y%m%d%H%M%S"))
        # cfg.exportAll('test-ori-cfg.xlsx')
        cfg.load()

        cfg.config['Common']['temp_protect_enable'] = 1
        cfg.config['Common']['max_module_case_temp'] = 10
        cfg.save()

        self.assertEqual(cfg.config['Common']['temp_protect_enable'], 1)
        for index in range(5):
            print('case temp, index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            check_module_ready()
            epoch = time.time()
            while b.mdio_read(0xb016) != 0x40:  # fault
                print('b016=', hex(b.mdio_read(0xb016)))
                print('b01e=', hex(b.mdio_read(0xb01e)))            
                print('case temp', b.mdio_read(0xB02F) / 256)
                if (time.time() - epoch > 30):
                    break
                time.sleep(1)
            self.assertEqual(b.mdio_read(0xb016), 0x40)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            self.assertEqual(b.mdio_read(0xb01e) >> 9 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 9 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 9 & 1, 0)

        cfg.config['Common']['max_module_case_temp'] = 80
        cfg.config['Common']['max_dsp_junction_temp'] = 10
        cfg.save()
        for index in range(5):
            print('dsp temp, index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            check_module_ready()
            b.mdio_write_bit(0x9016,9,1)
            epoch = time.time()
            while b.mdio_read(0xb016) != 0x40:  # fault
                print('b016=', hex(b.mdio_read(0xb016)))
                print('b01e=', hex(b.mdio_read(0xb01e)))            
                print('dsp temp', b.mdio_read(0x900e) / 256)
                if (time.time() - epoch > 30):
                    break
                time.sleep(1)
            self.assertEqual(b.mdio_read(0xb016), 0x40)
            self.assertEqual(b.mdio_read(0x8000), 0x19)
            self.assertEqual(b.mdio_read(0xb01e) >> 7 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 7 & 1, 1)
            self.assertEqual(b.mdio_read(0xb024) >> 7 & 1, 0)

        cfg.config['Common']['max_dsp_junction_temp'] = 105
        cfg.save()
        # downloadConfigFile(flash, 'test-ori-cfg.xlsx')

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

    def est_mdio_write_stress(self):  
        print('current mdio_speed=', b.mdio_speed)
        if (b.mdio_speed != 2):
            print('set mdio_speed = 2')
            b.mdio_speed = 2
        self.assertEqual(b.mdio_speed, 2) # 0:1M, 1:2.5M, 2:4.5M       
        print('MDIOX')
        limit = 10
        for index in range(limit):
            print('index=', index)
            self.assertEqual(b.mdiox_stress_test(0xbc01, 5000), 'pass')

        print('MDIOY')
        limit = 10
        for index in range(limit):
            print('index=', index)
            self.assertEqual(b.mdioy_stress_test(0xbd00, 256, random.randint(0, 0x100)), 'pass')
            # self.assertEqual(b.mdioy_stress_test(0xbc00, 512, index), 'pass')
    
    def test_timing_module_high_power_down(self):  
        result = []      
        limit = 50
        log_file = open("chameleon-lowpwr-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, lopwr_time\n")
        for index in range(limit):
            print('index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            wait_module_ready(300)
            b.MOD_LOPWR = 1
            wait_module_lopwr_time = wait_module_lopwr(100)
            result.append(wait_module_lopwr_time)
            log_file.write('{},{}\n'.format(time.strftime("%Y%m%d%H%M%S"),wait_module_lopwr_time))
            log_file.flush()
        print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))
        log_file.write('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))
        log_file.close()

    def est_timing_module_SW_high_power_down(self):  
        result = []      
        limit = 1
        log_file = open("chameleon-lowpwr-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file.write("Time, lopwr_time\n")
        for index in range(limit):
            print('index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            wait_module_ready(300)
            b.mdio_write_bit(0xb010,14,1)
            wait_module_lopwr_time = wait_module_lopwr(100)
            result.append(wait_module_lopwr_time)
            log_file.write('{},{}\n'.format(time.strftime("%Y%m%d%H%M%S"),wait_module_lopwr_time))
            log_file.flush()
        print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))
        log_file.write('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))
        log_file.close()

    def est_timing_module_lowpwr(self):  
        result = []      
        limit = 200
        for index in range(limit):
            print('index=', index)
            power_cycle(1)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            wait_module_hipwrup(300)
            val = random.uniform(0, 3)
            print('wait time:''{:.8f}\n'.format(val))
            time.sleep(val)
            b.MOD_LOPWR = 1
            wait_module_lopwr_time = wait_module_lopwr(10)
            if (wait_module_lopwr_time) :
                result.append(wait_module_lopwr_time)
            else :
                break
        print('max={:.3f}, min={:.3f}, avg={:.3f}'.format(max(result), min(result), sum(result) / limit))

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

    def est_prg_alarm(self):
        for i in [1, 2, 4, 10]: # 3
            print('index=', i)
            power_cycle(1)
            time.sleep(1)
            prg_alarm_src = i # 1:HIPWR_ON, 2:READY, 3:Fault, 4:RX_LOS, 10:Module Write Ready
            b.mdio_write(0xb008, prg_alarm_src)
            b.mdio_write(0xb009, prg_alarm_src)
            b.mdio_write(0xb00a, prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb008), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb009), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb00a), prg_alarm_src)

            if prg_alarm_src == 1:
                b.MOD_LOPWR = 0
                self.assertNotEqual(wait_module_txoff(200), False)
            elif prg_alarm_src == 2:
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                self.assertNotEqual(wait_module_ready(200), False)
            elif prg_alarm_src == 3:
                self.assertTrue(trap_into_fault(30))
            elif prg_alarm_src == 4:
                b.MOD_LOPWR = 0
                b.TX_DIS = 0
                self.assertNotEqual(wait_module_ready(200), False)
                b.TX_DIS = 1
                self.assertNotEqual(wait_module_lopwr(200), False)
                self.assertEqual(b.RX_LOS, 1)
            elif prg_alarm_src == 10:
                pass
            else:
                print('invalid prg_alarm_src=', prg_alarm_src)
                self.assertTrue(False)

            self.assertEqual(b.mdio_read(0xb008), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb009), prg_alarm_src)
            self.assertEqual(b.mdio_read(0xb00a), prg_alarm_src)
            self.assertEqual(b.PRG_ALRM1, 1)
            self.assertEqual(b.PRG_ALRM2, 1)
            self.assertEqual(b.PRG_ALRM3, 1)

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

    def est_set_frequency_channel(self):
        for i in range(2):
            print("0xb400=", b.mdio_read(0xb400))
            b.mdio_write(0xb400, 0xa016)
            print("new 0xb400=", b.mdio_read(0xb400))
            sys.exit()

            print("After lower power ,the current status is: ", b.mdio_read(0xb016))
            time.sleep(0.01)
            b.mdio_write(0xb010, 0)
            print(b.mdio_read(0xb016))
            check_module_ready("soft_low_power")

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

    def est_vdd(self):
        #log_file = open("vdd-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        #log_file.write('tx_power, vcc, case_temp, gain_0, current_pi_0, target_pi_0, gain_1, current_pi_1, target_pi_1, gain_2, current_pi_2, target_pi_2, gain_3, current_pi_3, target_pi_3,pre-fec-ber,post-fec-cwc, delta_0, gain_delta_0, real_gain0  \n')

        log_file = open(
            "vdd-{}.txt".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        #log_file.write('tx_power, vcc, case_temp, gain_0, current_pi_0, target_pi_0, gain_1, current_pi_1, target_pi_1, gain_2, current_pi_2, target_pi_2, gain_3, current_pi_3, target_pi_3,pre-fec-ber,post-fec-cwc, delta_0, gain_delta_0, real_gain0  \n')

        count = 2
        bad_count = 0
        # logs = bytearray()
        # logs.extend("abbb")
        # logs.extend("ddddd")
        # print(logs)
        # sys.exit();

        log_file_csv = open(
            "vdd-ber-log{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file_csv.write("Time, CHA BITs_Egress, CHA ERRORs_Egress, "
                           "CHC BITs_Egress, CHC ERRORs_Egress, "
                           "CHA Post_Egress, CHC Post_Egress, "
                           "CHA BITs_Ingress, CHA ERRORs_Ingress, "
                           "CHC BITs_Ingress, CHC ERRORs_Ingress, "
                           "CHA Post_Ingress, CHC Post_Ingress, "
                           "CHA PRBS_BITs_Egress, CHA PRBS_ERRORs_Egress, "
                           "CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress, "
                           "CHA PRBS_BITs_Ingress, CHA PRBS_ERRORs_Ingress, "
                           "CHC PRBS_BITs_Ingress, CHC PRBS_ERRORs_Ingress\n")
        #log_file.write('Time, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')

        for i in range(count):
            # module_hardware_reset()
            power_cycle(30)
            time.sleep(5)
            # check_module_ready("Hardware_reset")
            begval = time.time()
            sflag = False
            for ii in range(200):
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
                print("Module cannot enter Ready")
                bad_count += 1
                log_info = log.read()
                print(log_info)
                log_file.write("idx={}, Error\n".format(i))
                log_file.write("log_info={}\n".format(log_info))
                log_file.flush()
                continue

            runval = int(endval - begval)
            print("The timing to module ready is:", runval)
            # wait_dsp_locked()
            #print ("DSP locked!")
            start = time.time()
            locked = True
            while b.mdio_read(0x9007) != 0xff:
                time.sleep(1)
                print('wait dsp locked...')
                if time.time() - start > 200:
                    locked = False
                    break

            if locked == False:
                bad_count += 1
                log_info = log.read()
                print(log_info)
                log_file.write("idx={}, Error\n".format(i))
                log_file.write("log_info={}\n".format(log_info))
                continue

            print('dsp_use_channel_1', dsp.get_ch1_id())
            print('dsp_use_channel_2', dsp.get_ch2_id())
            ch1 = dsp.get_ch1_id()
            ch2 = dsp.get_ch2_id()

            b.mdio_write(0x906A, 0)
            dsp.SetHostIngressLanePolarity(0x62)
            time.sleep(3)
            dsp.SetOtuClientTestPatternGeneratorConfig(ch1, 1, 7, 0, 1)
            dsp.SetOtuClientTestPatternGeneratorConfig(ch2, 1, 7, 0, 1)
            dsp.SetOtuClientTestPatternCheckerConfig(ch1, 1, 7, 1)
            dsp.SetOtuClientTestPatternCheckerConfig(ch2, 1, 7, 1)
            dsp.SetOtuClientTestPatternCheckerConfig(ch1, 2, 7, 1)
            dsp.SetOtuClientTestPatternCheckerConfig(ch2, 2, 7, 1)
            time.sleep(3)

            n = 0
            dsp.TriggerMonitors()
            time.sleep(5)
            dsp.TriggerMonitors()
            for n in range(10):
                cha_egr = dsp.get_error_correction_statistics(ch1, 2)
                chc_egr = dsp.get_error_correction_statistics(ch2, 2)
                cha_ingr = dsp.get_error_correction_statistics(ch1, 1)
                chc_ingr = dsp.get_error_correction_statistics(ch2, 1)
                cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(ch1, 2)
                chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(ch2, 2)
                cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(ch1, 1)
                chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(ch2, 1)

                log_file_csv.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                    time.strftime("%Y%m%d%H%M%S"),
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
                dsp.TriggerMonitors()
                log_file_csv.flush()
                print(n, cha_egr['accum_uncorrected_codeword_count'], chc_egr['accum_uncorrected_codeword_count'],
                      cha_ingr['accum_uncorrected_codeword_count'], chc_ingr['accum_uncorrected_codeword_count'])
                n += 1

            log_file.write("idx={}, Pass\n".format(i))
            log_file.flush()

        print('bad_count', bad_count)
        log_file.write(
            "result: total_count={}, bad_count={}\n".format(count, bad_count))

    # def est_GetLineOpticalChannelMonitorsAll(self):
    #     dsp.ControlTask(26, 1)
    #     dsp.ControlTask(27, 1)
    #     dsp.ControlTask(28, 1)
    #     dsp.ControlTask(31, 1)

    #     dsp.SetOpticalMonitorTriggerSource(0, 0)
    #     #dsp.SetOpticalMonitorTriggerSource(1, 1)
    #     rsp = dsp.get_OpticalMonitorTriggerSource()
    #     print(rsp)
    #     for index in range(0, 10):
    #         dsp.TriggerMonitors()
    #         rsp = dsp.get_LineOpticalChannelMonitorsAll()
    #         # print(rsp)
    #         print(rsp['cd_average'], rsp['dgd_average'], rsp['pdl_average'], rsp['q_average'], rsp['cfo_average'], rsp['osnr_average'])
    #         print(rsp['cd_min'], rsp['dgd_min'], rsp['pdl_min'], rsp['q_min'], rsp['cfo_min'], rsp['osnr_min'])
    #         print(rsp['cd_max'], rsp['dgd_max'], rsp['pdl_max'], rsp['q_max'], rsp['cfo_max'], rsp['osnr_max'])
    #         print(rsp['rx_angle_max_h'], rsp['mer_max'])
    #         print("\n")
    #         time.sleep(3)

    #     dsp.ControlTask(26, 0)
    #     dsp.ControlTask(27, 0)
    #     dsp.ControlTask(28, 0)
    #     dsp.ControlTask(31, 0)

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
            wait_dsp_locked()
            zr_ber()
            b.pin_set('LPW', 1)
            time.sleep(1)
            b.mdio_write(0x900B, 0x400)
            b.pin_set('LPW', 0)
            check_module_ready()
            wait_dsp_locked()
            ber()

    @classmethod
    def tearDownClass(cls):
        pass


# Function list
def is_Ready_MSA():
    return b.mdio_read(0xB016) == 0x20


def is_TxOff_MSA():
    return b.mdio_read(0xB016) == 1 << 3


def trap_into_fault(timeout = 30):
    # b.mdio_write_bit(0x900a, 3, 1)
    # time.sleep(1)
    # epoch = time.time()
    # while b.mdio_read(0xb016) != 1 << 6:
    #     if time.time() - epoch > 3:
    #         print("can not enter fault")
    #         return False
    # print("enter fault ok")
    b.voltage = 3.595
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x40:  # fault
        print('b016=', hex(b.mdio_read(0xb016)))
        print('b01e=', hex(b.mdio_read(0xb01e)))            
        if time.time() - epoch > timeout:
            return False
        time.sleep(1)
    return True


def check_module_ready(op="power_cycle"):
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


def wait_dsp_is_ready():
    start = time.time()
    while b.mdio_read(0x9d7f) != 9:
        time.sleep(1)
        print('wait dsp is ready...')

def wait_dsp_ready(dsp, timeout):
    start = time.time()
    i = 0
    while 9 != dsp.state():
        time.sleep(1)
        print('wait dsp ready...', i)
        i += 1
        if time.time() - start > timeout:
            return False
    return True

# def wait_dsp_locked():
#     start = time.time()
#     while b.mdio_read(0x9007) != 0xff:
#         time.sleep(1)
#         print('wait dsp locked...')
#         if time.time() - start > 600:
#             raise ValueError("dsp can not be locked")


def wait_dsp_locked(dsp, timeout):
    start = time.time()
    while dsp.get_ism_status() != 0xff:
        time.sleep(1)
        print('wait dsp locked...')
        if time.time() - start > timeout:
            return False
    return True

def wait_module_txoff(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x8: # txoff
        time.sleep(1)
        print('wait txoff...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_module_ready(timeout):
    epoch = time.time()
    i = 0
    while b.mdio_read(0xb016) != 0x20: # ready
        time.sleep(1)
        print('wait module ready...', i)
        print('9008=',bin(b.mdio_read(0x9008)), '9d7f=', b.mdio_read(0x9d7f), '9007=', b.mdio_read(0x9007))
        if time.time() - epoch > timeout:
            return False
        i += 1
    return time.time() - epoch

def wait_module_hipwrup(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x4:
        time.sleep(0.01)
        print('wait module hipwrup...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_module_hipwrdown(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x1000000:
        time.sleep(0.01)
        print('wait module hipwrup...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_module_lopwr(timeout):
    epoch = time.time()
    while b.mdio_read(0xb016) != 0x2: # lowpwr
        time.sleep(0.01)
        print('wait module lopwr...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_mdio_write_ready(timeout = 60):
    epoch = time.time()
    while not b.mdio_write_is_ready():
        time.sleep(1)
        print('wait_mdio_write_ready...')
        if time.time() - epoch > timeout:
            return False
    return time.time() - epoch

def wait_abc_locked(abc, timeout):
    start = time.time()
    while abc.stage_get_all() != 0x3f:
        time.sleep(1)
        print('wait abc locked...')
        if time.time() - start > timeout:
            return False
    return True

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
    b.mdio_write(0xb001, 0x1100)  # enter password
    # b.mdio_write(0xb000, 0x1234)
    # b.mdio_write(0xb001, 0x5678)
    while not b.mdio_write_is_ready():
        pass


def clear_user_password():
    b.mdio_write(0xb000, 0x0101)
    b.mdio_write(0xb001, 0x0000)  # enter wrong password to clear password
    while not b.mdio_write_is_ready():
        pass


def switchWM():
    wait_dsp_locked()
    print(b.mdio_read(0xb400))
    print("Begin to switch wavelength")
    val = random.randint(41429, 41729)
    val = int(hex(val), 16)
    b.mdio_write(0xb400, val)
    print(b.mdio_read(0xb400))
    time.sleep(15)
    wait_dsp_locked()


def testvoa_off_on():
    n7752A = ModelN7752A('GPIB0::20::INSTR', 1)
    # print (n7752A.get_frequency())
    # print (n7752A.is_enabled())
    print("begin to off/on voa and check ber")
    n7752A.enable(False)
    time.sleep(5)
    n7752A.enable(True)
    time.sleep(5)
    wait_dsp_locked()


def ber_file(filename):
    print("Begin to test ber")
    b.mdio_write(0x906A, 0)
    dsp.SetHostIngressLanePolarity(0x62)
    time.sleep(3)
    dsp.SetOtuClientTestPatternGeneratorConfig(0, 1, 7, 0, 1)
    dsp.SetOtuClientTestPatternGeneratorConfig(2, 1, 7, 0, 1)
    dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 1)
    dsp.SetOtuClientTestPatternCheckerConfig(2, 1, 7, 1)
    dsp.SetOtuClientTestPatternCheckerConfig(0, 2, 7, 1)
    dsp.SetOtuClientTestPatternCheckerConfig(2, 2, 7, 1)

    time.sleep(3)

    log_file = open(filename, 'w')
    log_file.write("Time, CHA BITs_Egress, CHA ERRORs_Egress, "
                   "CHC BITs_Egress, CHC ERRORs_Egress, "
                   "CHA Post_Egress, CHC Post_Egress, "
                   "CHA BITs_Ingress, CHA ERRORs_Ingress, "
                   "CHC BITs_Ingress, CHC ERRORs_Ingress, "
                   "CHA Post_Ingress, CHC Post_Ingress, "
                   "CHA PRBS_BITs_Egress, CHA PRBS_ERRORs_Egress, "
                   "CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress, "
                   "CHA PRBS_BITs_Ingress, CHA PRBS_ERRORs_Ingress, "
                   "CHC PRBS_BITs_Ingress, CHC PRBS_ERRORs_Ingress\n")
    #log_file.write('Time, CDM TEC, CASE Temp, PCB temp, uMOD_DAC, PHO_XI, PHO_XQ, PHO_XP, PHO_YI, PHO_YQ, PHO_YP, XI_Demod, XQ_Demod, XP_Demod, YI_Demod, YQ_Demod, YP_Demod\n')

    i = 0
    dsp.TriggerMonitors()
    time.sleep(5)
    dsp.TriggerMonitors()
    for i in range(21):
        cha_egr = dsp.get_error_correction_statistics(0, 2)
        chc_egr = dsp.get_error_correction_statistics(2, 2)
        cha_ingr = dsp.get_error_correction_statistics(0, 1)
        chc_ingr = dsp.get_error_correction_statistics(2, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0, 2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2, 2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0, 1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2, 1)

        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
            time.strftime("%Y%m%d%H%M%S"),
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
        dsp.TriggerMonitors()
        log_file.flush()
        print(i)
        i += 1


def ber():
    ber_file("Chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")))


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


if __name__ == '__main__':
    import configparser
    cf = configparser.ConfigParser()
    if os.path.exists("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("C:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini"):
        cf.read("D:/NEO-GUI-Runtime-Win64/CFP2-DCO-Chameleon/Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    elif os.path.exists("../Webview/python/settings.ini"):
        cf.read("../Webview/python/settings.ini")
        SER_PORT = cf.get("device", "port")
    else:
        SER_PORT = 'COM4'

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
    config = Config(b)
    cfg = Configuration(b)
    cfg.load()
    if cfg.config['Common']['crc32_common'] == 0xffffffff:
        print('use old config table')
        cfg = ConfigurationOld(b)
        cfg.load()
    else:
        print('use new config table')
    unittest.main()
    