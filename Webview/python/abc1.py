import sys
import random
sys.path.append(r'..\..')
# import serial
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.abc import ABC
from Python.chameleon.aout import Aout

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def set_abc_service(abc_service_val):
    abc = ABC(b)
    if int(abc_service_val) == 1:
        abc_service_val = 0x3f
    else:
        abc_service_val = 0
    abc.service = abc_service_val
    return "set_abc_service ok"


def get_abc_service():
    abc = ABC(b)
    abc_service_val = abc.service
    if abc_service_val == 0:
        return 0
    else:
        return 1


def get_abc_setting():
    abc = ABC(b)
    return list(abc.setting)


def set_abc_setting(abc_freq_idx_val, abc_ampl_val, abc_theta_val,
                    abc_iter_val):
    abc = ABC(b)
    abc.setting = int(abc_freq_idx_val), int(abc_ampl_val), int(
        abc_theta_val), int(abc_iter_val)
    return "set_abc_setting ok"


def set_abc_algo(abc_algo_val):
    abc = ABC(b)
    abc.algo = int(abc_algo_val)
    return "set_abc_abc_algo ok"


def get_abc_algo():
    abc = ABC(b)
    return abc.algo


def get_abc_pid(idx):
    abc = ABC(b)
    L = []
    for item in abc.pid_get(int(idx)):
        L.append(item)

    L.append(abc.polarity_get(int(idx)))
    L.append(abc.step_get(int(idx)))
    L.append(abc.method_get(int(idx)))
    L.append(abc.target_get(int(idx)))
    L.append(abc.theta_get(int(idx)))
    return L


def set_abc_pid(idx, abc_p_val, abc_i_val, abc_d_val, abc_i_min_val,
                abc_i_max_val, abc_polarity_val, abc_step_val, abc_method_val,
                abc_target_val, abc_theta_val):
    abc = ABC(b)
    #set pid
    abc.pid_set(int(idx), (float(abc_p_val), float(abc_i_val), int(abc_d_val),
                           int(abc_i_min_val), int(abc_i_max_val)))
    #set polarity
    abc.polarity_set(int(idx), int(abc_polarity_val))
    #set step
    abc.step_set(int(idx), int(abc_step_val))
    #set method
    abc.method_set(int(idx), int(abc_method_val))
    #set target
    abc.target_set(int(idx), float(abc_target_val))
    #set theta
    abc.theta_set(int(idx), int(abc_theta_val))
    return "set_abc_pid ok"


def set_abc_dither_set(abc_dither_ch, abc_dither_ph):
    abc = ABC(b)
    #set dither
    abc.dither_set(int(abc_dither_ch), int(abc_dither_ph))
    return "set_abc_dither_set ok"


def get_abc_dither_set():
    ph = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
    abc = ABC(b)
    try:
        ph1 = ph[abc.dither_get(0)]
        ph2 = ph[abc.dither_get(1)]
    except:
        ph1 = "---"
        ph2 = "---"
    else:
        ph1 = ph[abc.dither_get(0)]
        ph2 = ph[abc.dither_get(1)]

    return ph1 + "," + ph2


def set_abc_dither(abc_dither_val):
    abc = ABC(b)
    abc.dither = int(abc_dither_val)
    return "set_abc_dither ok"


def get_abc_dither():
    abc = ABC(b)
    abc_dither_val = abc.dither
    if abc_dither_val == 0:
        return 0
    else:
        return 1


def get_abc_demod():
    # abc = ABC(b)
    return "N/A, N/A"


def get_abc_chart_data():
    demo = True
    if demo:
        a = random.randint(0, 50)
        b = random.randint(0, 50)
        c = random.randint(0, 50)
        e = random.randint(0, 50)
        f = random.randint(0, 50)
        g = random.randint(0, 50)
        return str(a) + "," + str(b) + "," + str(c) + "," + str(e) + "," + str(
            f) + "," + str(g)
    else:
        phxp = Aout(b, 'PH_XP_DAC')
        phxi = Aout(b, 'PH_XI_DAC')
        phxq = Aout(b, 'PH_XQ_DAC')
        phyp = Aout(b, 'PH_YP_DAC')
        phyi = Aout(b, 'PH_YI_DAC')
        phyq = Aout(b, 'PH_YQ_DAC')
        return str(phxp) + "," + str(phxi) + "," + str(phxq) + "," + str(
            phyp) + "," + str(phyi) + "," + str(phyq)
