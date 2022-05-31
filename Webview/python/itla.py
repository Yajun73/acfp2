import sys
sys.path.append(r'..\..')
import configparser
import ctypes
from Python.chameleon.broker import Broker
# from Python.chameleon.laser import Laser

from Python.chameleon.itla import ITLA

from Python.chameleon.cdm import CDM
from Python.chameleon.abc import ABC
import time

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def btn_get_itla_reg(itla_reg_p1):
    itla = ITLA(b)
    return itla.read(int(itla_reg_p1, 16))


def btn_set_itla_reg(itla_reg_p1, itla_reg_p2):
    itla = ITLA(b)
    itla.write(int(itla_reg_p1, 16), int(itla_reg_p2))
    return "btn_set_itla_reg ok"


def btn_get_itla_current_values():
    itla = ITLA(b)
    get_cur_frequency = itla.frequency
    get_cur_power = itla.power
    get_temperature = itla.temperature
    get_channel = itla.channel
    get_grid = itla.grid
    return str(get_cur_frequency) + ',' + str(get_cur_power) + ',' + str(
        get_temperature) + ',' + str(get_channel) + ',' + str(get_grid)


def btn_set_itla_status(itla_status):
    itla = ITLA(b)
    itla.dis_n = int(itla_status)
    return "btn_set_itla_status ok : " + str(itla_status)


def btn_get_itla_status():
    itla = ITLA(b)
    return itla.dis_n


def btn_get_itla_settings_freq():
    return 200


def btn_set_itla_settings_freq(itla_settings_freq):
    itla = ITLA(b)
    itla.frequency_setting(float(itla_settings_freq))
    return "btn_set_itla_settings_freq ok : " + str(itla_settings_freq)


# def btn_get_itla_settings_grid():
#   return 200

# def btn_set_itla_settings_grid(itla_settings_grid):
#   return "btn_set_itla_settings_grid ok : " + str(itla_settings_grid)


def btn_get_itla_settings_channel():
    return 200


def btn_set_itla_settings_channel(itla_settings_channel):
    itla = ITLA(b)
    itla.channel = (int(itla_settings_channel))
    return "btn_set_itla_settings_channel ok : " + str(itla_settings_channel)


def btn_get_itla_settings_fine_tune():
    return 200


def btn_set_itla_settings_fine_tune(itla_settings_fine_tune):
    return "btn_set_itla_settings_fine_tune ok : " + str(
        itla_settings_fine_tune)


def btn_get_itla_settings_power():
    itla = ITLA(b)
    power = str(itla.power)
    return power


def btn_set_itla_settings_power(itla_settings_power):
    itla = ITLA(b)
    itla.frequency = (float(itla_settings_power))
    return "btn_set_itla_settings_power ok : " + str(itla_settings_power)


def btn_get_itla_current_values_byMSAReg():
    #itla = ITLA(b)

    #get_cur_frequency = itla.get_cur_frequency()
    #get_cur_power = itla.get_cur_power()
    #get_temperature = itla.get_temperature()

    fGHz = b.mdio_read(0xB460)
    fTHz = b.mdio_read(0xB450)
    get_cur_frequency = fGHz / 20 / 1000 + fTHz

    # get_cur_power = b.mdio_read(0xB330) / 100
    get_cur_power = ctypes.c_short(b.mdio_read(0xB390)).value / 100

    val = b.mdio_read(0xB340)

    if val >= 0x8000:
        val = val - 0x10000
    get_temperature = b.mdio_read(0xB340) / 256

    val = ctypes.c_short(b.mdio_read(0xB9C0)).value
    get_cur_frequency_offset = val

    return str(get_cur_frequency) + ',' + str(get_cur_power) + ',' + str(
        get_temperature) + ',' + str(get_cur_frequency_offset)


def btn_get_itla_settings_channel_byMSAReg():
    val = b.mdio_read(0xB400)
    chn = val & 0x03FF

    return chn


def btn_set_itla_settings_channel_byMSAReg(itla_settings_channel):
    print(itla_settings_channel)
    itla_settings_channel = int(itla_settings_channel) & 0x3ff
    val = b.mdio_read(0xB400)
    val = val & 0xFC00
    val = val | (itla_settings_channel)
    b.mdio_write(0xB400, val)
    print(hex(val))
    return "btn_set_itla_settings_channel ok : " + str(itla_settings_channel)


def btn_get_itla_settings_fine_tune_byMSAReg():
    tuneVal = b.mdio_read(0xB430)

    return tuneVal


def btn_set_itla_settings_fine_tune_byMSAReg(itla_settings_fine_tune):
    itla_settings_fine_tune = int(itla_settings_fine_tune)
    b.mdio_write(0xB430, itla_settings_fine_tune)

    return "btn_set_itla_settings_fine_tune ok : " + str(
        itla_settings_fine_tune)


def btn_set_itla_settings_fine_tune_byMSAReg(itla_settings_fine_tune):
    itla_settings_fine_tune = int(itla_settings_fine_tune)
    b.mdio_write(0xB430, itla_settings_fine_tune)

    return "btn_set_itla_settings_fine_tune ok : " + str(
        itla_settings_fine_tune)


def btn_set_laser_settings_freq(laser_settings_freq):
    laser_settings_freq = float(laser_settings_freq)
    itla = ITLA(b)
    laser_max_freq_thz= itla.max_frequency/1e6
    if(laser_settings_freq > laser_max_freq_thz):
        print("unsupported freq:{}, max:{}".format(laser_settings_freq, laser_max_freq_thz))
        return "btn_set_laser_settings_freq fail : " + str(laser_settings_freq)
    channel = itla.get_channel_no_by_frequency(laser_settings_freq)
    print('channel:', channel)
    val = b.mdio_read(0xB400)
    val = val & 0xFC00
    val = val | (channel&0x3ff)
    b.mdio_write(0xB400, val)
    print(hex(val))
    return "btn_set_laser_settings_freq ok : " + str(laser_settings_freq)


def btn_set_cw_mode():
    set_squelch_all(True)
    set_cw_mode_abc()
    # set_abc_method_polarity(0,1)

    set_abc_service('OFF')

    return "btn_set_cw_mode ok"


def btn_set_normal_mode():
    set_squelch_all(False)
    set_normal_mode_abc()
    # set_abc_method_polarity(0,0)
    set_abc_service('ON')

    return "btn_set_normal_mode ok"


def set_squelch_all(squelch_all_set_flag):
    cdm = CDM(b)
    if squelch_all_set_flag:
        cdm.drv.squelch_all = 1
    else:
        cdm.drv.squelch_all = 0
    return "OK"


def set_cw_mode_abc():
    abc = ABC(b)
    if abc.method_get(0) == 0:
        for idx in range(0, 6):
            # set pid_p parameters to x10
            pid = list(abc.pid_get(idx))
            print(pid)

            pid[0] = pid[0] / 10

            pid = tuple(pid)
            print(pid)
            abc.pid_set(idx, pid)
            #set polarity
            abc.polarity_set(idx, 0)
            #set method
            abc.method_set(idx, 1)
        time.sleep(20)

    return "set_cw_mode_abc ok"


def set_normal_mode_abc():
    abc = ABC(b)
    if abc.method_get(0) == 1:
        for idx in range(0, 6):
            # set pid_p parameters to x10
            pid = list(abc.pid_get(idx))
            print(pid)

            pid[0] = pid[0] * 10

            pid = tuple(pid)
            print(pid)
            abc.pid_set(idx, pid)
            #set polarity
            abc.polarity_set(idx, 0)
            #set method
            abc.method_set(idx, 0)

    return "set_normal_mode_abc ok"


def set_abc_service(abc_service_val):
    abc = ABC(b)
    if abc_service_val == 'ON':
        abc_service_val = 0x3f
    else:
        abc_service_val = 0
    abc.service = abc_service_val
    return "set_abc_service ok"


def btn_set_itla_settings_grid(itla_settings_grid):
    itla = ITLA(b)
    itla.grid = (float(itla_settings_grid))
    return "btn_set_itla_settings_grid ok : " + str(itla_settings_grid)
