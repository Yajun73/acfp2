import sys
sys.path.append(r'..\..')
import serial
import time
import configparser
# import os
import serial.tools.list_ports
import requests
import json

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
    elif val == 7:
        dsp_working_mode_str = "CANOPUS_MODE_300G_16QAMps"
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

    # Framer_A selcet and Host signal type choose: 
    # 0: unused
    # 1: OTL
    # 2: FlexO
    # 3: 100GEBA
    # 4: 100GEBJSR
    # 5: 100GEBJLR
    # 6: 400GE
    # 7: FLEXO_LITE
    host_signal_type = ["unused",
        "OTL",
        "FlexO",
        "100GEBA",
        "100GEBJSR",
        "100GEBJLR",
        "400GE",
        "FLEXO_LITE"]
    host_signal_type_4framer = {}
    for f1 in range(3):
        for f2 in range(f1+1,4,1):   
            host_signal_type_4framer[1<<(f1*4)|1<<(f2*4)] = "2xOTU4"
            host_signal_type_4framer[2<<(f1*4)|2<<(f2*4)] = "2xOTUC"
            for signal_type1 in [3,4,5]: 
                for signal_type2 in [3,4,5]:  
                    host_signal_type_4framer[signal_type1<<(f1*4)|signal_type2<<(f2*4)] = "2x100GE"

    for f1 in range(2):
        for f2 in range(f1+1,3,1):
            for f3 in range(f2+1,4,1):
                host_signal_type_4framer[1<<(f1*4)|1<<(f2*4)|1<<(f3*4)] = "3xOTU4"
                for signal_type1 in [3,4,5]: 
                    for signal_type2 in [3,4,5]:  
                        for signal_type3 in [3,4,5]:
                            host_signal_type_4framer[signal_type1<<(f1*4)|signal_type2<<(f2*4)|signal_type3<<(f3*4)] = "3x100GE"

    host_signal_type_4framer[0x0066] = "1x200GE"
    host_signal_type_4framer[0x1111] = "4xOTU4"
    host_signal_type_4framer[0x2222] = "OTUC4"
    host_signal_type_4framer[0x5555] = "4x100GE"
    host_signal_type_4framer[0x6666] = "1x400GE"
    # for (key,v) in host_signal_type_4framer.items():
    #     print("{:#06x}:{}".format(key,v))
    val_9003 = b.mdio_read(0x9003)
    if val_9003 in host_signal_type_4framer.keys():
        host_signal_type_str = host_signal_type_4framer[val_9003]
    else:
        host_signal_type_str = "unkown"

    # host_signal_type_str = host_signal_type[int(b.mdio_read(0x9003) & 0x000f )]
    return (vendor_str + ',' + module_name_str + ',' + module_sn_str + ',' +
            dsp_working_mode_str + ',' + host_signal_type_str)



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


# def btn_get_mod_dsp_info2():
#     b = Broker()
#     b.port = SER_PORT
#     b.baudrate = SER_BAUDRATE
#     b.mdio_write_set_ready()
#     flash = Flash(b)
#     image_a_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR)         
#     image_b_header = flash.get_dsp_header(Flash.DSP_FW_START_ADDR_2ND)
#     print('DSP Image A', hex(image_a_header['length']), hex(image_a_header['crc']), hex(image_a_header['revision']))    
#     print('DSP Image B', hex(image_b_header['length']), hex(image_b_header['crc']), hex(image_b_header['revision']))    
#     # dsp_a_len = hex(image_a_header['length'])
#     # dsp_a_crc = hex(image_a_header['crc'])
#     dsp_a_rev = "<span style='color:blue'>" + dot_split_style_version(hex(image_a_header['revision'])) +"</span>"
#     # dsp_b_len = hex(image_b_header['length'])
#     # dsp_b_crc = hex(image_b_header['crc'])
#     dsp_b_rev = "<span style='color:blue'>" + dot_split_style_version(hex(image_b_header['revision'])) +"</span>"

#     dsp_select = b.mdio_read(0x902b)
#     if dsp_select == 0:
#         dsp_a_select_str =  "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
#         dsp_b_select_str = '---'
#     elif dsp_select == 1:
#         dsp_a_select_str = '---'
#         dsp_b_select_str =  "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
#     else:
#         dsp_a_select_str =  "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
#         dsp_b_select_str = '---'

#     ret_txt1 = dsp_a_rev + ',' + dsp_b_rev + ',' + dsp_a_select_str + ',' + dsp_b_select_str

#     #################################################################################
#     v = Version(b)
#     d=v.info()
#     print(d)

#     # print('----')

#     # {'image_A': {'ver': '0x1010700', 'release': '0.1.1.7.0', 'active': True}, 
#     # 'image_B': {'ver': 'INVALID', 'release': 'INVALID', 'active': False}}
#     a_mf_version = d['image_A']['ver']

#     if d['image_A']['release'] == "INVALID":
#         a_mf_version_str = "<span style='color:blue'>" + "INVALID"  + "</span>"
#     else:
#         rv=d['image_A']['release'].split('.')
#         a_mf_version_str = "<span style='color:blue'>" + "{}.{}.{}".format(rv[1],rv[2],rv[3])  + "</span>"

#     a_mf_status = d['image_A']['active']
#     if a_mf_status:
#         a_mf_status_str = "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
#     else:
#         a_mf_status_str = "<span style='color:blue'>" + '---'  + "</span>"

#     b_mf_version = d['image_B']['ver']

#     if d['image_B']['release'] == "INVALID":
#         b_mf_version_str = "<span style='color:blue'>" + "INVALID"  + "</span>"
#     else:
#         rv=d['image_B']['release'].split('.')
#         b_mf_version_str = "<span style='color:blue'> " + "{}.{}.{}".format(rv[1],rv[2],rv[3])  + "</span>"

#     b_mf_status = d['image_B']['active']
#     if b_mf_status:
#         b_mf_status_str = "<span style='color:green'> Running &nbsp; <i class='glyphicon glyphicon-ok'></i> </span>"
#     else:
#         b_mf_status_str = "<span style='color:blue'>" + '---'  + "</span>"

#     ret_txt2 = a_mf_version_str + ',' + b_mf_version_str  + ',' + a_mf_status_str + ',' + b_mf_status_str

#     ret_txt = ret_txt1 + ',' + ret_txt2
#     # print(ret_txt)

#     return ret_txt


def btn_get_mod_dsp_info2():
    b = Broker()
    b.port = SER_PORT
    b.baudrate = SER_BAUDRATE
    v = Version(b)
    return json.dumps(v.all_info())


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
