import serial
import time
import configparser
import os
import serial.tools.list_ports
import binascii

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")
SER_BAUDRATE = cf.getint("device", "baudrate")


def set_dldsp(binfilepath):
    with open(binfilepath, 'rb') as f:
        bin = f.read()

    return("OK! " + str(len(bin)))


# def set_package(binfilepath):
#     # with open('../'+binfilepath, 'rb') as f:
#     # 	bin = f.read()
#     # return("OK! " + str(len(bin)))
#     return(binfilepath)


def getFileCRC(_path):
    try:
        blocksize = 1024 * 64
        f = open(_path, "rb")
        str = f.read(blocksize)
        crc = 0

        while(len(str) != 0):
            crc = binascii.crc32(str, crc)
            str = f.read(blocksize)
        f.close()
    except:
        print('get file crc error!')

    return crc
    # print(crc)

def dot_split_style_version(version):
    ver = version[2:]
    ver = ver.rjust(8,'0')
    v1 = int( '0x' + ver[0:2], 16)
    v2 = int( '0x' + ver[2:4], 16)
    v3 = int( '0x' + ver[4:6], 16)
    v4 = int( '0x' + ver[6:8], 16)
    return "{}.{}.{}.{}".format(v1, v2, v3, v4)


def merge_files(up_files, prod_type):
    print('merge_files.............................')
    print(prod_type)
    print(up_files)
    cmd_str = ""
    output_filename = []
    output_filename_all = ""
    up_files_list = up_files.split(',')
    print(up_files_list)

    f_pre_path = "../../Webview/"

    for f in up_files_list:
        if ".xlsx" in f:
            sn = f.split('-')[0]
            cmd_str = cmd_str + " --cfg " + f_pre_path + f + " --sn " + str(sn)
            output_filename.append("-CFG_" + str(sn))
        elif "flash_image_normal_" in f:
            # -d ../../Release/dsp_test.bin -dr 0x000b0300
            v = f.lower().replace('flash_image_normal_v', '').replace('_n.bin', '').split('_')
            ver = ''
            for i in v:
                v_tmp = '{:02X}'.format(int(i))
                ver = ver + v_tmp
            dsp_version = '0x' + ver
            cmd_str = cmd_str + " -d " + f_pre_path + f + " -dr " + str(dsp_version)

            dsp_ver = dot_split_style_version(dsp_version)
            output_filename.append("-DSP_" + dsp_ver)             
        elif "chameleon-main-" in f:
            cmd_str = cmd_str + " -m " + f_pre_path + f
            # chameleon-main-20a05.bin 
            fw_ver = dot_split_style_version('0x' + f.split('-')[2].split('.')[0])
            output_filename.append("-FW_" + fw_ver)
        elif "chameleon-slave-" in f:
            cmd_str = cmd_str + " -s " + f_pre_path + f
            pass

    output_filename.reverse()
    for item in output_filename:
        if item != "":
           output_filename_all += item

    output = ' -b ' + 'MERGE' + output_filename_all + '.bin' + ' -w -v'

    cmd_str = cmd_str + output
    print("npsbf.bat " + cmd_str)
    print('call batch: (npsbf.py) package files  ...')
    os.system("npsbf.bat " + cmd_str)
    print('batchend ...')
    # return "ok"

    filename = 'MERGE' + output_filename_all + ".bin"
    return  "<a href=" + filename + ">" + filename + "</a>"