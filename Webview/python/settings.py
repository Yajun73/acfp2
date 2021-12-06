import sys
sys.path.append(r'..\..')
import serial
import time
import configparser
# import os
import serial.tools.list_ports
import requests

import zipfile

from Python.chameleon.broker import Broker
from Python.chameleon.version import Version

from Python.chameleon.flash import Flash
# from Python.chameleon.canopus import Canopus
# import os.path
# import sys


cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")
SER_BAUDRATE = cf.getint("device", "baudrate")
GUI_VER = cf.get("GUI Info", "Version")


def get_settings_1():
    # settings_1_str = SER_PORT + "," + str(SER_BAUDRATE)
    # return settings_1_str
    portname_str = ""
    for n, (portname, desc,
            hwid) in enumerate(sorted(serial.tools.list_ports.comports())):
        if portname == SER_PORT:
            portname_str = portname_str + "<option selected>" + portname + "</option>"
        else:
            portname_str = portname_str + "<option>" + portname + "</option>"

    data = {"port": portname_str, "baudrate": str(SER_BAUDRATE)}
    return data


def set_settings_1(device_port_val, device_baudrate_val):
    cf.set("device", "port", device_port_val)
    cf.set("device", "baudrate", device_baudrate_val)

    with open("settings.ini", "w+") as f:
        cf.write(f)

    return "Set successfully."


def set_software_upgrade(up_file):
    #first download it
    res = requests.get(up_file, stream=True)

    if res.status_code != 200:
        return 'not need upgrade'

    f = open('../webview-upgrade.zip', 'wb')
    for chunk in res.iter_content(chunk_size=512):
        if chunk:
            f.write(chunk)
    f.close()
    #extract it

    zip_name = '../webview-upgrade.zip'

    zfobj = zipfile.ZipFile(zip_name)
    zfobj.extractall('../')
    zfobj.close()
    return 'upgrade ok'


def btn_get_fw_version():
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        #return("connect_error1")
        return '---'

    tx1 = ("*fw_version -g\r\n").encode()
    ser.write(tx1)

    time.sleep(0.1)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
        if str(ser.read(ser.inWaiting())) == 'b\'\'':
            break

    ser.close()

    s1 = str(buffer_string)
    s2 = s1.split(">")
    s3 = s2[1].split('\\')
    buffer_string = s3[0]
    return str(buffer_string)


def btn_get_evb_version():
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        #return("connect_error1")
        return '---'

    tx1 = ("*s25fl -r 0x7FF0000 4\r\n").encode()
    ser.write(tx1)

    time.sleep(0.1)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
        if str(ser.read(ser.inWaiting())) == 'b\'\'':
            break

    ser.close()

    s1 = str(buffer_string)
    s2 = s1.split(">")
    s3 = s2[1].split('\\')
    buffer_string = s3[0]
    return str(buffer_string)


def btn_get_gui_version():
    # huabin
    try:
        print("mdio_write_set_ready ...")
        b = Broker()
        b.port = SER_PORT
        b.baudrate = SER_BAUDRATE
        ret = b.mdio_write_set_ready()
        return GUI_VER
    except:
        return ' ---'


def btn_get_mod_info():
    ret_txt = ''
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    v = Version(b)
    ret_txt += str(v)
    return ret_txt


def btn_get_mod_info1():
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    info_str = ''

    vendor_str = ''
    for reg in range(0x8021, 0x8021 + 16):
        ret = b.mdio_read(reg)
        vendor_str = vendor_str + chr(ret)

    module_name_str = ''
    for reg in range(0x8034, 0x8034 + 16):
        ret = b.mdio_read(reg)
        module_name_str = module_name_str + chr(ret)

    module_sn_str = ''
    for reg in range(0x8044, 0x8044 + 16):
        ret = b.mdio_read(reg)
        module_sn_str = module_sn_str + chr(ret)

    ret = b.mdio_read(0x900b)
    # print(ret)
    # print(type(ret))
    # idx = '{:016b}'.format(ret)[0:7]
    # print(idx)
    # print('*' * 10)
    # val = int(idx, 2)

    val = int(ret & 0xff)
    print(val)
    print('*' * 10)

    if val == 0:
        dsp_working_mode_str = "CANOPUS_MODE_200G_QPSK"
    elif val == 1:
        dsp_working_mode_str = "CANOPUS_MODE_200G_16QAM_PS"
    elif val == 2:
        dsp_working_mode_str = "CANOPUS_MODE_400G_16QAM_SDFEC"
    elif val == 3:
        dsp_working_mode_str = "CANOPUS_MODE_400G_16QAMps_67Gbd"
    elif val == 4:
        dsp_working_mode_str = "CANOPUS_MODE_400G_16QAMps_69Gbd"
    elif val == 5:
        dsp_working_mode_str = "CANOPUS_MODE_400G_16QAM_ZR_400GE"
    elif val == 6:
        dsp_working_mode_str = "CANOPUS_MODE_400G_16QAM_ZR_4x100GE"
    elif val == 16:
        dsp_working_mode_str = "DENEB_MODE_400G_16QAM_ZR"
    elif val == 17:
        dsp_working_mode_str = "DENEB_MODE_100G_QPSK_OpenZR_Plus"
    elif val == 18:
        dsp_working_mode_str = "DENEB_MODE_200G_QPSK_OpenZR_Plus"
    elif val == 19:
        dsp_working_mode_str = "DENEB_MODE_300G_8QAM_OpenZR_Plus"
    elif val == 20:
        dsp_working_mode_str = "DENEB_MODE_400G_16QAM_OpenZR_Plus"       
    elif val == 21:
        dsp_working_mode_str = "DENEB_MODE_100G_QPSK_OpenRoadm"   
    elif val == 22:
        dsp_working_mode_str = "DENEB_MODE_200G_16QAM_OpenRoadm"   
    elif val == 23:
        dsp_working_mode_str = "DENEB_MODE_200G_QPSK_OpenRoadm"   
    elif val == 24:
        dsp_working_mode_str = "DENEB_MODE_300G_8QAM_OpenRoadm"   
    elif val == 25:
        dsp_working_mode_str = "DENEB_MODE_400G_16QAM_OpenRoadm"                   
    else:
        dsp_working_mode_str = "---"

    # if val == 5:
    #     dsp_working_mode_str = "200G-16QAM-PS"
    # elif val == 4:
    #     dsp_working_mode_str = '200G-QPSK'
    # elif val == 3:
    #     dsp_working_mode_str = '100G-QPSK'
    # elif val == 8:
    #     dsp_working_mode_str = '400G-16QAM'
    # elif val == 0xf:
    #     dsp_working_mode_str = '400ZR'
    # else:
    #     dsp_working_mode_str = '---'

    return (vendor_str + ',' + module_name_str + ',' + module_sn_str + ',' +
            dsp_working_mode_str)


# def btn_get_mod_dsp_info():
# 	ret_txt = ''
# 	b = Broker()
# 	b.port = SER_PORT
# 	b.baudrate = SER_BAUDRATE
# 	c = Canopus(b)
# 	ret_txt += str(c.read_firmware_information())
# 	return ret_txt


def btn_get_mod_dsp_info():
    ret_txt = ''
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    # read dsp version from register not from dsp API
    ret_txt = ""
    # c = Canopus(b)
    # ret_txt += str(c.read_firmware_information())
    ret = b.mdio_read(0x900c)
    n1 = int('{:016b}'.format(ret)[0:8], 2)
    n2 = int('{:016b}'.format(ret)[8:16], 2)
    ret = b.mdio_read(0x900d)
    n3 = int('{:016b}'.format(ret)[0:8], 2)
    n4 = int('{:016b}'.format(ret)[8:16], 2)
    ret_txt = str(n1) + "." + str(n2) + "." + str(n3) + "." + str(n4)
    return ret_txt


def dot_split_style_version(version):
    ver = version[2:]
    ver = ver.rjust(8,'0')
    v1 = int( '0x' + ver[0:2], 16)
    v2 = int( '0x' + ver[2:4], 16)
    v3 = int( '0x' + ver[4:6], 16)
    v4 = int( '0x' + ver[6:8], 16)
    return "{}.{}.{}.{}".format(v1, v2, v3, v4)


def dot_split_style_version1(version):
    try:
        ver = version[2:]
        ver = ver.rjust(8,'0')
        # v1 = int( '0x' + ver[0:2], 16)
        v1_1 = int( '0x' + ver[0:1], 16)
        v1_2 = int( '0x' + ver[1:2], 16)
        v2 = int( '0x' + ver[2:4], 16)
        v3 = int( '0x' + ver[4:6], 16)
        v4 = int( '0x' + ver[6:8], 16)
        return "{}.{}.{}.{}.{}".format(v1_2, v2, v3, v4, v1_1)
    except:
        return "INVALID"


def btn_get_mod_dsp_info1():
    ret_txt = ''
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    b.mdio_write_set_ready()
    flash = Flash(b)
    image_a_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR)         
    image_b_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR_2ND)
  
    print('DSP Image A', hex(image_a_header['length']), hex(image_a_header['crc']), hex(image_a_header['revision']))    
    print('DSP Image B', hex(image_b_header['length']), hex(image_b_header['crc']), hex(image_b_header['revision']))    
    
    a_len = hex(image_a_header['length'])
    a_crc = hex(image_a_header['crc'])
    a_rev = hex(image_a_header['revision'])+ "<span style='color:blue'> (" + dot_split_style_version(hex(image_a_header['revision']))  + ")</span>"
    b_len = hex(image_b_header['length'])
    b_crc = hex(image_b_header['crc'])
    b_rev = hex(image_b_header['revision']) + "<span style='color:blue'> (" + dot_split_style_version(hex(image_b_header['revision']))  + ")</span>"

    ret_txt =  a_len+','+a_crc+','+a_rev+','+b_len+','+b_crc+','+b_rev
    return ret_txt


def dsp_erase(img):
    print("dsp_erase", img)
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    b.mdio_write_set_ready()
    flash = Flash(b)

    if img == "A":
        src_addr = Flash.DSP_FW_START_ADDR
        flash.erase_sector_x(src_addr, 0x100) 
        print('erase A...')
        return "Erase image: A, OK!"
    else:
        src_addr = Flash.DSP_FW_START_ADDR_2ND         
        flash.erase_sector_x(src_addr, 0x100) 
        print('erase B...')
        return "Erase image: B, OK!"


def btn_get_mf_version():
    print('btn_get_mf_version...')
    motsucrof = cf.get("GUI Info", "motsucrof")

    print(motsucrof)

    ret_txt = ''
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    v = Version(b)
    d=v.info()
    print(d)

    a_mf_version = d['image_A']['ver']

    if motsucrof == 'false':
        a_mf_version_str = str(a_mf_version) + "&nbsp; <span style='color:blue'> (" + d['image_A']['release']  + ")</span>"
    else:
        rv=d['image_A']['release'].split('.')
        a_mf_version_str = "<span style='color:blue'>" + "{}.{}.{}.{}".format(rv[0],rv[1],rv[2],rv[3])  + "</span>"

    a_mf_status = d['image_A']['active']
    if a_mf_status:
        a_mf_status_str = "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
    else:
        a_mf_status_str = '---'

    b_mf_version = d['image_B']['ver']

    if motsucrof == 'false':
        b_mf_version_str = str(b_mf_version) + "&nbsp; <span style='color:blue'> (" + d['image_B']['release']  + ")</span>"
    else:
        rv=d['image_B']['release'].split('.')
        b_mf_version_str = "<span style='color:blue'> " + "{}.{}.{}.{}".format(rv[0],rv[1],rv[2],rv[3])  + "</span>"


    b_mf_status = d['image_B']['active']
    if b_mf_status:
        b_mf_status_str = "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
    else:
        b_mf_status_str = '---'

    ret_txt = a_mf_version_str + ',' + a_mf_status_str + ',' + b_mf_version_str + ',' + b_mf_status_str
    print(ret_txt)
    return ret_txt


def set_dsp_working_mode(dsp_working_mode):
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    b.pin_set('LPW', 1)
    time.sleep(1.5)

    if int(dsp_working_mode) == 1:  #200G-QPSK
        b.mdio_write(0x900B, 0x400)
    elif int(dsp_working_mode) == 2:  #400ZR
        b.mdio_write(0x900B, 0xf00)
    else:
        b.mdio_write(0x900B, 0xf00)

    b.pin_set('LPW', 0)
    # check_module_ready()
    print("set_dsp_working_mode ok")
    return "Set successfully."
