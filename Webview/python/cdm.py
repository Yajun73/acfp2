import sys
sys.path.append(r'..\..')
# import serial
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.ain import Ain
# from Python.chameleon.aout import Aout
# from Python.chameleon.cdm import TEC
from Python.chameleon.cdm import DriverSPI
from Python.chameleon.cdm import CDM

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


def btn_get_tartget():
    cdm = CDM(b)
    return str(cdm.tec.target)


def btn_set_tartget(target_set_p1):
    cdm = CDM(b)
    cdm.tec.target = float(target_set_p1)
    return "OK"


def btn_get_service():
    cdm = CDM(b)
    if cdm.tec.service:
        return 'YES'
    else:
        return 'NO'


def btn_set_service(service_set_p1):
    cdm = CDM(b)
    if int(service_set_p1) == 1:
        cdm.tec.service = True
    else:
        cdm.tec.service = False
    return "OK"


def btn_get_reg(reg_p1):
    driver = DriverSPI(b)
    return hex(driver.regr(int(reg_p1, 16)))


def btn_set_reg(reg_p1):
    driver = DriverSPI(b)
    driver.regw(int(reg_p1, 16))
    return "OK"


# def btn_get_power():
# 	if cdm.power:
# 		return "ON"
# 	else:
# 		return "OFF"


def btn_set_power(power_set_p1):
    cdm = CDM(b)
    if int(power_set_p1) == 1:
        cdm.power = True
        return "power on"
    else:
        cdm.power = False
        return "power off"


def btn_get_peak_detector(peak_detector_get_p1):
    driver = DriverSPI(b)
    # return hex(driver.peak_detector(int(peak_detector_get_p1)))
    n0 = driver.peak_detector(0)
    n1 = driver.peak_detector(1)
    n2 = driver.peak_detector(2)
    n3 = driver.peak_detector(3)
    return str(n0) + "," + str(n1) + "," + str(n2) + "," + str(n3)


def btn_get_gain(gain_get_p1):
    driver = DriverSPI(b)
    # return hex(driver.gain_get(int(gain_get_p1)))
    n0 = driver.gain_get(0)
    n1 = driver.gain_get(1)
    n2 = driver.gain_get(2)
    n3 = driver.gain_get(3)
    return str(n0) + "," + str(n1) + "," + str(n2) + "," + str(n3)


def btn_set_gain(gain_set_p0, gain_set_p1, gain_set_p2, gain_set_p3):
    driver = DriverSPI(b)
    if len(gain_set_p0) != 0:
        driver.gain_set(0, int(gain_set_p0))

    if len(gain_set_p1) != 0:
        driver.gain_set(1, int(gain_set_p1))

    if len(gain_set_p2) != 0:
        driver.gain_set(2, int(gain_set_p2))

    if len(gain_set_p3) != 0:
        driver.gain_set(3, int(gain_set_p3))

    return "OK"


def btn_get_pkctl(pkctl_get_p1):
    driver = DriverSPI(b)
    return hex(driver.pkctl_get(int(pkctl_get_p1)))


def btn_set_pkctl(pkctl_set_p1, pkctl_set_p2):
    driver = DriverSPI(b)
    driver.pkctl_set(int(pkctl_set_p1), int(pkctl_set_p2))
    return "OK"


def btn_get_squelch(squelch_get_p1):
    driver = DriverSPI(b)
    return hex(driver.squelch_get(int(squelch_get_p1)))


def btn_set_squelch(squelch_set_p1, squelch_set_p2):
    driver = DriverSPI(b)
    driver.squelch_set(int(squelch_set_p1), int(squelch_set_p2))
    return "OK"


def btn_get_squelch_all():
    cdm = CDM(b)
    return cdm.drv.squelch_all


def btn_set_squelch_all(squelch_all_set_p1):
    cdm = CDM(b)
    if int(squelch_all_set_p1) == 1:
        cdm.drv.squelch_all = 1
    else:
        cdm.drv.squelch_all = 0
    return "OK"


def btn_get_temperature():
    aio = Ain(b, 'MOD_THERM_ADC')
    val = str(round(aio.aval, 3))
    return val
