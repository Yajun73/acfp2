import sys
import random
import time
import secrets
import yaml
import math
import struct
sys.path.append(r'..\..')
import serial
import configparser
from Python.chameleon.broker import Broker
# from Python.cfp2dco.dsp import Dsp

from Python.chameleon.canopus import Canopus
from Python.chameleon.canopus_api import CanopusApi

from Python.chameleon.dpin import DPin
from Python.chameleon.ain import Ain
from Python.chameleon.aout import Aout
from Python.chameleon.cdm import CDM
from Python.chameleon.abc import ABC

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT

f = open('../php/dsp_api.yaml')
x = yaml.load(f)

# def startup():
# 	dsp = Dsp(b)
# 	return dsp.startup()


def startup():
    dsp = Canopus(b)
    psen = DPin(b, 'PS_EN')
    tx5v = DPin(b, 'EN_5V_TX')
    # tx15v = DPin(b, 'EN_15V')
    # n4v = DPin(b, 'EN_N4V')
    # rx5v = DPin(b, 'EN_5V_RX')
    # icr3v3 = DPin(b, 'EN_3V3_ICR')
    # oa_xi = Aout(b, 'OA_XI')
    # oa_xq = Aout(b, 'OA_XQ')
    # oa_yi = Aout(b, 'OA_YI')
    # oa_yq = Aout(b, 'OA_YQ')

    # abc.service = 0

    # print('Phase 1: Power-Up and Hardware Reset')
    psen.state = 1
    tx5v.state = 1
    # tx15v.state = 1
    # n4v.state = 1
    # rx5v.state = 1
    # icr3v3.state = 1
    dsp.power(1)
    dsp.reset()
    print("Power Rails Checking ... ")
    print('VDD18: {:.3f}'.format(dsp._vdd18.aval))
    print('VDD: {:.3f}'.format(dsp._vdd.aval))
    print('VDDM: {:.3f}'.format(dsp._vddm.aval))
    print('VDDA: {:.3f}'.format(dsp._vdda.aval))
    print('VDDA12: {:.3f}'.format(dsp._vdda12.aval))

    # Phase 2: Host SPI Communication Bring Up
    epoch = time.time()
    sys.stdout.write('Phase 2: Host SPI Communication Bring Up ... ')
    sys.stdout.flush()
    dsp.bringup_host_spi()
    print('{:.3f} s'.format(time.time() - epoch))

    # Phase 3: Load and Boot Firmware
    epoch = time.time()
    sys.stdout.write('Phase 3: Load and Boot Firmware ... ')
    sys.stdout.flush()
    dsp.load_firmware()
    print('{:.3f} s'.format(time.time() - epoch))

    # Step 5: Verify Successful FW load
    print('Verify Successful FW load')
    regv = dsp.rr(0x0800005c)
    print('0x0800005c = {}'.format(regv))

    # Phase 4: Check Firmware Response (optional)
    epoch = time.time()
    sys.stdout.write('Check Firmware API Response with Echo ... ')
    sys.stdout.flush()
    data = secrets.token_bytes(504)
    response = dsp.Echo(data)
    print('{:.3f} s'.format(time.time() - epoch))

    # cdm = CDM(b)
    # cdm.tec.target = 50.0
    # cdm.tec.active = True
    # cdm.power = True

    # oa_xi.aval = 0.2
    # oa_xq.aval = 0.2
    # oa_yi.aval = 0.2
    # oa_yq.aval = 0.2

    if response[4:] == data:
        dsp.SetHostBallMap(0x00010203, 0x00010203)
        dsp.SetTransceiverMode(0, 1, 20, 0, 4, 17000, 1, 1, 0, 0x00010001,
                               0x00040004, 1)

        dsp.SetLineEgressHighSrPulseShaping(0, 5, 0)
        dsp.SetLineEgressHighSrPulseShaping(1, 5, 0)
        dsp.SetLineEgressHighSrPulseShaping(2, 5, 0)
        dsp.SetLineEgressHighSrPulseShaping(3, 5, 0)

        dsp.SetLineEgressHighSrLaneAmplitude(0, 50461)
        dsp.SetLineEgressHighSrLaneAmplitude(1, 50461)
        dsp.SetLineEgressHighSrLaneAmplitude(2, 50461)
        dsp.SetLineEgressHighSrLaneAmplitude(3, 50461)

        dsp.SetLineEgressHighSrLaneSkew(0, 0)
        dsp.SetLineEgressHighSrLaneSkew(1, 0)
        dsp.SetLineEgressHighSrLaneSkew(2, 0)
        dsp.SetLineEgressHighSrLaneSkew(3, 0)

        # coefs = [0] * 28 + [-38, 115, -38] + [0] * 29
        coefs = [0] * 28 + [0, 115, 0] + [0] * 29
        dsp.SetLineEgressHighSrPreEmphasis(0, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(1, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(2, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(3, coefs, 1)

        dsp.SetLineIngressSkew(0, 0)
        dsp.SetLineIngressSkew(1, 0)

        dsp.SetHostIngressLanePolarity(0)

        dsp.SetOtuClientTestPatternGeneratorConfig(0, 2, 7, 0, 1)
        dsp.SetOtuClientTestPatternGeneratorConfig(2, 2, 7, 0, 1)

        dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(2, 1, 7, 1)

        ingress_status = dsp.GetLineIngressDspStatus()
        return "OK"
    else:
        print("FAILURE!")
        return "FAILURE"


# def state():
# 	dsp = Dsp(b)
# 	return dsp.state()


def set_api(cmdword, params_str, position_str, params_type_str, cmd,
            params_multiply_factor_str):
    response_string = ''
    cmd_lst = []
    for a in cmdword.split(","):
        cmd_lst.append(int(a))

    command = bytearray(cmd_lst)

    if params_str == '':
        pass
    else:
        params_str = params_str[0:-1:1]
        params = params_str.split(",")
        position_str = position_str[0:-1:1]
        position = position_str.split("|")
        params_type_str = params_type_str[0:-1:1]
        params_type = params_type_str.split("|")
        params_multiply_factor_str = params_multiply_factor_str[0:-1:1]
        params_multiply_factor = params_multiply_factor_str.split("|")

        param_val = 0
        idx = 0

        # pass paraments for API 'Read Registers (32-bits)' ------
        begin = 0
        end = 0
        if cmd == 'Read Registers (32-bits)':
            begin = int(params[1])
            end = int(params[2])
        # --------------------------------------------------------
        while idx < len(params):
            print("idx" + str(idx))
            if 'Choice' == params_type[idx]:
                param_val = int(params[idx])
            elif 'Number' == params_type[idx]:
                param_val = int(str(params[idx]).strip())
            elif 'Hexadecimal' == params_type[idx]:
                param_val = int(str(params[idx]).strip(), 16)
            elif 'Float' == params_type[idx]:
                # to do
                param_val = float(params[idx])
                if 1 != int(params_multiply_factor[idx]):
                    param_val = round(param_val *
                                      int(params_multiply_factor[idx]))

            #print("params_type:" + params_type[idx] + "val: " + str(param_val))

            #return str(position[idx])
            position_lst = position[idx].split(",")

            pos_lst = []
            print("position_lst...")
            for a in position_lst:
                pos_lst.append(int(a))
            print(pos_lst)

            if (pos_lst[2] == 0):
                pass
            elif (pos_lst[2] < 8):
                byte_pos = pos_lst[0]
                bits_pos = pos_lst[1]

                bits_mask = 2**pos_lst[2] - 1
                command[byte_pos] &= ~(bits_mask << bits_pos)
                command[byte_pos] |= (param_val & bits_mask) << bits_pos
            else:
                byte_pos = pos_lst[0]
                bytes_size = pos_lst[2] // 8
                pos_offset = 0
                while pos_offset < bytes_size:
                    command[byte_pos + pos_offset] = (param_val >>
                                                      (8 * pos_offset)) & 0xff
                    pos_offset += 1
            idx += 1
            print("--------------------------")

    # dsp = Dsp(b)
    dsp = Canopus(b)
    resArray = dsp.api(command)
    #return str(resArray)

    response_string += str(resArray) + '\r\n'

    response_string += '\r\n'
    response_string += 'command:' + '\r\n'
    response_string += str(command) + '\r\n'

    rx = resArray
    #verify status
    if (rx[2] != 0x00):
        info = "Status Code: " + "(%d) " % rx[2]
        if 0x01 == rx[2]:
            info += "NOT_COMPLETED"
        elif 0x02 == rx[2]:
            info += "INVALID"
        elif 0x03 == rx[2]:
            info += "INVALID_FIELD"
        elif 0x04 == rx[2]:
            info += "FAILED"
        elif 0x05 == rx[2]:
            info += "BUSY"
        elif 0x06 == rx[2]:
            info += "CANCELLED"
        elif 0x07 == rx[2]:
            info += "TIMEOUT"
        elif 0x08 == rx[2]:
            info += "HW_ERROR"
        elif 0x0a == rx[2]:
            info += "ERR_READING"
        elif 0x0b == rx[2]:
            info += "FAIL_CONVERGE"
        elif 0x0c == rx[2]:
            info += "HOST_RX_PLL_UNLOCK"
        elif 0x0d == rx[2]:
            info += "CLOCK_NO_CORRECTION"
        elif 0x0f == rx[2]:
            info += "AGC_FAIL"
        elif 0x10 == rx[2]:
            info += "WRONG_MODE"
        else:
            info += "UNKNOWN"
        info += '\r\n'
        #self.__output.AppendText(info)
        response_string += info
        print(response_string)
        return response_string
    else:
        #print(x[0])
        for a in x:
            #print(a)
            idx = 0
            #if a.get(':cmd') == 'Get Line Ingress DSP Status':
            if a.get(':cmd') == str(cmd):
                #if ':response-decode' in self.__config[':controls'][row]:
                if ':response-decode' in a:
                    # print(self.__config[':controls'][row][':response-decode'])
                    numerator = 0
                    denominator = 0
                    #self.__output.AppendText("Deciphering:\r\n")
                    response_string += "Deciphering:\r\n"

                    idx = 0
                    while idx < len(a[':response-decode']):
                        name = a[':response-decode'][idx][':name']
                        description = a[':response-decode'][idx][
                            ':description']
                        position = a[':response-decode'][idx][':position']
                        bytes_pos = position[0]
                        bits_start = position[1]
                        bits_siz = position[2]
                        # print(bytes_pos, bits_start, bits_siz)
                        if bits_siz < 8:
                            val = rx[bytes_pos]
                            val = (
                                val &
                                (2**bits_siz - 1) << bits_start) >> bits_start
                        else:
                            bytes_siz = bits_siz // 8
                            pos_offset = 0
                            val = 0
                            while pos_offset < bytes_siz:
                                val += rx[bytes_pos +
                                          pos_offset] << (8 * pos_offset)
                                pos_offset += 1
                        if 'numerator' == a[':response-decode'][idx][
                                ':description']:
                            numerator = val
                        elif 'denominator' == a[':response-decode'][idx][
                                ':description']:
                            denominator = val

                        if 'B' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('B',
                                                rx[bytes_pos:bytes_pos + 1])[0]
                            response_string += "  %s decode value:\t%d\r\n" % (
                                name, val)

                        if '<I' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('<I',
                                                rx[bytes_pos:bytes_pos + 4])[0]
                            response_string += "  %s decode value:\t%d\r\n" % (
                                name, val)

                        if '<H' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('<H',
                                                rx[bytes_pos:bytes_pos + 2])[0]
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<H_2**15' == a[':response-decode'][idx][':type']:
                            val = struct.unpack(
                                '<H', rx[bytes_pos:bytes_pos + 2])[0] / (2**15)
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<H_2**17' == a[':response-decode'][idx][':type']:
                            val = struct.unpack(
                                '<H', rx[bytes_pos:bytes_pos + 2])[0] / (2**17)
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<H_log10_2**11' == a[':response-decode'][idx][
                                ':type']:
                            val = 10 * math.log10(
                                struct.unpack('<H', rx[bytes_pos:bytes_pos +
                                                       2])[0] / (2**11))
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<h' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('<h',
                                                rx[bytes_pos:bytes_pos + 2])[0]
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<h_64*3' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('<h', rx[bytes_pos:bytes_pos +
                                                         2])[0] / (64 * 3)
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '60b' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('60b', rx[bytes_pos:bytes_pos +
                                                          60])[0]
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if '<Q' == a[':response-decode'][idx][':type']:
                            val = struct.unpack('<Q',
                                                rx[bytes_pos:bytes_pos + 8])[0]
                            response_string += "  %s decode value:\t%s\r\n" % (
                                name, str(val))

                        if 'signed short' == a[':response-decode'][idx][
                                ':type']:
                            if val > (1 <<
                                      (bits_siz - 1)):  # judge minus value
                                val = ((1 << bits_siz) -
                                       val) * -1  #translate to minus
                        if ':fixed_point_notaion' in a[':response-decode'][
                                idx]:
                            if 'true' == a[':response-decode'][idx][
                                    ':fixed_point_notaion']:
                                total_bits = a[':response-decode'][idx][
                                    ':total_bits']
                                fractional_bits = a[':response-decode'][idx][
                                    ':fractional_bits']
                                if 'true' == a[':response-decode'][idx][
                                        ':signed']:  #signed
                                    if val & (1 <<
                                              (total_bits - 1)):  #negative
                                        decode_val = (val - 2**total_bits) / (
                                            2**fractional_bits)
                                    else:  #positve
                                        decode_val = val / (2**fractional_bits)
                                else:  #unsigned
                                    decode_val = val / (2**fractional_bits)
                                #self.__output.AppendText("  %s decode value:\t%f\n" % (name, decode_val))
                                response_string += "  %s decode value:\t%f\r\n" % (
                                    name, decode_val)

                        if ':eval' in a[':response-decode'][idx]:
                            try:
                                val = eval(a[':response-decode'][idx]
                                           [':eval'].format(val))
                                formatstr = "  %s:\t" + a[':response-decode'][
                                    idx][':display_holder'] + "\r\n"
                                kv_str = (formatstr % (name, val))
                                #self.__output.AppendText(formatstr % (name, val))
                                response_string += kv_str
                            except ValueError:
                                #self.__output.AppendText("  %s:\t%d\r\n" % (name, val))
                                kv_str = ("  %s:\t%d\r\n" % (name, val))
                                response_string += kv_str
                        else:
                            #self.__output.AppendText("  %s:\t%d\r\n" % (name, val))
                            kv_str = ("  %s:\t%d\r\n" % (name, val))
                            response_string += kv_str
                            if ':cal' in a[':response-decode'][idx]:
                                if denominator == 0:
                                    Ber = numerator
                                else:
                                    Ber = numerator / denominator
                                s = "%E" % Ber  #translate to scientific notation
                                #self.__output.AppendText("  %s:\t%s\r\n" % ('BER', s))
                                kv_str = ("  %s:\t%s\r\n" % ('BER', s))
                                response_string += kv_str
                                numerator = 0
                                denominator = 0

                        if ':field_decode' in a[':response-decode'][idx]:
                            if a[':response-decode'][idx][':field_decode']:
                                # #begin, end = self.GetFieldDefinition(row)
                                # begin = 0
                                # end = 8

                                val = val >> begin
                                val &= 2**(end - begin + 1) - 1
                                #self.__output.AppendText("  Field Value:\t[%d, %d] 0x%03x\r\n" % (begin, end, val))
                                kv_str = (
                                    "  Field Value:\t[%d, %d] 0x%03x\r\n" %
                                    (begin, end, val))
                                response_string += kv_str
                                pass
                        idx += 1
                else:
                    pass

            #break

    #print(response_string)
    return response_string


# ------------------------------------------------------------------------------------
def set_btn_ber():
    dsp = Canopus(b)
    return str(dsp.ber())


def btn_PRBS_ber(p1):
    dsp = Canopus(b)
    return str(dsp.PRBS_ber(int(p1)))


def btn_PreFECber(p1):
    dsp = Canopus(b)
    return str(dsp.PreFECber(int(p1)))


def btn_GetHostUnframedTestPatternCheckerStatistics(p1):
    dsp = Canopus(b)
    return str(dsp.get_hostunframedtestpatterncheckerstatistics(int(p1)))


def get_line_ingress_status():
    dsp = Canopus(b)
    return str(dsp.get_line_ingress_status())


def SetPcsTestPatternGeneratorConfig():
    dsp = Canopus(b)
    return str(dsp.SetPcsTestPatternGeneratorConfig(4, 1, 1, 1))


def SetPcsTestPatternCheckerConfig():
    dsp = Canopus(b)
    return str(dsp.SetPcsTestPatternCheckerConfig(4, 2, 1, 1))


def SetCoreCfecTestPatternGeneratorConfig():
    dsp = Canopus(b)
    return str(dsp.SetCoreCfecTestPatternGeneratorConfig(6, 1))


def SetCoreCfecTestPatternCheckerConfig():
    dsp = Canopus(b)
    return str(dsp.SetCoreCfecTestPatternCheckerConfig(6, 1))


def get_PcsTestPatternCheckerStatistics():
    dsp = Canopus(b)
    return str(dsp.get_PcsTestPatternCheckerStatistics(4, 2))


def get_CoreCfecTestPatternCheckerCounters():
    dsp = Canopus(b)
    return str(dsp.get_CoreCfecTestPatternCheckerCounters())


def get_FawErrorStatistics():
    dsp = Canopus(b)
    return str(dsp.get_FawErrorStatistics())


def RunDiagnosticUnitCapture(p1):
    dsp = Canopus(b)
    return str(dsp.RunDiagnosticUnitCapture(int(p1)))


def get_diagnostic_unit_capture_data():
    dsp = Canopus(b)
    return str(dsp.get_diagnostic_unit_capture_data())


def GetLineOpticalChannelMonitorsItem(p1):
    dsp = Canopus(b)
    return str(dsp.get_GetLineOpticalChannelMonitorsItem(int(p1)))


def get_transceiver_mode():
    dsp = Canopus(b)
    return str(dsp.get_transceiver_mode())


def get_ism_status():
    dsp = Canopus(b)
    return str(dsp.get_ism_status())


def get_DiagnosticUnitCaptureData():
    dsp = Canopus(b)
    return str(dsp.get_DiagnosticUnitCaptureData())


def get_GetTemperature(p1, p2, p3, p4):
    dsp = Canopus(b)
    return str(dsp.get_GetTemperature(int(p1), int(p2), int(p3), int(p4)))


def GetTemperature(p1, p2, p3, p4):
    dsp = Canopus(b)
    return str(dsp.GetTemperature(int(p1), int(p2), int(p3), int(p4)))


def get_ReadLinePowerSupply(p1):
    dsp = Canopus(b)
    return str(dsp.get_ReadLinePowerSupply(int(p1)))


def SetLineIngressSkew(p1, p2):
    dsp = Canopus(b)
    return str(dsp.SetLineIngressSkew(int(p1), int(p2)))


def GetLineIngressSkew(p1):
    dsp = Canopus(b)
    print("GetLineIngressSkew ...")
    return str(dsp.get_line_ingress_skew(int(p1)))


def SetLineEgressHighSrPreEmphasis(p1, p2, p3):
    dsp = Canopus(b)
    begin = [0] * 22
    mid = [int(i) for i in str(p2).split(',')]
    mid1 = []
    for n in mid:
        if n < 0:
            mid1.append(n & 0xff)
        else:
            mid1.append(n)
    end = [0] * 23

    coefficients = begin + mid1 + end
    print(coefficients)
    return str(
        dsp.SetLineEgressHighSrPreEmphasis(int(p1), coefficients, int(p3)))


def GetLineEgressHighSrPreEmphasis(p1):
    dsp = Canopus(b)
    print("GetLineEgressHighSrPreEmphasis ...")
    return str(dsp.get_line_egress_high_sr_preemphasis(int(p1)))


def SetLineEgressLaneMute(p1, p2):
    dsp = Canopus(b)
    print("SetLineEgressLaneMute ...")
    return str(dsp.SetLineEgressLaneMute(int(p1), int(p2)))


def GetLineEgressLaneMute(p1):
    dsp = Canopus(b)
    print("GetLineEgressLaneMute ...")
    return str(dsp.GetLineEgressLaneMute(int(p1)))


def SetLineIngressAgcConfig(p1, p2, p3, p4, p5, p6):
    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    print("SetLineIngressAgcConfig ...")
    return str(ca.SetLineIngressAgcConfig(int(p1), int(p2), int(p3), int(p4), int(p5), int(p6)))


def GetLineIngressAgcConfig(p1):
    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    print("GetLineIngressAgcConfig ...")
    return str(ca.GetLineIngressAgcConfig(int(p1)))


def GetLineOpticalChannelMonitorsAll():
    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    print("GetLineOpticalChannelMonitorsAll ...")
    return str(ca.GetLineOpticalChannelMonitorsAll())


def CheckHostPowerSupply():
    dsp = Canopus(b)
    ca = CanopusApi(dsp)
    print("CheckHostPowerSupply ...")
    return str(ca.CheckHostPowerSupply())



