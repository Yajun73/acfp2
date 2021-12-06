import sys
sys.path.append(r'..\..')
import ctypes
import configparser
from Python.chameleon.broker import Broker
from Python.chameleon.ddm import DDM

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")
SER_BAUDRATE = cf.getint("device", "baudrate")

b = Broker()
b.port = SER_PORT
b.baudrate = SER_BAUDRATE

# def btn_get_ddm_values():
#     d = DDM(b)
#     return (str(d.tx_power) + ',' + str(d.rx_power) + ',' + str(d.siop) + ',' +
#             str( round(d.case_temp, 2)) + ',' + str( round(d.vcc, 2)) + ',' +
#             str( round(d.dsp_junction_temp, 2)) + ',' + str( round(d.dsp_avg_temp, 2)))




def btn_get_ddm_values():
    d = DDM(b)
    # dt1_hrx2_text = ctypes.c_int16(b.mdio_read(0x9090)).value / 256.0
    # dt2_lrx_text = ctypes.c_int16(b.mdio_read(0x9091)).value / 256.0
    # dt3_ltx_v_text = ctypes.c_int16(b.mdio_read(0x9092)).value / 256.0
    # dt4_htx_top_0_text = ctypes.c_int16(b.mdio_read(0x9093)).value / 256.0
    dt1_hrx2_text = ctypes.c_int16(b.mdio_read(0x904B)).value / 256.0
    dt2_lrx_text = ctypes.c_int16(b.mdio_read(0x904C)).value / 256.0
    dt3_ltx_v_text = ctypes.c_int16(b.mdio_read(0x904D)).value / 256.0
    dt4_htx_top_0_text = ctypes.c_int16(b.mdio_read(0x904E)).value / 256.0

    # Laser Bias Current (0xB360/B370) /10 mA
    # ITLA Case Temperature (0x9094)  /256  
    # ITLA Laser Temperature (0xB340/B380) /256
    # Rx Input Total Power (0xB4E0/B350) /100 dbm

    Laser_Bias_Current = b.mdio_read(0xB360) / 10.0
    ITLA_Case_Temperature = ctypes.c_int16(b.mdio_read(0x9094)).value / 256.0
    ITLA_Laser_Temperature = ctypes.c_int16(b.mdio_read(0xB340)).value / 256.0
    # Rx_Input_Total_Power = ctypes.c_int16(b.mdio_read(0xB4E0)).value / 100.0

    return (str(d.tx_power) + ',' + str(d.rx_power) + ',' + str(d.siop) + ',' +
            str(round(d.case_temp, 2)) + ',' + str(round(d.vcc, 2)) + ',' +
            str(round(dt1_hrx2_text, 2)) + ',' +
            str(round(dt2_lrx_text, 2)) + ',' +
            str(round(dt3_ltx_v_text, 2)) + ',' +
            str(round(dt4_htx_top_0_text, 2)) + ',' +
            str(round(Laser_Bias_Current, 2)) + ',' +
            str(round(ITLA_Case_Temperature, 2)) + ',' +
            str(round(ITLA_Laser_Temperature, 2))
            # str(round(Rx_Input_Total_Power, 2))
            )


def btn_set_tx_power(tx_power_val):
    d = DDM(b)
    d.tx_power = float(tx_power_val)
    return "btn_set_tx_power ok"


def btn_set_mdio_val(mdio_reg, mdio_val):
    b.mdio_write(int(mdio_reg, 16), int(mdio_val, 16))
    return "btn_set_mdio_val ok"


def btn_get_mdio_val(mdio_reg):
    ret = b.mdio_read(int(mdio_reg, 16))
    return str(hex(ret))


def btn_set_mdio_val1(mdio_reg, mdio_val):
    if '0x' in mdio_val or '0X' in mdio_val:
        mdio_val = int(mdio_val, 16)
    else:
        mdio_val = int(mdio_val)

    if '0x' in mdio_reg or '0X' in mdio_reg:
        mdio_reg = int(mdio_reg, 16)
    else:
        mdio_reg = int(mdio_reg)

    b.mdio_write(int(mdio_reg), int(mdio_val))
    return "btn_set_mdio_val ok"