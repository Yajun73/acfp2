# coding=utf8
import os
import time
import sys
import matplotlib.pyplot as plt
from math import *
from collections import deque
import numpy as np
import random
import struct
import csv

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
from chameleon.aout2 import Aout2
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.canopus_api import CanopusApi
from chameleon.canopus import Canopus
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.version import Version
from chameleon.imc import IMC
from chameleon.config import Config
from chameleon.configuration import Configuration
from chameleon.nvr import NVR
from chameleon.canopus_enum import *
from chameleon.i2c1 import I2C1
from chameleon.ltc import LTC
from chameleon.eventlog import EventLog
from chameleon.odcc import ODCC
from chameleon.oha import OHA
from chameleon.cbreg import CBREG
import configparser
from sk_dsp_comm.iir_design_helper import *
from scipy import signal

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
# SER_PORT = 'COM3'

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
imc = IMC(b)
elog = EventLog(b)
odcc = ODCC(b)
oha = OHA(b)
cb = CBREG(b)
result_tuning = {}


"""
SNR = 32.5
ca.SetSnrGaussianNoiseGeneratorConfig(1,snr1=int(SNR*2**16),snr2=int(SNR*2**16),scale_factor=0)
import sys
import math
import os
import struct
import time
from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.version import Version
from chameleon.canopus_api import CanopusApi
from chameleon.configuration import Configuration
from chameleon.canopus import Canopus
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.upgrade import Upgrade
from chameleon.i2c1 import I2C1
from chameleon.ltc import LTC
from chameleon.imc import IMC
from chameleon.cdm import CDM
from chameleon.itla import ITLA
from chameleon.abc import ABC
from chameleon.apc import APC
from chameleon.log import Log
from chameleon.eventlog import EventLog

b = Broker()
b.port='COM25'
flash = Flash(b)
upgrade = Upgrade(b)
i2c1 = I2C1(b)
ltc = LTC(b)
imc=IMC(b)
dsp = Canopus(b)
cdm = CDM(b)
itla = ITLA(b)
abc=ABC(b)
ca = CanopusApi(dsp)
log = Log(b)
apc = APC(b)
version =Version(b)
elog = EventLog(b)

umod_spi_rstn = DPin(b, 'UMOD_SPI_RST')
 
bin1 = "../Release/0x01020101/MERGE_0x01020101_o_dsp.bin"
bin2 = "../Release/0x01020102/MERGE_0x01020102_o_dsp.bin"

tx_dis = DPin(b,'TX_DIS')
lowpwr_n = DPin(b,'LOW_PWR_MAIN')
en_ps = DPin(b, 'EN_PS')
en_5v_tx = DPin(b, 'EN_5V_TX')
en_n4v = DPin(b,'EN_N4V')
en_15v = DPin(b,'EN_15V')
en_5v_rx = DPin(b, 'EN_5V_RX')
en_vdd = DPin(b,'EN_DSP_VDD')


soa_pw_dac = Aout(b, 'SOA_PW_DAC')
soa_pw_adc = Ain(b, 'SOA_PW_ADC')

soa_curr_dac = Aout(b, 'SOA_DAC')
soa_curr_adc = Ain(b, 'SOA_CURR_ADC')
soa_vol_adc = Ain(b, 'SOA_VOL_ADC')

b.mdio_write_bit(0xb010,10,1)
tx_5v_adc = Ain(b, 'TX_5V_ADC')

b.port='COM13'
flash = Flash(b)
upgrade = Upgrade(b)
tx_dis = DPin(b,'TX_DIS')
lowpwr_n = DPin(b,'LOW_PWR_MAIN')


b.mdio_write_bit(0xb010,10,1)
b.mdio_write(0x9302,1)  #Open PID_StatusRefresh

for i in range(6):
    print(abc.pid_get(i))

for i in range(6):
    abc.pid_set(i,(3e-6, 5e-6, 0, -2000, 2000))
for i in range(6):
    abc.pid_set(i,(1.2e-5, 2e-5, 0, -2000, 2000))
        
for j in range(6):
    print(b.mdio_read_float(0x9310 + 2 * j, 0))  # demod reg，little endian
for j in range(6):
    print(b.mdio_read_float(0x9310 + 2 * j, 0))  # demod reg，little endian
for i in range(6):
    print(abc.curr_demod(i))
    
hex(b.mdio_read(0xb01e))
hex(b.mdio_read(0x9008))
hex(b.mdio_read(0x9007))
hex(b.mdio_read(0xb016))
hex(b.mdio_read(0x930a))        # imc_abc.stage_get_all()
hex(b.mdio_read(0x92d4))        # imc_abc.stage_get_all(),huabin
int(b.mdio_read(0x930b))/1000   # MZ_MPD1_DC_ADC
b.mdio_read(0xd80b)             # fsm.point()

b.mdio_write(0xb400,0xa002)     # switch channel
hex(b.mdio_read(0xb400))        #read channel

bin(abc.stage_get_all())

(int(b.mdio_read(0xb4a0)) - 65536) / 100   # TXPOWER

b.mdio_read_float(0x9306,1)    # APC_Diff
int(b.mdio_read(0x9305))/1000   # TX_VOA_DAC 

XI_V = Aout(b, 'PH_XI_DAC')
XI_V.aval = 4.5
"""
def record_tx_rxpower(timeout=60):
    ver = Version(b)
    test_dir = "../../TestLog/RxLos_issue"
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    log_file = open(os.path.join(test_dir, "Rxpower-{}-FW({:#010x})-{}.csv".format(b.get_module_sn(),
                                                                                           ver.active_fw_version(),
                                                                                           time.strftime("%Y%m%d%H%M%S"))),
                         'a')
    log_file.write("time, txpower, rxpower, soa_curr_adc\n")
    soa_curr_adc = Ain(b,"SOA_CURR_ADC")
    log_file.flush()
    time_start = time.time()
    while 1:
        line = "{}, {:.3f}, {:.3f}, {:.3f},\n".format(time.time()-time_start,
                                                      ddm.tx_power,
                                                      ddm.rx_power,
                                                      soa_curr_adc.aval)
        print(line)
        log_file.write(line)
        log_file.flush()
        if (time.time() - time_start) > timeout:
            break
    log_file.close()

def GetLineIngressDspStatus_mse(avertimes=5):
    mse_mean_sum = 0.0
    for i in range(avertimes):
        ret = ca.GetLineIngressDspStatus()
        mse_mean = (ret['mse_hi'] + ret['mse_hq'] + ret['mse_vi']+ ret['mse_vq'])/4
        mse_mean_sum +=mse_mean
    return mse_mean_sum/avertimes

# record_mse(cycle=60,test_dir="../TestLog/ONSR_Stability")
def record_mse(cycle=60,test_dir=None):
    ver = Version(b)
    if test_dir is None:
        test_dir = "../../TestLog/ONSR_Stability"
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    avertimes = 5
    log_file = open(os.path.join(test_dir, "MSE(aver={})-{}-FW({:#010x})-{}.csv".format(avertimes,
                                                                                        b.get_module_sn(),
                                                                                        ver.active_fw_version(),
                                                                                        time.strftime("%Y%m%d%H%M%S"))),
                         'a')
    log_file.write("time, mse_mean\n")
    log_file.flush()
    mse_mean_min=0
    mse_mean_max=0
    osnr_min=0
    osnr_max=0
    time_start = time.time()
    for idx in range(cycle):
        mse_mean = GetLineIngressDspStatus_mse(avertimes)
        osnr = ddm.osnr
        if 0 == idx:
            mse_mean_min = mse_mean
            mse_mean_max = mse_mean
            osnr_min = osnr
            osnr_max= osnr
        else:
            if mse_mean < mse_mean_min:
                mse_mean_min = mse_mean
            if mse_mean > mse_mean_max:
                mse_mean = mse_mean
            if osnr < osnr_min:
                osnr_min = osnr
            if osnr > osnr_max:
                osnr_max = osnr
        line = "{:.3f}, {:.3f}, {:.3f}\n".format(   time.time()-time_start,
                                        mse_mean, osnr)
        print(line)
        log_file.write(line)
        log_file.flush()
    print("mse ripple = {:.3f}, osnr ripple = {:.3f}".format(mse_mean_max-mse_mean_min, osnr_max-osnr_min))
    log_file.close()

def GetLineIngressAgcStatus(avertimes=1):
    ret2 = {
        'amplitude_hi': 0,
        "amplitude_hq": 0,
        "amplitude_vi": 0,
        "amplitude_vq": 0,
        "gain_hi": 0,
        "gain_hq": 0,
        "gain_vi": 0,
        "gain_vq": 0,
    }
    for i in range(avertimes):
        ret = ca.GetLineIngressAgcStatus()
        for key in ret2.keys():
            ret2[key] += ret[key]
    for key in ret2.keys():
        # ret2[key] /= avertimes
        ret2[key] = int(ret2[key]/avertimes)
    return ret2

# def GetLineOpticalChannelMonitorsAll(avertimes=1):
#     ret2 = {
#         'sop_average': 0,
#         "sop_min": 0,
#         "sop_max": 0,
#     }
#     ret2_list = {
#         'sop_average': [],
#         "sop_min": [],
#         "sop_max": [],
#     }
#     for i in range(avertimes):
#         ret = ca.GetLineOpticalChannelMonitorsAll()
#         for key in ret2.keys():
#             ret2[key] += ret[key]
#             ret2_list[key].append(ret[key])
#     for key in ret2.keys():
#         # ret2[key] /= avertimes
#         ret2[key] = int(ret2[key]/avertimes)
#     return ret2,ret2_list

def getTEC_Aval(tec):
    r = 1000 * 10**(3892 * (1/(273.15+tec) - 1/(25+273.15)))
    aval = 2.5/(10000/r + 1)
    return aval

def test_captureAbnormalCD(timeout=600, log_dir="../../TestLog", log_en=True):
    import time
    timestart =time.time()
    loop = 0
    while 1:
        ret = ca.GetLineOpticalChannelMonitorsAll()
        cd_average = ret['cd_average']
        cd_min = ret['cd_min']
        cd_max = ret['cd_min']
        if 0 != cd_average or 0 != cd_min or 0 !=  cd_max:
            print("[ERR]:Abnormal CD, loop: {}, cd_average={}, cd_min={},cd_max={}".format(loop, cd_average,cd_min,cd_max))
            break
        else:
            print("[INFO]:\tloop: {}, \tcd_average={}, \tcd_min={}, \tcd_max={}".format(loop, cd_average,cd_min,cd_max))
        if time.time() - timestart > timeout:
            print("timeout, exit")
            break
        loop += 1

VENDOR_PRIVATE_MULTI_WORD_ADDR = [
    {0x9050,0x9051}, {0x9052,0x9055},
    {0x9056,0x9059},
    {0x905a,0x905b}, {0x905c,0x905d}, {0x905e,0x905f}, {0x9060,0x9061}, {0x9062,0x9063}, {0x9064,0x9065}, {0x9066,0x9067}, {0x9068,0x9069}, {0x906a,0x906b}, {0x906c,0x906d},
    {0x906e,0x9071}, {0x9072,0x9075}, {0x9076,0x9079}, {0x907a,0x907d}, {0x907e,0x9081}, {0x9082,0x9085}, {0x9086,0x9089}, {0x908a,0x908d}, {0x908e,0x9091}, {0x9092,0x9095},
    {0x9098,0x9099}, {0x909a,0x909b}, {0x909c,0x909d},
    {0x909e,0x90a1}, {0x90a2,0x90a5},
]
ODCC_PRIVATE_MULTI_WORD_ADDR=[
    {0x9441, 0x9442},
    {0x94dc, 0x94df}, {0x94E0, 0x94E3}, {0x94E5, 0x94E8}, {0x94E9, 0x94ec}, {0x94ee, 0x94f1}, {0x94f2, 0x94f5}, {0x9501, 0x9504}, {0x9505, 0x9508},
    {0x950a, 0x950d}, {0x950e, 0x9511}, {0x9513, 0x9516}, {0x9517, 0x951a},
]
VENDOR_0x9600_MULTI_WORD_ADDR=[
    {0x9630,0x9633}, {0x9634,0x9637}, {0x9638,0x963b}, {0x963c,0x963f}, {0x9640,0x9643}, {0x9644,0x9647}, {0x9648,0x964b}, {0x964c,0x964f},
    {0x9650,0x9653}, {0x9654,0x9657}, {0x9658,0x965b}, {0x965c,0x965f}, {0x9660,0x9663}, {0x9664,0x9667}, {0x9668,0x966b}, {0x966c,0x966f},
    {0x9670,0x9673}, {0x9674,0x9677}, {0x9678,0x967b}, {0x967c,0x967f}, {0x9680,0x9683}, {0x9684,0x9687}, {0x9688,0x968b},
    {0x968c,0x968d}, {0x9699,0x969a},
    {0x969b,0x969e}, {0x969f,0x96a2}, {0x96a3,0x96a6}, {0x96a7,0x96aa}, {0x96ab,0x96ae}, {0x96af,0x96b2}, {0x96b3,0x96b6}, {0x96b7,0x96ba},
    {0x96bb,0x96be}, {0x96bf,0x96c2}, {0x96c3,0x96c6}, {0x96c7,0x96ca}, {0x96cb,0x96ce}, {0x96cf,0x96d2}, {0x96d3,0x96d6}, {0x96d7,0x96da},
    {0x96db,0x96de}, {0x96df,0x96e2}, {0x96e3,0x96e6}, {0x96e7,0x96ea},]

def checklist2(reglist):
    for pack in reglist:
        packlist = list(pack)
        datasize = abs(packlist[1]- packlist[0])+1
        print(datasize)
        if(datasize%2):
            print("error")
            return False
    return True

def checklist(reglist):
    for pack in reglist:
        startaddr = 0
        endaddr = 0
        for idx,addr in enumerate(pack):
            if 0== idx:
                startaddr = addr
            else:
                endaddr = addr
        datasize = abs(endaddr - startaddr)+1
        print(datasize)
        if(datasize%2):
            print("error")
            return False
    return True

def getRxmpd(rxpower):
    if not b.is_vendor_verified():
        b.enter_vendor_password()
    rx_k = b.mdio_read_double_cfg(0xd00f)
    rx_b = b.mdio_read_double_cfg(0xd013)
    rxmpd_dval = int((rxpower - rx_b) / rx_k)
    rxmpd_aval = rxmpd_dval * 2.5/65535
    return rxmpd_dval, rxmpd_aval

def getRMSoffset(looptimes=10, avertimes=1):
    ret = {
        'amplitude_hi': {"min":0, 'max':0, 'mean':0, 'offset':0},
        "amplitude_hq": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "amplitude_vi": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "amplitude_vq": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "gain_hi": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "gain_hq": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "gain_vi": {"min":0, 'max':0, 'mean':0, 'offset':0},
        "gain_vq": {"min":0, 'max':0, 'mean':0, 'offset':0},
    }
    for idx in range(looptimes):
        ret1 = GetLineIngressAgcStatus(avertimes)
        for key in ret.keys():
            ret[key]['mean'] += ret1[key]
            if 0 == idx:
                ret[key]['min'] = ret1[key]
                ret[key]['max'] = ret1[key]
            else:
                if ret1[key] < ret[key]['min']:
                    ret[key]['min'] = ret1[key]
                if ret1[key] > ret[key]['max']:
                    ret[key]['max'] = ret1[key]
    for key in ret.keys():
        ret[key]['offset'] = ret[key]['max'] - ret[key]['min']
        # ret[key]['mean'] /= looptimes
        ret[key]['mean'] = int(ret[key]['mean'] / looptimes)
    return ret


# vga_base_dval_init = abc.vga_base
# def set_vga_gain(gain):
#     abc.vga_base = vga_base_dval_init*gain
#     abc.vga_debug_gain = gain
def test_dsp_state_lowpwr():
    check_module_ready()
    time_start = time.time()
    b.MOD_LOPWR = 1
    cb.cb9014_SetOtnMaintenanceSignalConfig(0,1)
    while 0!= dsp.state():
        time.sleep(0.001)
    print("state 9->0 used time:{}".format(time.time() - time_start))

def analysis_multi_vga(csv_dir,vga_dval_list=range(3,30+3,3),ph_list=range(6) ):

    for ph in ph_list:
        sum_log_name = csv_dir + '/' + 'sum_log_ph({}).csv'.format(ph)
        log_file = open(sum_log_name, 'w')
        header = 'phase,'
        for vga_set in vga_dval_list:
            header += ' adc_vga({}), filter_vga({}),'.format(vga_set,vga_set)
        log_file.write(header+'\n')
        demod_adc_raw_list = [0]* len(vga_dval_list)
        demod_adc_filter_origin_list = [0] * len(vga_dval_list)
        demod_sin_fw_list = [0] * len(vga_dval_list)
        demod_cos_fw_list = [0] * len(vga_dval_list)
        phase_list = [0] * len(vga_dval_list)
        for idx,vga_set in enumerate(vga_dval_list):
            log_file_name = "demod_VGA{}_PH{}.csv".format(vga_set, ph)
            data_log_path = csv_dir + '/'+ log_file_name
            demod_adc_raw_list[idx], demod_adc_filter_origin_list[idx], phase_list[idx], demod_sin_fw_list[idx], demod_cos_fw_list[idx] = read_demod_tab(data_log_path)
        for time_idx in range(len(demod_adc_raw_list[0])):
            line = '{},'.format(phase_list[0])
            for vga_idx,vga_set in enumerate(vga_dval_list):
                line += ' {}, {},'.format(demod_adc_raw_list[vga_idx][time_idx], demod_adc_filter_origin_list[vga_idx][time_idx])
            log_file.write(line + '\n')
            log_file.flush()
        log_file.close()


def sweep_vga(vga_dval_list=range(3,30+3,3),ph_list=range(6) ):
    run_ver = Version(b)
    fw_version = run_ver.active_fw_version()
    sn=b.get_module_sn()
    time_suffix = time.strftime("%Y%m%d-%H-%M-%S")
    #stable
    for vga_set in vga_dval_list:
        b.mdio_write(0xd44b, int(vga_set*100000.0/ 0xff) +1 )
        time.sleep(2)
        for ph in ph_list:
            log_file_name = "demod_VGA{}_PH{}.csv".format(vga_set,ph)
            log_dir='../../Release/ABC_Debug/VGA_Sweep/Stable/SN({})_FW({:#010x})_{}'.format(sn,fw_version,time_suffix)
            abc.export_stable_demod_tab(ph,log_dir=log_dir,log_file_name=log_file_name)
    #trans
    for vga_set in vga_dval_list:
        b.mdio_write(0xd44b, int(vga_set*100000.0/ 0xff) +1 )
        time.sleep(2)
        for ph in ph_list:
            log_file_name = "demod_VGA{}_PH{}.csv".format(vga_set, ph)
            log_dir = '../../Release/ABC_Debug/VGA_Sweep/Trans/SN({})_FW({:#010x})_{}'.format(sn, fw_version,
                                                                                        time_suffix)
            abc.export_transient_demod_tab(ph,log_dir=log_dir,log_file_name=log_file_name)
            time.sleep(2)   #wait for relock
def sweep_demod():
    xi = Aout(b, 'PH_XI_DAC')
    while 1:
        xi.aval = xi.aval+0.001
        print("xi={}, demod={}".format(xi.aval, abc.curr_demod(1)))

def get_demod():
     while 1:
        for i in range(6):
            print('{}={}'.format(i, abc.curr_demod(i)), end='\t')
        print()

def get_freq_domain(data,fs,gain):
    freq_filter = np.fft.fft(data)
    freq_filter = abs(freq_filter[0:int(len(freq_filter) / 2)])  # only select 1/2 data(0: fs/2)
    freq_normalization = freq_filter / gain  # normalization
    xfF = np.linspace(0, fs / 2, len(freq_filter))  # only select 1/2 data(0: fs/2)
    return xfF, freq_normalization

def demod_filter_compare(csv_path,b=None,a=None,plot_en=True, fs=160e6/4/283/2,f_parent=5235,f_child=3272):


    phase_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']

    demod_adc_raw, demod_adc_filter_origin, phase, demod_sin_fw, demod_cos_fw = read_demod_tab(csv_path)
    # design filter or use b,a in FW
    # fs = 160e6/4/283/2
    # f_parent = 5235
    # f_child = 3272
    if phase in [0,3]:
        f_low = f_parent*0.95
        f_high = f_parent*1.05
    else:
        f_low = f_child * 0.95
        f_high = f_child * 1.05

    if b==None and a==None:
        b, a = signal.butter(1, [2 * f_low / fs, 2 * f_high / fs], 'bandpass', analog=False, output='ba')

    print(b, a)
    # data_adc_filter = signal.filtfilt(b, a, data_adc)
    # data_adc_filter = sos_filter_cascade(sos,data_adc)
    # data_adc_filter = filtfilt_FW(b,a,data_adc)
    demod_adc_filter = filtfilt_FW_order(b, a, demod_adc_raw)

    # calc demod with data from PC filter
    demod_sin_py_filter_PC, demod_cos_py_filter_PC, sin_wave, cos_wave = demod_calc(demod_adc_filter, phase,fs/f_parent,fs/f_child)
    # calc demod with data from FW filter
    demod_sin_py_filter_fw, demod_cos_py_filter_fw, sin_wave, cos_wave = demod_calc(demod_adc_filter_origin, phase,fs/f_parent,fs/f_child)

    print("demod_sin_py_filter_PC ={},demod_cos_py_filter_PC={},demod_sin_py_filter_fw ={},demod_cos_py_filter_fw={},".format(demod_sin_py_filter_PC,
                                                                      demod_cos_py_filter_PC,
                                                                      demod_sin_py_filter_fw,
                                                                      demod_cos_py_filter_fw))
    if plot_en:
        gain = 648 / 2
        # plot data adc
        data_adc_np = np.array(demod_adc_raw)
        mean_data = np.mean(data_adc_np)
        data_adc_ac = []
        for data in demod_adc_raw:
            data_adc_ac.append(data - mean_data)  # except dc

        xfF_adc_raw, freq_adc_raw = get_freq_domain(data_adc_ac, fs, gain)

        fig, ax = plt.subplots(6, 1, figsize=(12, 12))
        ax[0].plot(xfF_adc_raw, np.real(freq_adc_raw), 'r', label='adc normalization')
        ax[0].set_xlabel("Frequency [Hz]")
        ax[0].set_ylabel("Amplitude(adc_raw)")
        # ax[0].set_title(phase_name[phase])

        xfF_filter_pc, freq_filter_pc = get_freq_domain(demod_adc_filter, fs, gain)
        ax[1].plot(xfF_filter_pc, np.real(freq_filter_pc), 'r', label='freq_filter_pc')
        ax[1].set_xlabel("Frequency [Hz]")
        ax[1].set_ylabel("Amplitude(filter_pc)")

        xfF_filter_fw, freq_filter_fw = get_freq_domain(demod_adc_filter_origin, fs, gain)
        ax[2].plot(xfF_filter_fw, np.real(freq_filter_fw), 'r', label='freq_filter_fw')
        ax[2].set_xlabel("Frequency [Hz]")
        ax[2].set_ylabel("Amplitude(filter_fw)")

        # plot data adc
        x_data = np.arange(len(demod_adc_raw))
        ax[3].plot(x_data, demod_adc_raw, 'r')
        ax[3].set_xlabel("Time ")
        ax[3].set_ylabel("Amplitude(adc)")
        ax[3].set_title(phase_name[phase])

        ax[4].plot(x_data, demod_adc_filter, 'r')
        ax[4].set_xlabel("Time ")
        ax[4].set_ylabel("Amplitude(design_filter)")
        ax[4].set_title(phase_name[phase])

        ax[5].plot(x_data, demod_adc_filter_origin, 'r')
        ax[5].set_xlabel("Time ")
        ax[5].set_ylabel("Amplitude(orgin_filter)")
        # ax[4].set_title(phase_name[phase])

        plt.savefig(csv_path.replace('.csv', '_filter_compare.png'))
        plt.close()

def read_demod_tab(csv_path):
    demod_filter = []
    demod_adc = []
    phase = 0
    with open(csv_path) as f:
        f_csv = csv.reader(f)
        header = next(f_csv)
        for idx,row in enumerate(f_csv):
            demod_adc.append(int(row[1]))
            demod_filter.append(float(row[2]))
            if idx ==0:
                phase = int(row[0])
    # get demod in FW
    demod_sin_fw = demod_filter[0]
    demod_cos_fw = demod_filter[1]
    # clear demod in FW
    demod_filter[0] = 0
    demod_filter[1] = 0
    return demod_adc, demod_filter, phase,demod_sin_fw,demod_cos_fw

def demod_calc(demod_filter_data,phase,ABC_P_DIV=13.5,ABC_I_DIV=21.6,theta_p=160,theta_c=55,parent_f_div=1,vga_gain=1):
    '''
    :param demod_filter_data:  ABC_DATA_LEN(1080) points list
    :param phase:
    :return:
    '''
    # gen reference wave
    PI = 3.1415926

    div_list = [ABC_P_DIV, ABC_I_DIV, ABC_I_DIV, ABC_P_DIV, ABC_I_DIV, ABC_I_DIV, ]

    theta_list = [theta_p, theta_c, theta_c, theta_p, theta_c, theta_c]

    fDivlen = div_list[phase]
    usTheta = theta_list[phase]
    if phase in[0,3]:
        fDivlen = fDivlen*parent_f_div
    amp = 0x800/vga_gain
    sin_wave = [0] * 108
    cos_wave = [0] * 108
    for i in range(1,108 + 1):
        sin_wave[i - 1] = int(sin(2 * PI * i / fDivlen + PI * usTheta / 180.0) * amp)
        cos_wave[i - 1] = int(cos(2 * PI * i / fDivlen + PI * usTheta / 180.0) * amp)

    discard_idx1 = 3
    discard_idx2 = 1
    fCalcTempSine = 0
    fCalcTempCosine = 0
    fDemodDivisor = 5.0 / 65535 * 1000
    ABC_DATA_LEN = 1080
    ABC_LCM_LEN = 108

    for i in range(discard_idx1*ABC_LCM_LEN, ABC_DATA_LEN-discard_idx2*ABC_LCM_LEN):
        fCalcTempSine += demod_filter_data[i] * sin_wave[i%ABC_LCM_LEN]
        fCalcTempCosine += demod_filter_data[i] * cos_wave[i%ABC_LCM_LEN]
    pDemodBuff_sine = fCalcTempSine*fDemodDivisor/(ABC_DATA_LEN-(discard_idx1+discard_idx2)*ABC_LCM_LEN)
    pDemodBuff_cosine = fCalcTempCosine * fDemodDivisor / (ABC_DATA_LEN - (discard_idx1 + discard_idx2) * ABC_LCM_LEN)
    return pDemodBuff_sine, pDemodBuff_cosine, sin_wave, cos_wave

def demod_calc2(demod_filter_data,phase,FreqDivisor=None,theta_p=160,theta_c=55,amp=1):
    if FreqDivisor is None:
        FreqDivisor = [40, 24, 15, 120]
    # gen reference wave
    PI = 3.1415926

    theta_list = [theta_p, theta_c, theta_c, theta_p, theta_c, theta_c]

    fDivlen = FreqDivisor[2]
    usTheta = theta_list[phase]

    sin_wave = [0] * FreqDivisor[3]
    cos_wave = [0] * FreqDivisor[3]
    for i in range(FreqDivisor[3]):
        sin_wave[i] = float(sin(2 * PI * i / fDivlen + PI * usTheta / 180.0) * amp)
        cos_wave[i] = float(cos(2 * PI * i / fDivlen + PI * usTheta / 180.0) * amp)

    fCalcTempSine = 0
    fCalcTempCosine = 0
    pDemodBuff_sine = 0
    pDemodBuff_cosine = 0
    if phase in[0,3]:
        for i in range(FreqDivisor[3]):
            fCalcTempSine += demod_filter_data[i] * sin_wave[i]
            fCalcTempCosine += demod_filter_data[i] * cos_wave[i]
        pDemodBuff_sine = fCalcTempSine
        pDemodBuff_cosine = fCalcTempCosine
    else:
        discard_idx1 = 64   #start_pos
        discard_idx2 = 0

        fDemodDivisor = 1/(96-64)
        ABC_DATA_LEN = FreqDivisor[2]*96
        ABC_LCM_LEN = FreqDivisor[2]    #block_siz

        for i in range(discard_idx1*ABC_LCM_LEN, ABC_DATA_LEN-discard_idx2*ABC_LCM_LEN):
            fCalcTempSine += demod_filter_data[i] * sin_wave[i%ABC_LCM_LEN]
            fCalcTempCosine += demod_filter_data[i] * cos_wave[i%ABC_LCM_LEN]
        pDemodBuff_sine = fCalcTempSine*fDemodDivisor/(ABC_DATA_LEN-(discard_idx1+discard_idx2)*ABC_LCM_LEN)
        pDemodBuff_cosine = fCalcTempCosine * fDemodDivisor / (ABC_DATA_LEN - (discard_idx1 + discard_idx2) * ABC_LCM_LEN)
    return pDemodBuff_sine, pDemodBuff_cosine, sin_wave, cos_wave

def calc_demod_compare(csv_path,plot_en=False):
    # read csv data
    demod_adc, demod_filter, phase, demod_sin_fw, demod_cos_fw = read_demod_tab(csv_path)
    # calc demod
    demod_sin_py, demod_cos_py, sin_wave, cos_wave = demod_calc(demod_filter,phase)

    print("sin_Python ={},cos_Python={},sin_FW ={},cos_FW={},".format(demod_sin_py,
                                                                      demod_cos_py,
                                                                      demod_sin_fw,
                                                                      demod_cos_fw))

    #plot
    if plot_en:
        fig, ax = plt.subplots(3, 1, figsize=(12, 12))
        x_data1 = np.arange(len(sin_wave))
        ax[0].plot(x_data1, sin_wave, 'r')
        # ax[0].set_xlabel("Time ")
        ax[0].set_ylabel("Amplitude(sin)")

        ax[1].plot(x_data1, cos_wave, 'r')
        # ax[1].set_xlabel("Time ")
        ax[1].set_ylabel("Amplitude(cos)")

        discard_idx1 = 3
        discard_idx2 = 1
        ABC_DATA_LEN = 1080
        ABC_LCM_LEN = 108
        demod_filter_calc = demod_filter[discard_idx1*ABC_LCM_LEN: ABC_DATA_LEN-discard_idx2*ABC_LCM_LEN]
        x_data2 = np.arange(len(demod_filter_calc))
        ax[2].plot(x_data2, demod_filter_calc, 'r')
        # ax[2].set_xlabel("Time ")
        ax[2].set_ylabel("Amplitude(filter)")

        ax[2].set_title("sin_Py ={},cos_Py={},sin_FW ={},cos_FW={},".format(demod_sin_py,
                                                                      demod_cos_py,
                                                                      demod_sin_fw,
                                                                      demod_cos_fw))
        plt.savefig(csv_path.replace('.csv', '_demod_compare.png'))

        plt.close()


def filtfilt_FW(b,a,pSrc): #b: fNum, a: fDen, 1 order butter filter
    pDst =[0]*len(pSrc)
    pDst[0] = 0
    pDst[1] = 0

    pfNum = b
    pfDen = a
    for i in range(2, len(pSrc)):

        pDst[i] = ((pfNum[0] * pSrc[i] + pfNum[1] * pSrc[i - 1] + pfNum[2] * pSrc[i - 2])
                   - pfDen[1] * pDst[i - 1] - pfDen[2] * pDst[i - 2]) / pfDen[0]
    return pDst


def filtfilt_FW_order(b, a, pSrc):  # b: fNum, a: fDen, 1 order butter filter
    order = len(b)
    pDst = [0] * len(pSrc)
    pDst[0] = 0
    pDst[1] = 0
    pDst[2] = 0
    pDst[3] = 0

    pfNum = b
    pfDen = a
    for i in range(4, len(pSrc)):
        b_sum = 0
        a_sum = 0
        for j in range(order):
            b_sum += pfNum[j] * pSrc[i - j]
        for k in range(1, order):
            a_sum += pfDen[k] * pDst[i - k]
        pDst[i] = (b_sum - a_sum) / pfDen[0]

    return pDst


def sos_filter(sos,input_array):
    numerator0 = sos[0]
    numerator1 = sos[1]
    numerator2 = sos[2]
    denominator1 = sos[4]
    denominator2 = sos[5]
    buffer1 = 0
    buffer2 = 0
    filter_output = [0]*len(input_array)
    for i in range(len(input_array)):
        input = input_array[i] - (denominator1 * buffer1) - (denominator2 * buffer2)
        filter_output[i] = (numerator1 * buffer1) + (numerator2 * buffer2) + input * numerator0
        buffer2 = buffer1
        buffer1 = input
    return filter_output

def sos_filter_cascade(sos,v):
    for s in sos:
        v = sos_filter(s,v)
    return v

def filter_design_butter(phase, parent_f_div =1, fs = 160e6 / 4 / 283 / 2,f_parent = 5235,f_child =   3272):
    from scipy import signal
    if phase in [0, 3]:
        if parent_f_div == 1:
            f_low = f_parent * 0.97
            f_high = f_parent * 1.03
        else:
            f_low = f_parent * 0.46
            f_high = f_parent * 0.51
    else:
        f_low = f_child * 0.96
        f_high = f_child * 1.04
    b, a = signal.butter(1, [2 * f_low / fs, 2 * f_high / fs], 'bandpass', analog=False, output='ba')
    print(b,a)

def filter_design(csv_path,plot_en=False,parent_f_div =2,fs = 160e6 / 4 / 283 / 2,f_parent = 5235,f_child =   3272):

    demod_adc_raw, demod_adc_filter_origin, phase, demod_sin_fw, demod_cos_fw = read_demod_tab(csv_path)

    # design filter or use b,a in FW
    # fs = 160e6 / 4 / 283 / 2
    # f_parent = 5235  #5235 [ 0.03101163  0.         -0.03101163] [ 1.         -1.55539604  0.93797674]
    # f_child =   3272  #3272  [ 0.01715481  0.         -0.01715481] [ 1.         -1.84743732  0.96569039]
    if phase in [0, 3]:
        if parent_f_div == 1:
            f_low = f_parent * 0.97
            f_high = f_parent * 1.03
        else:
            f_low = f_parent * 0.46
            f_high = f_parent * 0.51
    else:
        f_low = f_child * 0.96
        f_high = f_child * 1.04

    b, a = signal.butter(1, [2 * f_low / fs, 2 * f_high / fs], 'bandpass', analog=False, output='ba')
    print(b,a)
    phase_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
    # cutoff = [f_low, f_high]
    # if fs:
    #     for i in range(len(cutoff)):
    #         cutoff[i] = cutoff[i] / fs * 2
    # ecgFiltered = np.zeros(len(ecg))
    # sos = signal.cheby1(3, 0.01, cutoff, 'bandpass', output='sos')
    # sos = signal.butter(3, cutoff, 'bandpass', analog=False, output='sos')
    # print(sos)


    # b = [0.01150239,0,-0.01150239]
    # a = [1,-1.92383563,0.97699557]

    # data_adc_filter = signal.filtfilt(b, a, demod_adc_raw)
    # data_adc_filter = sos_filter_cascade(sos,data_adc)
    # data_adc_filter = filtfilt_FW(b,a,data_adc)
    data_adc_filter = filtfilt_FW_order(b, a, demod_adc_raw)
    # data_adc_np_input=np.array(data_adc)
    # data_adc_filter = signal.sosfiltfilt(sos, data_adc_np_input)

    demod_sin_design_filter, demod_cos_design_filter, sin_wave, cos_wave = demod_calc(data_adc_filter, phase,fs/f_parent,fs/f_child,theta_p=230,theta_c=55,parent_f_div=parent_f_div)
    demod_sin_origin_py, demod_cos_origin_py, sin_wave, cos_wave = demod_calc(demod_adc_filter_origin, phase,fs/f_parent,fs/f_child,theta_p=230,theta_c=55,parent_f_div=parent_f_div)

    print("demod_sin_design_filter ={:.2f}\tdemod_cos_design_filter={:.2f}\ndemod_sin_fw ={:.2f}\tdemod_cos_fw={:.2f}\ndemod_sin_origin_py={:.2f}\tdemod_cos_origin_py={:.2f},".format(demod_sin_design_filter,
                                                                      demod_cos_design_filter,
                                                                      demod_sin_fw,
                                                                      demod_cos_fw,
                                                                      demod_sin_origin_py,
                                                                                                            demod_cos_origin_py))
    sin_wave_1080=[0]*1080
    cos_wave_1080 = [0] * 1080
    for i in range(1080):
        sin_wave_1080[i] = sin_wave[i%108]/(0x800//20)
        cos_wave_1080[i] = cos_wave[i%108]/(0x800//20)
    '''
    >>> plt.figure
    >>> plt.plot(t, xn, 'b', alpha=0.75)
    >>> plt.plot(t, z, 'r--', t, z2, 'r', t, y, 'k')
    >>> plt.legend(('noisy signal', 'lfilter, once', 'lfilter, twice',
    ...             'filtfilt'), loc='best')
    >>> plt.grid(True)
    >>> plt.show()
    '''
    if plot_en:
        # plot data adc
        gain = 648 / 2
        data_adc_np = np.array(demod_adc_raw)
        mean_data = np.mean(data_adc_np)
        data_adc_ac = []
        for data in demod_adc_raw:
            data_adc_ac.append((data - mean_data)) # except dc

        xfF_adc_ac_raw, freq_adc_ac_raw = get_freq_domain(data_adc_ac, fs, gain)
        xfF_adc_filter, freq_adc_filter = get_freq_domain(data_adc_filter, fs, gain)
        xfF_adc_filter_fw, freq_adc_filter_fw = get_freq_domain(demod_adc_filter_origin, fs, gain)

        x_time = np.arange(len(data_adc_ac))

        # for i in range(len(xfF_adc_ac_raw)):
        #     xfF_adc_ac_raw[i] = xfF_adc_ac_raw[i]//1000
        #     xfF_adc_filter[i] = xfF_adc_ac_raw[i] // 1000
        #     xfF_adc_filter_fw[i] = xfF_adc_ac_raw[i] // 1000
        color_list = ['-r','-b','-y', '-g']
        plt.subplot(4, 1, 1)
        from matplotlib.pyplot import MultipleLocator
        plt.plot(xfF_adc_ac_raw, freq_adc_ac_raw, 'b', xfF_adc_filter, freq_adc_filter, 'r', xfF_adc_filter_fw, freq_adc_filter_fw, 'k')
        plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter'), loc='upper right',fontsize=7)
        plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
        x_major_locator = MultipleLocator(2000)
        ax = plt.gca()
        ax.xaxis.set_major_locator(x_major_locator)
        plt.title('freq domain_{}'.format(phase_name[phase]))

        plot_len = 108*2
        time_len_start = [108*3,108*5,108*7]
        time_len_end = [time_len_start[0]+plot_len,time_len_start[1]+plot_len,time_len_start[2]+plot_len]
        x_time_plot =[0]*len(time_len_start)
        data_adc_ac_plot =[0]*len(time_len_start)
        data_adc_filter_plot=[0]*len(time_len_start)
        demod_adc_filter_origin_plot=[0]*len(time_len_start)
        sin_wave_1080_plot = [0]*len(time_len_start)
        cos_wave_1080_plot = [0] * len(time_len_start)
        for i in range(len(time_len_start)):
            x_time_plot[i] = x_time[time_len_start[i]:time_len_end[i]]
            data_adc_ac_plot[i] = (data_adc_ac[time_len_start[i]:time_len_end[i]])
            data_adc_filter_plot[i] = (data_adc_filter[time_len_start[i]:time_len_end[i]])
            demod_adc_filter_origin_plot[i] = (demod_adc_filter_origin[time_len_start[i]:time_len_end[i]])
            sin_wave_1080_plot[i] = (sin_wave_1080[time_len_start[i]:time_len_end[i]])

        plt.subplot(4, 1, 2)
        plt.plot(
                # x_time_plot[0], data_adc_ac_plot[0], 'b',
                x_time_plot[0], data_adc_filter_plot[0], 'r',
                x_time_plot[0], demod_adc_filter_origin_plot[0], 'k',
                x_time_plot[0], sin_wave_1080_plot[0], 'y'
        )
        plt.legend((
            # 'adc_ac_raw',
            'designed_filter',
            'fw_filter',
            'sin_refer'
        ), loc='upper right',fontsize=7)
        plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
        plt.title('time domain_{}'.format(phase_name[phase]))
        plt.subplot(4, 1, 3)
        plt.plot(x_time_plot[1], data_adc_ac_plot[1], 'b', x_time_plot[1], data_adc_filter_plot[1], 'r', x_time_plot[1],
                 demod_adc_filter_origin_plot[1], 'k', x_time_plot[1],sin_wave_1080_plot[1], 'y')
        plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter','sin_refer'), loc='upper right',fontsize=7)
        plt.tick_params(labelsize=5)  # 调整坐标轴数字大小

        plt.subplot(4, 1, 4)
        plt.plot(x_time_plot[2], data_adc_ac_plot[2], 'b', x_time_plot[2], data_adc_filter_plot[2], 'r', x_time_plot[2],
                 demod_adc_filter_origin_plot[2], 'k', x_time_plot[2],sin_wave_1080_plot[2], 'y')
        plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter','sin_refer'), loc='upper right',fontsize=7)
        plt.tick_params(labelsize=5)  # 调整坐标轴数字大小

        plt.savefig(csv_path.replace('.csv', '_filter_design.png'))
        plt.close()

def filter_design2(csv_path, plot_en=False, fs=100e3, FreqDivisor=None, theta_p=160, theta_c=55, amp=1):

    if FreqDivisor is None:
        FreqDivisor = [40, 24, 15, 120]
    demod_adc_raw, demod_adc_filter_origin, phase, demod_sin_fw, demod_cos_fw = read_demod_tab(csv_path)

    f_parent = fs/FreqDivisor[2]
    f_child = fs/FreqDivisor[2]

    if phase in [0, 3]:
        f_low = f_parent * 0.97
        f_high = f_parent * 1.03

    else:
        f_low = f_child * 0.96
        f_high = f_child * 1.04

    b, a = signal.butter(1, [2 * f_low / fs, 2 * f_high / fs], 'bandpass', analog=False, output='ba')
    print(b,a)
    phase_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
    # cutoff = [f_low, f_high]
    # if fs:
    #     for i in range(len(cutoff)):
    #         cutoff[i] = cutoff[i] / fs * 2
    # ecgFiltered = np.zeros(len(ecg))
    # sos = signal.cheby1(3, 0.01, cutoff, 'bandpass', output='sos')
    # sos = signal.butter(3, cutoff, 'bandpass', analog=False, output='sos')
    # print(sos)


    # b = [0.01150239,0,-0.01150239]
    # a = [1,-1.92383563,0.97699557]

    # data_adc_filter = signal.filtfilt(b, a, demod_adc_raw)
    # data_adc_filter = sos_filter_cascade(sos,data_adc)
    # data_adc_filter = filtfilt_FW(b,a,data_adc)
    data_adc_filter = filtfilt_FW_order(b, a, demod_adc_raw)
    # data_adc_np_input=np.array(data_adc)
    # data_adc_filter = signal.sosfiltfilt(sos, data_adc_np_input)

    demod_sin_origin_py, demod_cos_origin_py, sin_wave, cos_wave = demod_calc2(demod_adc_filter_origin, phase, theta_p=theta_p, theta_c=theta_c, amp=amp)
    demod_sin_design_filter, demod_cos_design_filter, sin_wave, cos_wave = demod_calc2(data_adc_filter, phase,theta_p=theta_p,theta_c=theta_c, amp=amp)
    print("demod_sin_design_filter ={:.2f}\tdemod_cos_design_filter={:.2f}\ndemod_sin_fw ={:.2f}\tdemod_cos_fw={:.2f}\ndemod_sin_origin_py={:.2f}\tdemod_cos_origin_py={:.2f},".format(demod_sin_design_filter,
                                                                      demod_cos_design_filter,
                                                                      demod_sin_fw,
                                                                      demod_cos_fw,
                                                                      demod_sin_origin_py,
                                                                                                            demod_cos_origin_py))
    demod_total_len = FreqDivisor[2]*96
    sin_wave_total = [0] * demod_total_len
    cos_wave_total = [0] * demod_total_len
    for i in range(demod_total_len):
        sin_wave_total[i] = sin_wave[i%FreqDivisor[3]]
        cos_wave_total[i] = cos_wave[i%FreqDivisor[3]]
    '''
    >>> plt.figure
    >>> plt.plot(t, xn, 'b', alpha=0.75)
    >>> plt.plot(t, z, 'r--', t, z2, 'r', t, y, 'k')
    >>> plt.legend(('noisy signal', 'lfilter, once', 'lfilter, twice',
    ...             'filtfilt'), loc='best')
    >>> plt.grid(True)
    >>> plt.show()
    '''
    if plot_en:
        # plot data adc
        gain = 648 / 2
        data_adc_np = np.array(demod_adc_raw)
        mean_data = np.mean(data_adc_np)
        data_adc_ac = []
        for data in demod_adc_raw:
            data_adc_ac.append((data - mean_data)) # except dc

        xfF_adc_ac_raw, freq_adc_ac_raw = get_freq_domain(data_adc_ac, fs, gain)
        xfF_adc_filter, freq_adc_filter = get_freq_domain(data_adc_filter, fs, gain)
        xfF_adc_filter_fw, freq_adc_filter_fw = get_freq_domain(demod_adc_filter_origin, fs, gain)

        x_time = np.arange(len(data_adc_ac))

        # for i in range(len(xfF_adc_ac_raw)):
        #     xfF_adc_ac_raw[i] = xfF_adc_ac_raw[i]//1000
        #     xfF_adc_filter[i] = xfF_adc_ac_raw[i] // 1000
        #     xfF_adc_filter_fw[i] = xfF_adc_ac_raw[i] // 1000
        if phase in [0, 3]:
            plt.subplot(2, 1, 1)
        else:
            plt.subplot(4, 1, 1)
        from matplotlib.pyplot import MultipleLocator
        plt.plot(xfF_adc_ac_raw, freq_adc_ac_raw, 'b', xfF_adc_filter, freq_adc_filter, 'r', xfF_adc_filter_fw, freq_adc_filter_fw, 'k')
        plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter'), loc='upper right',fontsize=7)
        plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
        x_major_locator = MultipleLocator(2000)
        ax = plt.gca()
        ax.xaxis.set_major_locator(x_major_locator)
        plt.title('freq domain_{}'.format(phase_name[phase]))

        if phase in [0,3]:
            plt.subplot(2, 1, 2)
            plt.plot(
                x_time, data_adc_ac, 'b',
                x_time, data_adc_filter, 'r',
                x_time, demod_adc_filter_origin, 'k',
                x_time, sin_wave, 'y'
            )
            plt.legend((
                'adc_ac_raw',
                'designed_filter',
                'fw_filter',
                'sin_refer'
            ), loc='upper right', fontsize=7)
            plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
            plt.title('time domain_{}'.format(phase_name[phase]))
        else:
            plot_len = [FreqDivisor[2]*8, FreqDivisor[2]*12, FreqDivisor[2]*12]
            time_len_start = [FreqDivisor[2]*64,FreqDivisor[2]*(64+8),FreqDivisor[2]*(64+8+12)]
            time_len_end = [time_len_start[0]+plot_len[0],time_len_start[1]+plot_len[1],time_len_start[2]+plot_len[2]]
            x_time_plot =[0]*len(time_len_start)
            data_adc_ac_plot =[0]*len(time_len_start)
            data_adc_filter_plot=[0]*len(time_len_start)
            demod_adc_filter_origin_plot=[0]*len(time_len_start)
            sin_wave_total_plot = [0]*len(time_len_start)
            cos_wave_total_plot = [0] * len(time_len_start)
            for i in range(len(time_len_start)):
                x_time_plot[i] = x_time[time_len_start[i]:time_len_end[i]]
                data_adc_ac_plot[i] = (data_adc_ac[time_len_start[i]:time_len_end[i]])
                data_adc_filter_plot[i] = (data_adc_filter[time_len_start[i]:time_len_end[i]])
                demod_adc_filter_origin_plot[i] = (demod_adc_filter_origin[time_len_start[i]:time_len_end[i]])
                sin_wave_total_plot[i] = (sin_wave_total[time_len_start[i]:time_len_end[i]])

            plt.subplot(4, 1, 2)
            plt.plot(
                    # x_time_plot[0], data_adc_ac_plot[0], 'b',
                    # x_time_plot[0], data_adc_filter_plot[0], 'r',
                    x_time_plot[0], demod_adc_filter_origin_plot[0], 'k',
                    x_time_plot[0], sin_wave_total_plot[0], 'y'
            )
            plt.legend((
                # 'adc_ac_raw',
                # 'designed_filter',
                'fw_filter',
                'sin_refer'
            ), loc='upper right',fontsize=7)
            plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
            plt.title('time domain_{}'.format(phase_name[phase]))
            plt.subplot(4, 1, 3)
            plt.plot(x_time_plot[1], data_adc_ac_plot[1], 'b', x_time_plot[1], data_adc_filter_plot[1], 'r', x_time_plot[1],
                     demod_adc_filter_origin_plot[1], 'k', x_time_plot[1],sin_wave_total_plot[1], 'y')
            plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter','sin_refer'), loc='upper right',fontsize=7)
            plt.tick_params(labelsize=5)  # 调整坐标轴数字大小

            plt.subplot(4, 1, 4)
            plt.plot(x_time_plot[2], data_adc_ac_plot[2], 'b', x_time_plot[2], data_adc_filter_plot[2], 'r', x_time_plot[2],
                     demod_adc_filter_origin_plot[2], 'k', x_time_plot[2],sin_wave_total_plot[2], 'y')
            plt.legend(('adc_ac_raw', 'designed_filter', 'fw_filter','sin_refer'), loc='upper right',fontsize=7)
            plt.tick_params(labelsize=5)  # 调整坐标轴数字大小

        plt.savefig(csv_path.replace('.csv', '_filter_design.png'))
        plt.close()

def freq_domain(csv_path,fs):
    data_adc = []
    data_filter = []
    phase = 0
    phase_name = ['XP','XI', 'XQ', 'YP','YI','YQ']
    with open(csv_path) as f:
        f_csv = csv.reader(f)
        header = next(f_csv)
        for row in f_csv:
            data_adc.append(int(row[1]))
            data_filter.append(float(row[2]))
            phase = int(row[0])
    # print(data_filter)
    # return
    data_adc_np = np.array(data_adc)
    mean_data = np.mean(data_adc_np)
    data_adc1 = []
    for data in data_adc:
        data_adc1.append(data - mean_data)
    freq_adc = np.fft.fft(data_adc1)
    freq_adc = abs(freq_adc[0:int(len(freq_adc) / 2)]) # only select 1/2 data(0: fs/2)
    freq_adc_normalization = freq_adc/(648/2)  # normalization
    xfF1 = np.linspace(0, fs / 2, len(freq_adc)) # only select 1/2 data(0: fs/2)

    fig, ax = plt.subplots(5, 1, figsize=(12, 12))
    ax[0].plot(xfF1, np.real(freq_adc_normalization), 'r', label='adc normalization')
    ax[0].set_xlabel("Frequency [Hz]")
    ax[0].set_ylabel("Amplitude(adc)")
    ax[0].set_title(phase_name[phase])

    freq_filter = np.fft.fft(data_filter)
    freq_filter = abs(freq_filter[0:int(len(freq_filter) / 2)]) # only select 1/2 data(0: fs/2)
    freq_normalization = freq_filter/(648/2)                # normalization
    xfF = np.linspace(0, fs / 2, len(freq_filter))          # only select 1/2 data(0: fs/2)
    ax[1].plot(xfF, np.real(freq_normalization), 'r', label='filter normalization')
    ax[1].set_xlabel("Frequency [Hz]")
    ax[1].set_ylabel("Amplitude(filter)")
    ax[1].set_title(phase_name[phase])
    # plt.show()
    #plot data adc
    x_data = np.arange(len(data_adc))
    ax[2].plot(x_data, data_adc, 'r')
    ax[2].set_xlabel("Time ")
    ax[2].set_ylabel("Amplitude")
    ax[2].set_title(phase_name[phase])

    x_data = np.arange(len(data_filter))
    ax[3].plot(x_data, data_filter, 'r')
    ax[3].set_xlabel("Time ")
    ax[3].set_ylabel("Amplitude")
    ax[3].set_title(phase_name[phase])
    f_target = 3272
    f_target_low = f_target*0.90
    f_target_high = f_target*1.10
    b,a = signal.butter(1,[2*f_target_low/fs, 2*f_target_high/fs], 'bandpass', analog=False, output='ba')
    data_adc_filter = signal.filtfilt(b, a, data_adc)
    ax[4].plot(x_data, data_adc_filter, 'r')
    ax[4].set_xlabel("Time ")
    ax[4].set_ylabel("Amplitude")
    ax[4].set_title(phase_name[phase])
    plt.savefig(csv_path.replace('csv', 'png'))
    plt.close()

# Below is the Python code to dump ECID info on the modules in Neo manufacture line, please be noted and once you get the registers dump value please send to us,
def read_ECID(ca, row = 219):
    ca.UpdateOneRegister(0x96821008, 1<<23, 1<<23)
    ca.UpdateOneRegister(0x96821004, 0x1E<<16, 0x7FF<<16)
    ca.UpdateOneRegister(0x96821004, 0x32<<0, 0x7FF<<0)
    ca.UpdateOneRegister(0x96821000, 1<<1, 1<<1 )
    ca.UpdateOneRegister(0x96821000, 0<<17, 7<<17 )
    reg = (ca.ReadRegister(0x96821000)['value'] >> 4) &(0x1FFF)
    reg = ((reg & 0xFF00) |  row)
    ca.UpdateOneRegister(0x96821000, reg<<4, 0x1fff<<4)
    ca.UpdateOneRegister(0x96821000, 2<<17, 7<<17)
    ca.UpdateOneRegister(0x96821000, 0<<1, 1<<1 )
    pgm_done = 0
    t_out = 0
    while ((pgm_done == 0) and (t_out<500)):
        pgm_done = ca.ReadRegister(0x9682100c)['value'] & 1
        t_out += 1
        print("pgm in process, t_out={}".format(t_out))
    assert(t_out<500)
    value = (ca.ReadRegister(0x96821010)['value'])
    print(value)
    return value

def temp():
    while True:
        print("cdm tie:{},cdm tec:{},case:{}".format( b.mdio_read(0x921e)/256.0,
                                                      b.mdio_read(0x921F)/256.0,
                                                      b.mdio_read(0xb02f)/256.0))
        time.sleep(1)

def temp_test():
    b.mdio_write(0xb000, 34661)
    b.mdio_write(0xb001, 17185)
    b.mdio_write(0xd058, 110)
    b.mdio_write(0xd05a, 80)
    b.mdio_write(0x9000, 5)
    time.sleep(5)
    # please power reset module after 5 seconds
    b.btn_set_cfpwroff(1)
    time.sleep(2)
    b.btn_set_cfpwroff(0)

def cdm_monitor():
    check_module_ready()
    data_gain = []
    data_pkd = []
    for i in range(4):
        data_gain.append(deque(maxlen=50))
        data_pkd.append(deque(maxlen=50))
    while True:
        plt.clf()
        gain =[]
        pkd = []
        for ch in range(4):
            gain.append(cdm.drv.gain_get(ch))
            pkd.append(cdm.drv.peak_detector(ch))
            data_gain[ch].append(gain[ch])
            data_pkd[ch].append(pkd[ch])
        print("gain={}, \tpeakdetector={}".format(gain,pkd))
        color_list = ['-r','-b','-y', '-g']
        plt.subplot(1, 2, 1)
        for i in range(4):
            plt.plot(data_gain[i], color_list[i])

        plt.title('gain')

        plt.subplot(1, 2, 2)
        for i in range(4):
            plt.plot(data_pkd[i], color_list[i])
        plt.title('peakdetector')
        plt.pause(0.01)

def txvoa_sweep():
    b.MOD_LOPWR = 0
    b.TX_DIS = 0
    b.wait_register(0xb016,0x20,180)
    apc.service = 0
    ver = Version(b)
    soa_dac = Aout(b, 'SOA_DAC')
    voa_dac = Aout(b, 'TX_VOA_DAC')
    soa_dac.aval = 0.3
    test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/TXVOA_Sweep/record_SN({})_FW({})".format(
        get_module_sn(), hex(ver.val['active']))
    print(test_dir)
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    log_file = open(os.path.join(test_dir, "log_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
    log_file.write('txvoa, tx_power, att\n')
    max_pwr=0
    for val in range(0,71,1):
        voa_set = val/10
        voa_dac.aval= voa_set
        time.sleep(0.5)
        txpower = ddm.tx_power
        if val==0:
            max_pwr = txpower
        log_str = "{}, {}, {}\n".format(voa_set, txpower, max_pwr-txpower)
        print(log_str)
        log_file.write(log_str)
        log_file.flush()

def ReadRegister_test(regaddr):
    request = b'\x0c\x00\xe4\x01\x08\x00\x00\x00' + struct.pack('<I', regaddr)
    while 0x0203 == b.mdio_read(0x9c00):
        time.sleep(0.001)
    txlen = len(request)
    i = 0
    while i < (txlen / 2):
        b.mdio_write(0x9c03 + i, (request[2 * i]) | (request[2 * i + 1] << 8))
        print("{:#x} = {:#x}".format(0x9c03 + i,(request[2 * i]) | (request[2 * i + 1] << 8)))
        i += 1
    if txlen % 2:
        b.mdio_write(0x9c03 + i, request[2 * i])
        print("{:#x} = {:#x}".format(0x9c03 + i, request[2 * i]))
        i += 1
    b.mdio_write(0x9c02, 0x02)

    b.mdio_write(0x9c01, i + 1)  # payload size
    print("{:#x} = {:#x}".format(0x9c01, i + 1))
    b.mdio_write(0x9c00, 0x0f07)
    while 0x0203 == b.mdio_read(0x9c00):
        time.sleep(0.001)
    resArray = []
    rxlen = b.mdio_read(0x9c01)
    i = 0
    while i < rxlen:
        data = b.mdio_read(0x9c02 + i)
        print("{:#x} = {:#x}".format(0x9c02+ i, data))
        resArray.append(data >> 8)
        resArray.append(data & 0xFF)
        i += 1
    response = struct.pack('%sB' % len(resArray), *resArray)
    return struct.unpack('<I', response[0x04:0x08])[0]

def ReadRegister(regaddr):
    while 0x0203 == b.mdio_read(0x9c00):
        time.sleep(0.001)
    b.mdio_write(0x9c03,0xc)
    b.mdio_write(0x9c04, 0x1e4)
    b.mdio_write(0x9c05, 0x8)
    b.mdio_write(0x9c06, 0x0)
    b.mdio_write(0x9c07, regaddr & 0xffff)
    b.mdio_write(0x9c08, regaddr >> 16)
    b.mdio_write(0x9c02, 0x02)
    b.mdio_write(0x9c01, 7)
    b.mdio_write(0x9c00, 0x0f07)
    while 0x0203 == b.mdio_read(0x9c00):
        time.sleep(0.001)
    val_9c04 = b.mdio_read(0x9c04)
    val_9c05 = b.mdio_read(0x9c05)
    return ((val_9c05 & 0xff) << 24) | ((val_9c05 >> 8 & 0xff) << 16) | ((val_9c04 & 0xff) << 8) | ((val_9c04 >> 8 & 0xff) << 0)


def test_b01d_b023(cycle):
    for i in range(cycle):
        b.wait_register_bit(0xb023,2,1,2,0.1,True)
        print("b01d.bit2={}\tb023.bit2={}".format(1&(b.mdio_read(0xb01d)>>2),1&(b.mdio_read(0xb023)>>2)))


def gen_key():
    keyvalue = []
    for i in range(32):
        keyvalue.append(random.randint(0, 255))
    return keyvalue


def encrypt_config(mode=2, sw_mode=1):
    for framer in [0,1,2,3]:
        for dir in [1,2]:
            print(cb.cb90A7_SetEncryptionConfig(framer,dir,mode,sw_mode,0xffffffffffffffff,1))


def encrypt_config_spi_key(dir,key):
    for i in [0, 1, 2, 3]:
        print(cb.cb90AC_SetEncryptionKeySwitch(i, dir,key,1,0))


def test_encryption_dual(port1='COM3', port2='COM4', avail_chan=range(4),mode=Encryption_Modes.ENCR_AUTH, sw_mode=0,key=None):
    b1 = Broker()
    b1.port = port1
    cb1 = CBREG(b1)
    b2 = Broker()
    b2.port = port2
    cb2 = CBREG(b2)
    MODELIST = ["IV Counter Based", "SPI Based"]
    print("key sw mode: {}".format(MODELIST[sw_mode]))
    print("SetEncryptionConfig")
    for channel in avail_chan:
        for direction in [1, 2]:
            print(cb1.cb90A7_SetEncryptionConfig(channel=channel,
                                           direction=direction,
                                           mode=mode,
                                           switch_mode=sw_mode,
                                           key_lifetime=0xffffffffffffffff,
                                           consequent_actions_enable=1))
            print(cb2.cb90A7_SetEncryptionConfig(channel=channel,
                                           direction=direction,
                                           mode=mode,
                                           switch_mode=sw_mode,
                                           key_lifetime=0xffffffffffffffff,
                                           consequent_actions_enable=1))

    if 0 == mode:  # ENCR_DISABLE
        print(" all channel disabled encryption")
        return
    print("SetEncryptionKeySwitch")
    if None ==key:
        key = gen_key()
    iv_nonce = random.randint(1, 2**32 -1)
    print("key ={}, iv_nonce = {}".format(key,iv_nonce))
    iv_delay = 4000000  # about 4.1 seconds delay before switching keys
    if 0 == sw_mode:
        print("IV Counter Based Key Switching")
        for channel in avail_chan:
            curr_iv_t1 = cb1.cb90B3_GetEncryptorStatus(channel)["current_iv_count"]
            for direction in [1, 2]:
                print(cb1.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=curr_iv_t1 + iv_delay))
            curr_iv_t2 = cb2.cb90B3_GetEncryptorStatus(channel)["current_iv_count"]
            for direction in [1, 2]:
                print(cb2.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=curr_iv_t2 + iv_delay))
    else:
        print("SPI (Security Parameter Index) Based Key Switching")
        for channel in avail_chan:
            for direction in [1, 2]:
                print(cb1.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=0))
                print(cb2.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=0))

    for channel in avail_chan:
        print(cb1.cb90B3_ClearEncryptionReplayAttackAlarm(channel=channel))
        print(cb1.cb90B3_GetDecryptorStatus(channel=channel))
        print(cb1.cb90B3_GetEncryptorStatus(channel=channel))

        print(cb2.cb90B3_ClearEncryptionReplayAttackAlarm(channel=channel))
        print(cb2.cb90B3_GetDecryptorStatus(channel=channel))
        print(cb2.cb90B3_GetEncryptorStatus(channel=channel))


def test_encryption_single(port1='COM3', avail_chan=range(4),mode=Encryption_Modes.ENCR_AUTH, sw_mode=0,key=None):
    b1 = Broker()
    b1.port = port1
    cb1 = CBREG(b1)

    MODELIST = ["IV Counter Based", "SPI Based"]
    print("key sw mode: {}".format(MODELIST[sw_mode]))
    print("SetEncryptionConfig")
    for channel in avail_chan:
        for direction in [1, 2]:
            print(cb1.cb90A7_SetEncryptionConfig(channel=channel,
                                           direction=direction,
                                           mode=mode,
                                           switch_mode=sw_mode,
                                           key_lifetime=0xffffffffffffffff,
                                           consequent_actions_enable=1))

    if 0 == mode:  # ENCR_DISABLE
        print(" all channel disabled encryption")
        return
    print("SetEncryptionKeySwitch")
    if None == key:
        key = gen_key()
    iv_nonce = random.randint(1, 2**32 -1)
    print("key ={}, iv_nonce = {}".format(key,iv_nonce))
    iv_delay = 4000000  # about 4.1 seconds delay before switching keys
    if 0 == sw_mode:
        print("IV Counter Based Key Switching")
        for channel in avail_chan:
            curr_iv_t1 = cb1.cb90B3_GetEncryptorStatus(channel)["current_iv_count"]
            for direction in [1, 2]:
                print(cb1.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=curr_iv_t1 + iv_delay))

    else:
        print("SPI (Security Parameter Index) Based Key Switching")
        for channel in avail_chan:
            for direction in [1, 2]:
                print(cb1.cb90AC_SetEncryptionKeySwitch(channel=channel,
                                                  direction=direction,
                                                  key=key,
                                                  iv_nonce=iv_nonce,
                                                  iv_to_switch=0))

    for channel in avail_chan:
        print(cb1.cb90B3_ClearEncryptionReplayAttackAlarm(channel=channel))
        print(cb1.cb90B3_GetDecryptorStatus(channel=channel))
        print(cb1.cb90B3_GetEncryptorStatus(channel=channel))
def get_all_regs():
    while True:
        for reg in [0xB3A0, 0xB3B0, 0xB3C0, 0xB3D0, 0xB3E0, 0xB3F0]:
            print("{:#x},{:#x},".format(reg,b.mdio_read(reg)),end='')
        print()
        time.sleep(0.5)

def get_all_demod():
    for i in range(6):
        print(abc.curr_demod(i))


def boot():
    slave_resetn = DPin(b, 'INNER_RST2')
    slave_resetn.state = 0
    time.sleep(1)
    slave_resetn.state = 1
    # time.sleep(0.01)
    ret = imc.regr_dld(8, 24)
    print(ret)
    imc.regw_dld(0x07, b'\x0E\x06\x45\x00\x00\x00\x00\x00\xb5')


def get_ethalarm_all():
    for channel in range(4):
        for dir in range(2):
            print("fr:{}, dir:{},Alarm: {}".format(channel, dir + 1, ca.GetEthernetAlarms(channel, dir + 1)))
            print("PcsErrorStat: {}".format(ca.GetPcsErrorStatistics(channel, dir + 1)))


def get_loop_back_all():
    LINE_MODE_LIST = [6, 7, 8]
    HOST_MODE_LIST = [0, 1, 2, 4]
    for mode in LINE_MODE_LIST:
        for frm in range(4):
            print("line mode:{}, chan:{}: {}".format(mode, frm, ca.GetLoopbackMode(mode, frm)))
    for mode in HOST_MODE_LIST:
        for frm in range(4):
            print("host mode:{}, chan:{}: {}".format(mode, frm, ca.GetLoopbackMode(mode, frm)))


def set_line_loop_back_all(en, sel=None):
    LINE_MODE_LIST = [6, 7, 8]
    for mode in LINE_MODE_LIST:
        if sel != None:
            if mode == sel:
                for frm in range(4):
                    print("mode:{}, chan:{}: {}".format(mode, frm, ca.SetLoopbackMode(mode, frm, en)))
        else:
            for frm in range(4):
                print("mode:{}, chan:{}: {}".format(mode, frm, ca.SetLoopbackMode(mode, frm, en)))


def set_host_loop_back_all(en, sel=None):
    HOST_MODE_LIST = [0, 1, 2, 4]
    for mode in HOST_MODE_LIST:
        if sel != None:
            if mode == sel:
                for frm in range(4):
                    print("mode:{}, chan:{}: {}".format(mode, frm, ca.SetLoopbackMode(mode, frm, en)))
        else:
            for frm in range(4):
                print("mode:{}, chan:{}: {}".format(mode, frm, ca.SetLoopbackMode(mode, frm, en)))


def get_dsp_highsr_coeff_all():
    for lane in range(4):
        print(ca.GetLineEgressHighSrPulseShaping(lane))
        print(ca.GetLineEgressHighSrLaneAmplitude(lane))
        print(ca.GetLineEgressHighSrLaneSkew(lane))
        print(ca.GetLineEgressHighSrPreEmphasis(lane))


def test_adc():
    b.disable_polling(True)
    time.sleep(5)
    b.MOD_LOPWR = 1
    abc.service = 0
    Power = Ain(b, 'TX_5V_ADC')
    IO = DPin(b, 'EN_5V_TX')

    DPin(b, 'EN_PS').state = 1
    time.sleep(1)
    flag = 0
    for i in range(10000000):
        state_set = i % 2
        IO.state = state_set
        print("state_set:{}, state_get:{}".format(state_set, IO.state), end=' ')
        time.sleep(1)
        Vol = Power.aval
        if (i % 2) == 0:
            if abs(Vol - 0) < 1:
                print('imc read success!\t', Vol, 'cycle:', i)
            else:
                flag = 1
                print('fail')
                break
        elif (i % 2) == 1:
            if abs(Vol - 5) < 1:
                print('imc read success!\t', Vol, 'cycle:', i)
            else:
                print('fail')
                flag = 1
        if flag == 1:
            break


# 获取模块SN号
def get_module_sn():
    module_sn_str = ''
    for reg in range(0x8044, 0x8044 + 16):
        ret = b.mdio_read(reg)
        module_sn_str = module_sn_str + chr(ret)
    return module_sn_str.rstrip()


def high_powerup_test_log(mode=0):
    """
    :param mode: 0:btn_set_cfpwroff 1:MOD_LOPWR 3:switch
    :return:
    """
    cycle = 0
    err_flag = 0
    mode_cycle = 0
    run_ver = Version(b)
    MODE_LIST = ["PWROFF", "LOPWR"]
    # test_dir = "./logs/test_pid/record_{}".format(time.strftime("%Y%m%d%H%M%S"))
    test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/highPowerUp_err/record_SN({})_FW({})_{}".format(
        get_module_sn(), hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
    print(test_dir)
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    log_sum_file = open(os.path.join(test_dir, "log_summary_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
    log_sum_file.write('cycle, fsm_point,0xd809_final, 0xb016_final,0x9008_final, 0x9007_final, locktime,mode\n')
    while not err_flag:

        sys.stdout.write("cycle: {}\tmode:{}\t".format(cycle, MODE_LIST[mode_cycle]))
        sys.stdout.flush()
        if 0 == mode_cycle:
            b.btn_set_cfpwroff(1)
            time.sleep(2)
            b.btn_set_cfpwroff(0)
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            time.sleep(2)
        if 1 == mode_cycle:
            b.MOD_LOPWR = 1
            time.sleep(2)
            b.MOD_LOPWR = 0
            b.TX_DIS = 0
            time.sleep(2)
        time_start = time.time()
        b.enter_vendor_password()
        log_file = open(
            os.path.join(test_dir, "cycle{}-{}.csv".format(cycle, time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write('time, '
                       'fsm_point, '
                       '0xd809,'
                       # '0x9322,'
                       '0xb016, '
                       '0x9008, '
                       '0x9007, '
                       '\n')
        i = 0
        loop_interval = 1
        loop_timeout = 300
        while b.mdio_read(0xb016) != 0x40 and b.mdio_read(0xb016) != 0x20:  # loop record until ready oR fault

            log_file.write('{:.1f},{},{},{},{},{}\n'.format(
                (time.time() - time_start),
                b.mdio_read(0xd80b),
                hex(b.mdio_read(0xd809)),
                # hex(b.mdio_read(0x9322)),
                hex(b.mdio_read(0xb016)),
                hex(b.mdio_read(0x9008)),
                hex(b.mdio_read(0x9007)),
            ))
            log_file.flush()
            time.sleep(loop_interval)
            i += 1
            sys.stdout.write(
                "\r"
                "cycle: {}\t"
                "mode:{}\t"
                "fsm_point={}\t"
                "0x9008=0x{:x}\t"
                "0xd809=0x{:x}\t"
                "0xb016=0x{:x}\t"
                "time_used = {:.1f}s".format(cycle,
                                             MODE_LIST[mode_cycle],
                                             b.mdio_read(0xd80b),
                                             b.mdio_read(0x9008),
                                             b.mdio_read(0xd809),
                                             b.mdio_read(0xb016),
                                             time.time() - time_start))
            sys.stdout.flush()
            if time.time() - time_start > loop_timeout:
                print("lock error occurred")
                err_flag = 1
                break
        log_file.close()
        time_lock = time.time() - time_start
        time.sleep(2)
        log_sum_file.write('{},{},{},{},{},{},{},{}\n'.format(
            cycle,
            b.mdio_read(0xd80b),
            hex(b.mdio_read(0xd809)),
            hex(b.mdio_read(0xb016)),
            hex(b.mdio_read(0x9008)),
            hex(b.mdio_read(0x9007)),
            int(time_lock),
            MODE_LIST[mode_cycle],
        ))
        log_sum_file.flush()
        sys.stdout.write(
            "\r"
            "cycle: {}\t"
            "mode:{}\t"
            "fsm_point={}\t"
            "0x9008=0x{:x}\t"
            "0xd809=0x{:x}\t"
            "0xb016=0x{:x}\t"
            "time_used = {:.1f}s\n".format(cycle,
                                           MODE_LIST[mode_cycle],
                                           b.mdio_read(0xd80b),
                                           b.mdio_read(0x9008),
                                           b.mdio_read(0xd809),
                                           b.mdio_read(0xb016),
                                           time.time() - time_start))
        sys.stdout.flush()
        cycle += 1
        if mode == 3:
            mode_cycle = 1 if mode_cycle == 0 else 0
        else:
            mode_cycle = mode
    log_sum_file.close()


def eventlog_test():
    cycle = 0
    elog.level = 4  # 4: DEBUG
    elog.enable = True
    b.MOD_LOPWR = 1
    while True:
        print("cycle:{}".format(cycle))
        b.enter_vendor_password()
        time.sleep(0.1)
        cycle += 1


def high_powerup_test():
    cycle = 0
    elog.level = 4  # 4: DEBUG
    elog.enable = True
    b.MOD_LOPWR = 0
    while True:
        print("cycle:{}\t".format(cycle), end='')
        if b.wait_register_over(0xd80b, 181, 100, 1) == b.WAIT_REGISTER_TIMEOUT:
            print("error")
            break
        # b.wait_register(0x9008, 0x3f, 180)
        # b.wait_register(0x9007, 0xff, 120, 1)
        # if b.mdio_read(0xd809)!=0:
        #     print("0xd809:{}".format(b.mdio_read(0xd809)))
        b.MOD_LOPWR = 1
        time.sleep(2)
        b.MOD_LOPWR = 0
        cycle += 1


def cdm_regRead_Test(mode=0):
    """
        :param mode=0: reg rw without confirm, mode=1: imc_reg rw withconfirm,
        :return:
        """
    INPHI_DRV = 0x21b8
    MACOM_DRV = 0x4d41
    NEOSEMI_DRV = 0x1506
    DRV_TYPE_NUM = [0x21b8, 0x4d41, 0x1506]
    DRV_TYPE_NAME = ["INPHI_DRV", "MACOM_DRV", "NEOSEMI_DRV", ]
    MACOM_REG_LIST = [0x040a, 0x050a, 0x060a, 0x070a, 0x040c, 0x050c, 0x060c, 0x70c, 0x0524]
    MACOM_GAIN_REG_LIST = [0x040a, 0x050a, 0x060a, 0x070a]
    MACOM_PEAK_REG_LIST = [0x040c, 0x050c, 0x060c, 0x70c]
    INPHI_REG_LIST = [0x0410, 0x0510, 0x0610, 0x0710, 0x0412, 0x0512, 0x0612, 0x0712, 0x040c]
    INPHI_GAIN_REG_LIST = [0x0410, 0x0510, 0x0610, 0x0710]
    INPHI_PEAK_REG_LIST = [0x0412, 0x0512, 0x0612, 0x0712]
    NEOSEMI_REG_LIST = [0x0414, 0x0514, 0x0614, 0x0714, 0x0416, 0x0516, 0x0616, 0x0716, 0x040c]
    NEOSEMI_GAIN_REG_LIST = [0x0414, 0x0514, 0x0614, 0x0714]
    NEOSEMI_PEAK_REG_LIST = [0x0416, 0x0516, 0x0616, 0x0716]
    SQUELCH_LIST = [0x0524, 0x040c]
    REG_LIST = [INPHI_REG_LIST, MACOM_REG_LIST, NEOSEMI_REG_LIST]
    GAIN_PEAK_REG_LIST = [INPHI_REG_LIST[:-1], MACOM_REG_LIST[:-1], NEOSEMI_REG_LIST[:-1]]
    drv_type = cdm.drv.regr(0x0401) if mode == 0 else cdm.drv.regr_imc(0x0401)
    cycle = 0

    run_ver = Version(b)
    test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/CDM_RW/reg_read/record_FW({})_{}".format(
        hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
    print(test_dir)
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)

    if drv_type in DRV_TYPE_NUM:
        type_index = DRV_TYPE_NUM.index(drv_type)
        drv_type_name = DRV_TYPE_NAME[type_index]
        print(drv_type_name)
        log_file = open(
            os.path.join(test_dir,
                         "{}-MODE({})-{}.csv".format(drv_type_name, mode, time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write('cycle,'
                       'reg,'
                       'read,'
                       '\n')
        regw_addr_list = GAIN_PEAK_REG_LIST[type_index]  #
        while True:
            regw_addr = random.choice(regw_addr_list)
            regr_addr = regw_addr + 0x01
            # time.sleep(1)
            regr_value = cdm.drv.regr(regr_addr) if mode == 0 else cdm.drv.regr_imc(regr_addr)
            print("cycle:{:05d}\treg:0x{:04x}\tread:0x{:04x}".format(cycle, regw_addr, regr_value))
            log_file.write(
                '0x{:05d},0x{:04x},0x{:04x}\n'.format(
                    cycle,
                    regw_addr,
                    regr_value,
                ))
            log_file.flush()
            cycle += 1
            # assert regw_value == regr_value
            # if 0 == regr_value:
            #     print("Error")
            #     break
        log_file.close()


def cdm_rw_test(mode=1):
    """
    :param mode=0: reg rw without confirm, mode=1: imc_reg rw withconfirm,
    :return:
    """
    INPHI_DRV = 0x21b8
    MACOM_DRV = 0x4d41
    NEOSEMI_DRV = 0x1506
    DRV_TYPE_NUM = [0x21b8, 0x4d41, 0x1506]
    DRV_TYPE_NAME = ["INPHI_DRV", "MACOM_DRV", "NEOSEMI_DRV", ]
    MACOM_REG_LIST = [0x040a, 0x050a, 0x060a, 0x070a, 0x040c, 0x050c, 0x060c, 0x70c, 0x0524]
    MACOM_GAIN_REG_LIST = [0x040a, 0x050a, 0x060a, 0x070a]
    MACOM_PEAK_REG_LIST = [0x040c, 0x050c, 0x060c, 0x70c]
    INPHI_REG_LIST = [0x0410, 0x0510, 0x0610, 0x0710, 0x0412, 0x0512, 0x0612, 0x0712, 0x040c]
    INPHI_GAIN_REG_LIST = [0x0410, 0x0510, 0x0610, 0x0710]
    INPHI_PEAK_REG_LIST = [0x0412, 0x0512, 0x0612, 0x0712]
    NEOSEMI_REG_LIST = [0x0414, 0x0514, 0x0614, 0x0714, 0x0416, 0x0516, 0x0616, 0x0716, 0x040c]
    NEOSEMI_GAIN_REG_LIST = [0x0414, 0x0514, 0x0614, 0x0714]
    NEOSEMI_PEAK_REG_LIST = [0x0416, 0x0516, 0x0616, 0x0716]
    SQUELCH_LIST = [0x0524, 0x040c]
    REG_LIST = [INPHI_REG_LIST, MACOM_REG_LIST, NEOSEMI_REG_LIST]
    drv_type = cdm.drv.regr(0x0401) if mode == 0 else cdm.drv.regr_imc(0x0401)
    cycle = 0

    run_ver = Version(b)
    test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/CDM_RW/record_FW({})_{}".format(
        hex(run_ver.val['A_image']), time.strftime("%Y%m%d%H%M%S"))
    print(test_dir)
    if not (os.path.exists(test_dir)):
        os.makedirs(test_dir)
    if drv_type in DRV_TYPE_NUM:
        type_index = DRV_TYPE_NUM.index(drv_type)
        drv_type_name = DRV_TYPE_NAME[type_index]
        print(drv_type_name)
        log_file = open(
            os.path.join(test_dir,
                         "{}_record-MODE({})-{}.csv".format(drv_type_name, mode, time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write('cycle,'
                       'reg,'
                       'write,'
                       'read,'
                       'equal,'
                       'retry_flag,'
                       '\n')
        regw_addr_list = REG_LIST[type_index]  #
        while True:
            retry_flag = 0
            regw_addr = random.choice(regw_addr_list)
            regr_addr = regw_addr + 0x01
            regw_value = 0
            if type_index == 0:
                if regw_addr in INPHI_GAIN_REG_LIST:
                    regw_value = random.randint(0xf, 0xff) << 8
                if regw_addr in INPHI_PEAK_REG_LIST:
                    regw_value = random.randint(0x0, 0xff) << 8
            if type_index == 1:
                if regw_addr in MACOM_GAIN_REG_LIST:
                    regw_value = random.randint(0x64, 0x1ff)
                if regw_addr in MACOM_PEAK_REG_LIST:
                    regw_value = random.randint(0x17, 0x3f)
            if type_index == 2:
                if regw_addr in NEOSEMI_GAIN_REG_LIST:
                    regw_value = random.randint(0x30, 0xC0) << 8
                if regw_addr in NEOSEMI_PEAK_REG_LIST:
                    regw_value = random.randint(0, 0xF) << 12
            if regw_addr in SQUELCH_LIST:
                regw_value = random.randint(0, 1)
            if mode == 0:
                cdm.drv.regw(regw_addr << 16 | regw_value)
            else:
                cdm.drv.regw_imc(regw_addr << 16 | regw_value)
            time.sleep(1)
            regr_value = cdm.drv.regr(regr_addr) if mode == 0 else cdm.drv.regr_imc(regr_addr)
            if regr_value != regw_value:
                time.sleep(10)  # 等待自动回读重写完成
                regr_value = cdm.drv.regr(regr_addr) if mode == 0 else cdm.drv.regr_imc(regr_addr)
                retry_flag = 1
            print("cycle:{:05d}\treg:0x{:04x}\t write:0x{:04x}\tread:0x{:04x}\tretry:{}".format(cycle, regw_addr,
                                                                                                regw_value, regr_value,
                                                                                                retry_flag))
            log_file.write(
                '0x{:05d},0x{:04x},0x{:04x},0x{:04x},{},{}\n'.format(
                    cycle,
                    regw_addr,
                    regw_value,
                    regr_value,
                    regw_value == regr_value,
                    retry_flag,
                ))
            log_file.flush()
            cycle += 1
            # assert regw_value == regr_value
            if regw_value != regr_value:
                print("Error")
                break
        log_file.close()


def pid_record_analysis():
    log_dir = "./logs/test_pid/record_3"
    log_mpd_file = open(os.path.join(log_dir, "pid_analysis_mpd_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')
    log_lock_file = open(os.path.join(log_dir, "pid_analysis_lock_{}.csv".format(time.strftime("%Y%m%d%H%M%S"))), 'w')

    i = 0
    INDEX_MZ_MPD = 11  # 9,11
    for root, dirs, files in os.walk(log_dir):
        for file in files:
            if "cycle" in file:
                with open(os.path.join(root, file)) as csvfile:
                    mLines = csvfile.readlines()
                if (i == 0):
                    log_mpd_file.write(mLines[0])  # header
                    log_lock_file.write(mLines[0])  # header
                    i = 1
                    log_mpd_file.flush()
                    log_lock_file.flush()
                index = 0
                for line in mLines:
                    if index > 0:  # except header
                        line_item_list = line.split(',')
                        if float(line_item_list[INDEX_MZ_MPD]) > 0.08 and float(line_item_list[INDEX_MZ_MPD]) < 0.09:
                            log_mpd_file.write(line)  #
                            log_mpd_file.flush()
                    index += 1
                log_lock_file.write(mLines[-1])
                log_lock_file.flush()
                log_mpd_file.flush()

    log_mpd_file.close()
    log_lock_file.close()


def apc_pid_tuning(p_apc=0.05, i_apc=0.03, p_soa=0.02, i_soa=0.01):
    tx_voa = Aout2(b, 'TX_VOA_DAC')
    tx_power_target = apc.target
    time_x1 = []
    err_y1 = []
    err_diff1 = []
    time_x2 = []
    err_y2 = []
    err_diff2 = []
    apc.pid = (p_apc, i_apc, -100, 0, 100)
    apc_p, apc_i, _, _, _ = apc.pid
    apc.soa.pid = (p_soa, i_soa, -100, 0, 100)
    soa_p, soa_i, _, _, _ = apc.soa.pid
    plt.ion()
    plt.figure(1)
    print('Transient converge')
    tx_voa.aval_sett(7.0)
    time.sleep(0.03)
    time_start = time.time()
    for i in range(50):
        plt.clf()
        time_x1.append((time.time() - time_start) * 1000)
        err_y1.append((tx_power_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100))
        err_diff1.append(b.mdio_read_float(0x9306, 1))
        # print('{}\t{}\t'.format(time_x1[i], err_y1[i]))
        plt.subplot(2, 1, 1)
        plt.plot(time_x1, err_y1, '-r')
        plt.title('Transient err APC({:.3f},{:.3f}) SOA({:.3f},{:.3f}) {}'.format(apc_p, apc_i, soa_p, soa_i,b.port))
        plt.subplot(2, 1, 2)
        plt.plot(time_x1, err_diff1, '-r')
        plt.title('Transient diff APC({:.3f},{:.3f}) SOA({:.3f},{:.3f}) {}'.format(apc_p, apc_i, soa_p, soa_i,b.port))
        plt.pause(0.01)
    # plt.close()
    time.sleep(5)
    plt.figure(2)
    print('Steady ripple')
    time_start = time.time()
    for i in range(100):
        plt.clf()
        time_x2.append((time.time() - time_start) * 1000)
        err_y2.append((tx_power_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100))
        err_diff2.append(b.mdio_read_float(0x9306, 1))
        # print('{}\t{}\t'.format(time_x1[i], err_y1[i]))
        plt.subplot(2, 1, 1)
        plt.plot(time_x2, err_y2, '-r')
        plt.title('Steady err APC({:.3f},{:.3f}) SOA({:.3f},{:.3f}) {}'.format(apc_p, apc_i, soa_p, soa_i,b.port))
        plt.subplot(2, 1, 2)
        plt.plot(time_x2, err_diff2, '-r')
        plt.title('Steady diff APC({:.3f},{:.3f}) SOA({:.3f},{:.3f}) {}'.format(apc_p, apc_i, soa_p, soa_i,b.port))
        plt.pause(0.01)
    input("press any key")


def pid_tuning_plot(plot_list=None, port='COM3'):
    """
    :param plot_list: [0,1,2,3,4,5,6], 6: apc
    :param port:
    :return: None
    """
    if plot_list is None:
        raise ValueError("plot_list is None")
    print(port)
    b.port = port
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
    run_ver = Version(b)
    abc_p, abc_i, _, _, _ = abc.pid_get(0)
    apc_p, apc_i, _, _, _ = apc.pid
    plt.ion()
    plt.figure('abc[{:.1e}_{:.1e}]_apc[{:.3f}_{:.3f}]_{}'.format(abc_p, abc_i, apc_p, apc_i, port))

    pid_diff = []
    pid_out = []
    num_chan = 7

    for i in range(num_chan):
        pid_diff.append(deque(maxlen=50))
        pid_out.append(deque(maxlen=50))

    while True:
        plt.clf()
        for i in range(6):
            pid_diff[i].append(b.mdio_read_float(0x9310 + 2 * i, 0))  # demod
            pid_out[i].append(b.mdio_read(0xB3A0 + i * 0x10) / 500)  # Vb
        pid_diff[6].append(b.mdio_read_float(0x9306, 1))  # APC_Diff
        pid_out[6].append(b.mdio_read(0x9305) / 1000)  # TX_VOA_DAC

        for i in range(len(plot_list)):
            plt.subplot(2, len(plot_list), 1 + i)
            plt.plot(pid_diff[plot_list[i]], '-r')
            plt.title('pid_diff_{}'.format(plot_list[i]))
            plt.subplot(2, len(plot_list), len(plot_list) + 1 + i)
            plt.plot(pid_out[plot_list[i]], '-r')
            plt.title('pid_out_{}'.format(plot_list[i]))

        # plt.draw()
        # time.sleep(0.01)
        plt.pause(0.01)


def plot_template():
    plt.ion()
    plt.figure(1)
    x = [0]
    x_now = 0
    y = [sin(x_now)]
    for i in range(2000):
        plt.clf()
        x_now = i * 0.1
        x.append(x_now)
        y.append(sin(x_now))
        plt.plot(x, y, '-r')

        # plt.draw()
        # time.sleep(0.01)
        plt.pause(0.01)


def demod_read():
    plt.ion()
    plt.figure(1)

    demod = []
    pid_out = []
    for i in range(6):
        demod.append(deque(maxlen=100))

    while True:
        plt.clf()
        for i in range(6):
            demod[i].append(abc.curr_demod(i))  # demod
        num_chan = 6
        for i in range(num_chan):
            plt.subplot(1, num_chan, 1 + i)
            plt.plot(demod[i], '-r')
            plt.title('demod_{}'.format(i))

        plt.pause(0.01)


def getNvrMinLaserFrequency():
    thz = b.mdio_read_nvr_uint16(0x818a)
    ghz = b.mdio_read_nvr_uint16(0x818c)
    return thz + ghz * 50 / 1000000


def getNvrMaxLaserFrequency():
    thz = b.mdio_read_nvr_uint16(0x818e)
    ghz = b.mdio_read_nvr_uint16(0x8190)
    return thz + ghz * 50 / 1000000


def check_module_ready(timeout=180):
    if (1 == b.MOD_LOPWR) or (1 == b.TX_DIS):
        b.MOD_LOPWR = 0
        b.TX_DIS = 0
    if b.mdio_read(0xb010) != 0:
        b.mdio_write(0xb010, 0)
    b.wait_register(0xb016, 0x20, timeout, 0.01)
    # b.wait_register(0x9008, 0x3f, 180)
    # b.wait_register(0x9007, 0xff, 120, 1)


def APC_SOA_Tuning(p_apc=0.05, i_apc=0.03, p_soa=0.02, i_soa=0.01, para_cfg=True, txpower_target=-2, port='COM3', plot_num=100, plot_num_trans=50, trans=True,
                   jpg_dir='./'):
    print(port)
    b.port = port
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

    check_module_ready()
    apc.soa.service = 0  # close soa pid
    apc.service = 0
    soa_dac = Aout2(b, 'SOA_DAC')

    if para_cfg:
        apc.pid = (p_apc, i_apc, 0, -100.0, 100.0)
        apc.soa.pid = (p_soa, i_soa, 0, -100.0, 100.0)
    tx_voa = Aout2(b, 'TX_VOA_DAC')
    data_axis = np.zeros((6, plot_num), float)
    apc.target = txpower_target
    tx_target = apc.target

    apc_p, apc_i, _, _, _ = apc.pid
    soa_p, soa_i, _, _, _ = apc.soa.pid
    if trans:  # 暂态测试
        soa_dac.aval_sett(0.3)
        tx_voa.aval_sett(7.0)
    time.sleep(0.01)
    apc.service = 1
    # b.mdio_write(0xb410, int(tx_target*100))
    time_start = time.time()
    print("apc(p={:.3f},i={:.3f}),soa(p={:.3f},i={:.3f}), tar = {}, {}".format(apc_p, apc_i, soa_p, soa_i, tx_target, b.port))
    for i in range(plot_num):
        data_axis[0][i] = (time.time() - time_start) * 1000
        data_axis[1][i] = (tx_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100)
        data_axis[2][i] = b.mdio_read_float(0x9228, 1)
        print('{:.3f}\t{:.4f}\t{:.4f}'.format(data_axis[0][i], data_axis[1][i], data_axis[2][i]))
    # print(np.min(data_axis[1]), np.min(data_axis[2]))
    result_tuning['({},{},{},{},{})'.format(p_apc, i_apc,p_soa, i_soa, b.port)] = np.min(data_axis[1])
    plt.figure(1)

    plt.subplot(3, 1, 1)
    plt.plot(data_axis[0][:plot_num_trans], data_axis[1][:plot_num_trans])
    plt.title("apc(p={:.3f},i={:.3f}),soa(p={:.3f},i={:.3f}), tar = {}, {}".format(apc_p, apc_i, soa_p, soa_i, tx_target, b.port))
    plt.subplot(3, 1, 2)
    plt.plot(data_axis[0][plot_num_trans:], data_axis[1][plot_num_trans:])
    # plt.title('Steady err P({:.3f}) I({:.3f}) {}'.format(apc_p, apc_i, b.port))
    plt.subplot(3, 1, 3)
    plt.plot(data_axis[0], data_axis[2])
    plt.savefig(os.path.join(jpg_dir, 'apc(p={:.3f},i={:.3f}),soa(p={:.3f},i={:.3f})_tar({})_{}_{}.jpg'.format(apc_p, apc_i,
                                                                                                            soa_p, soa_i,
                                                                                                            tx_target,
                                                                                                            b.port,
                                                                                  time.strftime("%Y%m%d%H%M%S"))))
    plt.clf()
    # plt.show()


def APC_Tuning(p_set=0.025, i_set=0.015, para_cfg=True, port='COM3', plot_num=100, plot_num_trans=50, trans=True,
               jpg_dir='./'):
    print(port)
    b.port = port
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

    check_module_ready()
    apc.soa.service = 0  # close soa pid
    soa_dac = Aout2(b, 'SOA_DAC')
    soa_dac.aval_sett(0.3)
    apc.service = 0
    if para_cfg:
        apc.pid = (p_set, i_set, 0, -100.0, 100.0)
    tx_voa = Aout2(b, 'TX_VOA_DAC')
    data_axis = np.zeros((6, plot_num), float)

    tx_target = apc.target

    apc_p, apc_i, _, _, _ = apc.pid
    if trans:  # 暂态测试
        tx_voa.aval_sett(7.0)
    time.sleep(0.01)
    apc.service = 1
    time_start = time.time()
    print("p={:.3f},i={:.3f},{}".format(apc_p, apc_i, b.port))
    for i in range(plot_num):
        data_axis[0][i] = (time.time() - time_start) * 1000
        data_axis[1][i] = (tx_target - (int(b.mdio_read(0xb4a0)) - 65536) / 100)
        data_axis[2][i] = b.mdio_read_float(0x9306, 1)
        print('{}\t{}\t{}'.format(data_axis[0][i], data_axis[1][i], data_axis[2][i]))
    # print(np.min(data_axis[1]), np.min(data_axis[2]))
    result_tuning['({},{},{})'.format(p_set, i_set, b.port)] = np.min(data_axis[1])
    plt.figure(1)

    plt.subplot(2, 1, 1)
    plt.plot(data_axis[0][:plot_num_trans], data_axis[1][:plot_num_trans])
    plt.title('P({:.3f}) I({:.3f}) {}'.format(apc_p, apc_i, b.port))
    plt.subplot(2, 1, 2)
    plt.plot(data_axis[0][plot_num_trans:], data_axis[1][plot_num_trans:])
    # plt.title('Steady err P({:.3f}) I({:.3f}) {}'.format(apc_p, apc_i, b.port))
    plt.savefig(os.path.join(jpg_dir, 'P({:.3f})_I({:.3f})_{}_[{}]_{}.jpg'.format(apc_p, apc_i, b.port,
                                                                                  hex(run_ver.val['active']),
                                                                                  time.strftime("%Y%m%d%H%M%S"))))
    plt.clf()
    # plt.show()


def ABC_Tuning(p_set=3e-6, i_set=5e-6, para_cfg=True, port='COM3', plot_num=100, plot_num_trans=50, trans=True,
               jpg_dir='./'):
    print(port)
    b.port = port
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
    run_ver = Version(b)

    check_module_ready()

    channel_count = itla.channels_count
    print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
    chan_min = 0xa001
    chan_max = 0xa001 + channel_count
    chan_src = chan_min
    chan_dest = chan_max
    if para_cfg:
        for i in range(6):
            abc.pid_set(i, (p_set, i_set, 0, -2000, 2000))
    abc_p, abc_i, _, _, _ = abc.pid_get(0)
    data_axis = np.zeros((7, plot_num), float)
    for cycle in range(2):  # 来回两次切波

        if trans:  # 暂态测试
            chan_src = b.mdio_read(0xb400)
            # chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
            chan_dest = chan_max if chan_src == chan_min else chan_min  # 最大幅度切波
            b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
            sys.stdout.write("PreChannel={}\tDestChannel={}\n".format(hex(chan_src), hex(chan_dest)))
            sys.stdout.flush()
        if True:  # 可在此处选择一种情形进行记录，或全记录
            # b.wait_register(0x9309, 0, 20)  # wait abc.service = 0
            # b.wait_register(0x9309, 0x3f, 20)  # wait abc.service = 1
            time_start = time.time()
            print("p={:.1e},i={:.1e},{},Pre={} Dest={}".format(abc_p, abc_i, b.port, hex(chan_src), hex(chan_dest)))
            for i in range(plot_num):
                data_axis[0][i] = int(time.time() - time_start)
                for j in range(6):
                    # data_axis[j + 1][i] = b.mdio_read_float(0x9223 + 2 * j, 0)  # demod reg，little endian
                    data_axis[j + 1][i] = abc.curr_demod(j)  # demod reg，little endian
                print('{:.2f}\t{:.2f}\t{:.2f}\t{:.2f}\t{:.2f}\t{:.2f}\t{:.2f}\t0x9008: {}\t0x9007: {}'.format(
                    data_axis[0][i], data_axis[1][i], data_axis[2][i], data_axis[3][i], data_axis[4][i],
                    data_axis[5][i], data_axis[6][i], hex(b.mdio_read(0x9008)),
                    hex(b.mdio_read(0x9007))))
                time.sleep(1)  # abc pid
            plt.figure(1)
            for i in range(6):
                plt.plot(data_axis[0], data_axis[i + 1])

            plt.savefig(os.path.join(jpg_dir,
                                     'P({:.1e})_I({:.1e})_{:x}_{:x}_{}_[{}]_{}.jpg'.format(abc_p, abc_i, chan_src,
                                                                                           chan_dest,
                                                                                           b.port,
                                                                                           hex(run_ver.val['active']),
                                                                                           time.strftime(
                                                                                               "%Y%m%d%H%M%S"))))
            plt.clf()
            # plt.show()
        else:
            print("wait for lock")
        b.wait_register(0x9008, 0x3f, 180)
        b.wait_register(0x9007, 0xff, 120, 1)

def TEC_Tuning(p_set=0.11, i_set=0.01, para_cfg=True, port='COM3', plot_num=100, plot_num_trans=50, trans=True,
               jpg_dir='./'):
    print(port)
    b.port = port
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

    check_module_ready()
    cdm.tec.service = 0  # close tec pid
    tec_dac = Aout2(b, 'TEC_DAC')

    if para_cfg:
        cdm.tec.pid = (p_set, i_set, 0, -100.0, 100.0)
    data_axis = np.zeros((6, plot_num), float)

    tec_target = cdm.tec.target

    tec_p,tec_i, _, _, _ = cdm.tec.pid
    if trans:  # 暂态测试
        tec_dac.aval_sett(1.25)
    time.sleep(0.01)
    cdm.tec.service = 1
    time_start = time.time()
    print("p={:.3f},i={:.3f},{}".format(tec_p, tec_i, b.port))
    for i in range(plot_num):
        data_axis[0][i] = (time.time() - time_start) * 1000
        data_axis[1][i] = (tec_target - b.mdio_read(0x921F)/256) # error
        data_axis[2][i] = b.mdio_read(0x921F)/256
        print('{}\t{}'.format(data_axis[0][i], data_axis[1][i]))
    # print(np.min(data_axis[1]), np.min(data_axis[2]))
    result_tuning['({},{},{})'.format(p_set, i_set, b.port)] = np.min(data_axis[1])
    plt.figure(1)

    plt.subplot(2, 1, 1)
    plt.plot(data_axis[0][50:plot_num_trans], data_axis[2][50:plot_num_trans])
    plt.title('P({:.3f}) I({:.3f}) {}'.format(tec_p, tec_i, b.port))
    plt.subplot(2, 1, 2)
    plt.plot(data_axis[0][plot_num_trans:], data_axis[2][plot_num_trans:])
    # plt.title('Steady err P({:.3f}) I({:.3f}) {}'.format(tec_p, apc_i, b.port))
    plt.savefig(os.path.join(jpg_dir, 'P({:.3f})_I({:.3f})_{}_[{}]_{}.jpg'.format(tec_p, tec_i, b.port,
                                                                                  hex(run_ver.val['active']),
                                                                                  time.strftime("%Y%m%d%H%M%S"))))
    plt.clf()

def eq_balance_test():
    b.MOD_LOPWR = 0
    b.TX_DIS = 0
    b.wait_register(0xb016, 0x20, 180, 1)
    b.wait_register_bit(0x9008, 4, 1, 80, 1)
    b.wait_register(0x9007, 0xff, 120, 1)
    channel_count = itla.channels_count
    itla_grid_Hz = 6.25
    itla_minMHz = getNvrMinLaserFrequency()
    itla_maxMHz = getNvrMaxLaserFrequency()
    print("channel_count: {}, {}".format(channel_count, hex(channel_count)))
    eq_x = Aout(b, 'EQ_XP_DAC')
    eq_y = Aout(b, 'EQ_YP_DAC')
    cycle = 0
    while True:  # loop of sw_channel
        chan_src = b.mdio_read(0xb400)
        chan_dest = 0xa001 + random.randint(0, channel_count)  # 随机切波
        freq_src = itla.frequency
        freq_src_cal = (chan_src & 0x3ff - 1) * itla_grid_Hz / 1000 + itla_minMHz
        freq_dest_cal = (chan_dest & 0x3ff - 1) * itla_grid_Hz / 1000 + itla_minMHz
        eq_x_src = eq_x.aval
        eq_y_src = eq_y.aval
        # chan_dest = chan_max if chan_src == chan_min else chan_min # 最大幅度切波
        b.mdio_write(0xb400, chan_dest)  # switch channel, auto disable polling
        sys.stdout.write("cycle: {}\tPreFreq={:.3f}\tDestFreqCal={:.3f}".format(cycle, freq_src, freq_dest_cal))
        sys.stdout.flush()
        # self.assertNotEqual(b.wait_register_bit(0xb050, 15, 1, 60, 0),
        #                     Broker.WAIT_REGISTER_TIMEOUT)  # Module Ready for MDIO Write
        # self.assertEqual(b.mdio_read(0xb400), chan_dest)  # check channel
        time_start = time.time()
        while b.mdio_read(0xb050) >> 15 == 0x00 or b.mdio_read(
                0x9008) & 0x30 != 0x30:  # record until Module Ready for MDIO Write
            sys.stdout.write("\rcycle: {}\tPrefreq={}\tDestFreqCal={:.3f}\t0x9008={}\ttime_used = {:.1f}s".
                             format(cycle,
                                    freq_src,
                                    freq_dest_cal,
                                    b.mdio_read(0x9008),
                                    time.time() - time_start))
            sys.stdout.flush()
        sys.stdout.write(
            "\rcycle: {}\tPrefreq={:.3f}\tDestfreq={:.3f}\tpre_eq_x={:.3f}\tdest_eq_x={:.3f}\tpre_eq_y={:.3f}\tdest_eq_y={:.3f}\n".
            format(cycle,
                   freq_src,
                   itla.frequency,
                   eq_x_src,
                   eq_x.aval,
                   eq_y_src,
                   eq_y.aval
                   )
            )
        cycle += 1


if __name__ == '__main__':
    test_dsp_state_lowpwr()
    # plot_template()
    # pid_tuning_plot(plot_list=[6])
    # apc_pid_tuning(0.03,0.1)
    # cdm_regRead_Test()
    # cdm_rw_test()
    # high_powerup_test()
    # eventlog_test()
    # eq_balance_test()
    # test_adc()
    # high_powerup_test_log(mode=3)
    # ltc.reset_mdio()
    # temp_test()
    # cdm_monitor()
    # test_encryption_single(port1='COM3', avail_chan=range(4), mode=Encryption_Modes.ENCR_AUTH, sw_mode=1,key=[1]*32)
    # test_encryption_dual(port1='COM3', port2='COM29', avail_chan=range(4), mode=Encryption_Modes.ENCR_AUTH, sw_mode=1)
    # txvoa_sweep()

    # calc_demod_compare('../../Release/ABC_Debug/Stable/abc_demod_SN(A0322600058)_FW(0x1011103)_20220921-12-21-26.csv')

    # demod_filter_compare(csv_path, f_low, f_high, fs, phase)
    # demod_filter_compare(csv_path)
    # freq_domain(csv_path, fs)
    # sweep_vga(vga_dval_list=range(3, 30 + 3, 12), ph_list=range(1))
    # csv_dir = '../../Release/ABC_Debug/VGA_Sweep/Trans/SN(A0322600058)_FW(0x01011106)_20220923-10-57-41'
    # analysis_multi_vga(csv_dir=csv_dir,vga_dval_list=range(3, 30 + 3, 12), ph_list=range(1))
    # csv_path = '../../Release/ABC_Debug/Trans/abc_demod_SN(A0322600058)_FW(0x101110b)_20220929-19-22-33.csv'
    # csv_path = '../../../Release/ABC_Debug/abc_demod_GPT_Parent 2.csv'
    # # csv_path ='//neophotonics.com/nwh\Wuhan Shared Folder/to Xianqing Shao/demod tab/Stable/abc_demod_SN(A0522600007)_FW(0x1011107)_20220922-19-17-44.csv'
    # filter_design(csv_path,plot_en=True,parent_f_div=1)
    # filter_design(csv_path, plot_en=True, parent_f_div=1,fs=100e3, f_parent=6667, f_child=6667)

    # filter_design2(csv_path, plot_en=True, fs=100e3, FreqDivisor=None, theta_p=160, theta_c=55, amp=100)
    #
    # filter_design(csv_path, plot_en=True, fs=160e6 / 4 / 283 / 2, f_parent=5889, f_child=3926)
    # demod_filter_compare(csv_path,b=[0.01150221,0,-0.01150221],a=[1,-1.92383563,0.97699557],plot_en=True, fs=160e6/4/283/2,f_parent=5235,f_child=3272)
    apc_tuning_enable = 0
    abc_tuning_enable = 0
    tec_tuning_enable = 0

    if apc_tuning_enable:
        # ######## APC ########
        run_ver = Version(b)
        apc_test_dir = 'C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/APC_Tuning/record_SN({})_FW({})'.format(
            get_module_sn(), hex(run_ver.val['active']))
        if not (os.path.exists(apc_test_dir)):
            os.makedirs(apc_test_dir)
        p_i_list = [
            # (0.02, 0.01, 0.005, 0.003),
            (0.025, 0.015, 0.01, 0.005),
            # (0.05, 0.03, 0.02, 0.01),
            # (0.05, 0.03, 0.01, 0.005),
        ]
        txpower_tar = [-20,-10,-4,-2]
        for param in p_i_list:
            for target in txpower_tar:
            # APC_Tuning(param[0], param[1], 'COM7', 500, 60, trans=True, jpg_dir=apc_test_dir)
                APC_SOA_Tuning(param[0], param[1], param[2], param[3],True, target,'COM3', 900, 100, trans=True, jpg_dir=apc_test_dir)
        print(result_tuning)
    # ######## APC ########

    if abc_tuning_enable:
        # ######## ABC ########
        run_ver = Version(b)
        abc_test_dir = "C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/ABC_Tuning/record_SN({})_FW({})_{}".format(
            get_module_sn(), hex(run_ver.val['active']), time.strftime("%Y%m%d%H%M%S"))
        if not (os.path.exists(abc_test_dir)):
            os.makedirs(abc_test_dir)
        p_i_list = [
            (3e-6, 5e-6),
            # (3e-6, 1.5e-5),
            # (3e-6, 2.0e-5),
            # (1.2e-5, 2.0e-5),
            # (1e-5, 0),
            # (5e-6, 0),
            # (2e-6, 0),
            # (1e-6, 0),
        ]
        for param in p_i_list:
            # ABC_Tuning(param[0], param[1], para_cfg=True, port='COM7', plot_num=300, plot_num_trans=50, trans=True, jpg_dir=abc_test_dir)
            ABC_Tuning(param[0], param[1], para_cfg=False, port='COM3', plot_num=150, plot_num_trans=50, trans=True,
                       jpg_dir=abc_test_dir)
        # ######## ABC ########
    if tec_tuning_enable:
        # ######## TEC ########
        run_ver = Version(b)
        tec_test_dir = 'C:/Users/xianqing.shao62/Documents/Private documents/Test_Records/aCFP2/TEC_Tuning/record_SN({})_FW({})'.format(
            get_module_sn(), hex(run_ver.val['active']))
        if not (os.path.exists(tec_test_dir)):
            os.makedirs(tec_test_dir)
        p_i_list = [
            # (0.11, 0.01),
            (0.11, 0.01),
        ]
        tuning_target = [50]
        for param in p_i_list:
            # for target in tuning_target:
            TEC_Tuning(param[0], param[1], True,'COM3', 500, 300, trans=True, jpg_dir=tec_test_dir)
        print(result_tuning)


    sys.exit(0)
