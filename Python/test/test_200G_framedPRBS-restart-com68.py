import sys
sys.path.append('..')

import unittest
import random
import secrets
import time
import struct
from enum import Enum, auto

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.ddm import DDM
from chameleon.ltc import LTC

from chameleon.common import dumpHex




from chameleon.itla import ITLA

from chameleon.canopus_api_old import CanopusApi
#from pyinst import Model81635A

# random.seed(time.time()
class TempEnv(Enum):
    EMPTY = auto()
    LT = auto()
    RT = auto()
    HT = auto()

def init_dsp(dsp):
    dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
    # b.mdio_write_bit(0xd801,13,1)
    b.enter_vendor_password()
    b.mdio_write_bit(0xd801,10,1)
    # b.mdio_write_bit(0x9000,0,2)
    # ca.ControlTask(26,0,[0]*4)
    # ca.ControlTask(27,0,[0]*4)
    # ca.ControlTask(28,0,[0]*4)
    # ca.ControlTask(31,0,[0]*4)
    # dsp.SetHostIngressFilterCoefficients(2,[-50,380,15],1000,2000)
    # dsp.SetHostIngressFilterCoefficients(3,[-50,380,15],1000,2000)
    # dsp.SetHostIngressFilterCoefficients(4,[-60,380,15],1000,2000)
    # dsp.SetHostIngressFilterCoefficients(5,[-60,380,15],1000,2000)
    
    # ca.SetLineIngressAgcConfig(0,24,256,511,0,1)
    # ca.SetLineIngressAgcConfig(1,24,256,511,0,1)
    # ca.SetLineIngressAgcConfig(2,24,256,511,0,1)
    # ca.SetLineIngressAgcConfig(3,24,256,511,0,1)

    # dsp.RelinkHostEgress(2)
    # dsp.RelinkHostEgress(3)
    # dsp.RelinkHostEgress(4)
    # dsp.RelinkHostEgress(5)
    # bar(60)
    # ca.ControlTask(32,2,[0]*4)
    # # time.sleep(90)
    # bar(90)
    # ca.ControlTask(21,2,[0]*4)
    #dsp.set_temp_read_enable(False)    # temp background calibration
    #dsp.ResetTransceiver(2)              # reset egress
    #ca.ControlTask(32,2,[0]*4)
    
# progress bar for sleep 
# t: seconds
def bar(t):
    bar_len = 51
    for i in range(bar_len):
        print('\r Progess: {} {}'.format("#"*i, str(round(i/(bar_len-1) *100, 2)) +"%" ), end='')
        time.sleep(t/(bar_len-1))        
    print("\r\n")

def get_cfpwr_func(b):
    # self.open()
    # try:
    #     tx1 = ("*CFPPWR -g \r\n").encode()
    #     self.write(tx1)            
    #     time.sleep(0.01)
    #     buffer_string = ''
    #     while True:
    #         buffer_string = buffer_string + str(self.read(self.inWaiting()))
    #         if str(self.read(self.inWaiting())) == 'b\'\'':
    #             break

    #     s1 = str(buffer_string)
    #     # print(s1)
    #     # b'>received\r\n$0000;<*CFPPWR -g >19.5855\r\n>'
    #     s2 = s1.split("$0000;")[1].split('>')[1].split('\\')[0]
    #     buffer_string = s2
    #     # return str(round(float(buffer_string), 2)) + ' W'
    #     self.reset_output_buffer()

    #     return round(float(buffer_string), 2)
    # except:
    #     return '---'

    b.open()
    tx1 = ("*CFPPWR -g \r\n").encode()
    b.write(tx1)
    time.sleep(0.01)
    b.readline()
    rx = b.readline()
    b.close()
    # b'$0000;<*CFPPWR -g >17.6049\r\n'
    # print(str(rx))
    if '$0000' not in str(rx):
        return '---'
    else:
        return str(rx).split('>')[1].split('\\')[0]

# set module power off:1/on:0
def set_cfpwroff(b, val ):
    b.open()
    tx1 = ("*CFPWROFF "+ "-s " + str(val) + "\r\n").encode()
    b.write(tx1)
    b.close()
    return "ok"

def wait_for_ready(b, time_limit=480):
    start = time.time()
    local = time.localtime()
    end = start + time_limit
    print('Wait for Ready, Start at: %s, time limit: %d seconds' % (time.strftime('%H:%M:%S', local), time_limit))
    while time.time() <= end:
        time.sleep(1)
        if b.mdio_read(0xB016) == 0x20:
            break
    else:
        raise TimeoutError('Module not ready in %d seconds.' % time_limit)

if __name__ == '__main__':
    try:
        b = Broker()
        b.port = 'COM3'
        b.baudrate = 2000000
        # b.open()
        ltc = LTC(b)
        dsp = Canopus(b)
        ddm = DDM(b)
        itla = ITLA(b)
        ca=CanopusApi(dsp)
        #opm = Model81635A('GPIB0::10::INSTR', 2, 2)
        #opm.set_power_unit(0)
        
        print("Current port :{}".format(b.port))
        # try:
        # init_dsp(dsp)
        # print("init dsp done.")

        # 
        case_temp_list = []
        #
        module_restart_ts = 0

        log_name_time = 0
        log_name = ""
        while log_name == "":
            log_name = input("please enter log file name: ")
            # time.sleep(1)
            # log_name_time = log_name_time + 1
            
            # if log_name_time > 30:
            #     log_name = 'chameleon-BER-log'
            #     break
        init_dsp(dsp)
        print("init dsp done.")

        # log_file = open("chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        log_file = open( ('./logs/' + log_name + "-{}.csv").format(time.strftime("%Y%m%d%H%M%S")), 'w')

        #log_file.write('Time, BITs, ERRORs,BER, host_bit_count, host_err_count, host_post_err, Postbitcount, post err_count, resync_count, accum_fas_bit_count, accum_fast_err_count, faw_ber\n')
        # log_file.write('Time, temperature, cfpwr, itla temperature, txpower, rxpower, Vddc, tx_vdda_h, tx_vdda_v, dsptemp1, dsptemp2, dsptemp3, dsptemp4, LRX-pre-fec-ber, LRX-post-fec-cwc, A_HRX_PRE-FEC, A_egress_accum_bit_count, A_egress_accum_corrected_error_count, A_egress_accum_uncorrected_codeword_count, A_egress_accum_prbs_bit_count, A_egress_accum_prbs_error_count, A_ingress_accum_bit_count, A_ingress_accum_corrected_error_count, A_ingress_accum_uncorrected_codeword_count, A_ingress_accum_prbs_bit_count, A_ingress_accum_prbs_error_count,')
        log_file.write('Time, temperature, cfpwr, itla temperature, txpower, rxpower, Vddc, tx_vdda_h, tx_vdda_v, LRX-pre-fec-ber, LRX-post-fec-cwc, A_HRX_PRE-FEC, A_egress_accum_bit_count, A_egress_accum_corrected_error_count, A_egress_accum_uncorrected_codeword_count, A_egress_accum_prbs_bit_count, A_egress_accum_prbs_error_count, A_ingress_accum_bit_count, A_ingress_accum_corrected_error_count, A_ingress_accum_uncorrected_codeword_count, A_ingress_accum_prbs_bit_count, A_ingress_accum_prbs_error_count,')
        
        log_file.write(      'C_HRX_PRE-BER, C_egress_accum_bit_count, C_egress_accum_corrected_error_count, C_egress_accum_uncorrected_codeword_count, C_egress_accum_prbs_bit_count, C_egress_accum_prbs_error_count, C_ingress_accum_bit_count, C_ingress_accum_corrected_error_count, C_ingress_accum_uncorrected_codeword_count, C_ingress_accum_prbs_bit_count, C_ingress_accum_prbs_error_count,')
        # log_file.write(      '0x80804158, 0x80804958, 0x8080c158, 0x8080c958, 0x80814158, 0x80814958, 0x8081c158, 0x8081c958, 0x848005b4, 0x848005b4, 0x858005b4, 0x858005b4, 0x848005ac, 0x848005b0, 0x858005ac, 0x858005b0,')
        # log_file.write(      '0x8080c15c, 0x8080c95c, 0x8081415c, 0x8081495c,')
        #log_file.write(      'dsp.GetIngressOverallStatus(),dsp.GetEgressOverallStatus(),dsp.GetFramerIngressOverallStatus(0),dsp.GetFramerIngressOverallStatus(2),dsp.GetFramerEgressOverallStatus(0),dsp.GetFramerEgressOverallStatus(2),')
        #log_file.write(      'GetHostRxStatus(2),GetHostRxStatus(3),GetHostRxStatus(4),GetHostRxStatus(5),')
        #log_file.write(      'GetHostPulseResponse(2),GetHostPulseResponse(3),GetHostPulseResponse(4),GetHostPulseResponse(5)\n')

        #b.mdio_write(0xd801,0x400)
        #ca.ControlTask(20,0,[0]*4)
        #b.mdio_write(0x906a,0)
        i = 0
        dsp.TriggerMonitors()
        # time.sleep(5)
        bar(5)
        dsp.TriggerMonitors()
        t1 = time.time()
        
        t_flag = TempEnv.EMPTY
        HT_TH = 67
        LT_TH = 0
        TH_ACCURACY = 20
        for i in range(100000):

            # print("-"*60)
            # itla = ITLA(b)
            # print("Power: {} W".format(get_cfpwr_func(b))) 
            # print("Laser Temperature: {} ".format(itla.temperature)) 
            # print("-"*60)

            # if temperature raises above 65 or goes down below 2, reset.

            old_flag = t_flag
            c_temp = ddm.case_temp
            if LT_TH+TH_ACCURACY <= c_temp <= HT_TH-TH_ACCURACY:
                t_flag = TempEnv.RT
            elif c_temp < LT_TH:
                t_flag = TempEnv.LT
            elif c_temp > HT_TH:
                t_flag = TempEnv.HT
            if old_flag == TempEnv.RT and t_flag in (TempEnv.HT, ):
            #if old_flag == TempEnv.RT and t_flag in (TempEnv.LT, TempEnv.HT):reset at LT and HT
                print('Reset Module at {flag}: {value}'.format(flag=t_flag.name, value=c_temp))

                # b.pin_set('MRST',0)
                # # time.sleep(900)
                # bar(900)
                # b.pin_set('MRST',1)

                #1:off, 0:on
                print("Module power off.")
                set_cfpwroff(b,1)
                bar(5)
                print("Module power on ...")
                set_cfpwroff(b,0)
                print("Waiting for ready ...")
                #bar(300)
                time.sleep(2)

                try:
                    Tup = ddm.case_temp
                except:
                    Tup = '---'
                bar(300)
                wait_for_ready(b, time_limit=900)  # seconds
                print("Module is ready.")
                
                #b.mdio_write(0xd801,0x400)

                time.sleep(1)
                init_dsp(dsp)
                bar(120)  
                time.sleep(1)
                # ca.ControlTask(26,0,[0]*4)
                # ca.ControlTask(27,0,[0]*4)
                # ca.ControlTask(28,0,[0]*4)
                # ca.ControlTask(31,0,[0]*4)
                #ca.ControlTask(20,0,[0]*4)
                #time.sleep(90)
                #ca.ControlTask(21,2,[0]*4)         #pause LRX
                #bar(60)
                log_file.write('module has been reset'+ ',' + str(Tup) + ','*35 + '\n')
            else:
                print('No need to restart module: %.2f' % c_temp)

            ###############################################################################
            module_restart_flag = True
            Tup = ddm.case_temp
            case_temp_list.append(Tup)

            if len(case_temp_list) < 30:
                print('*No need to restart module, count < 30')
            else:
                for case_temp_list_item in case_temp_list[ len(case_temp_list)-30: ]:
                    if case_temp_list_item >= 17 and case_temp_list_item <= 20:
                        module_restart_flag = module_restart_flag & True
                    else:
                        module_restart_flag = module_restart_flag & False

                if module_restart_flag:
                    if module_restart_ts == 0 or (time.time() - module_restart_ts) >= 30*60:
                        # b.pin_set('MRST',0)
                        # bar(900)
                        # b.pin_set('MRST',1)

                        #1:off, 0:on
                        print("Module power off.")
                        set_cfpwroff(b,1)
                        bar(900)
                        print("Module power on ...")
                        set_cfpwroff(b,0)
                        print("Waiting for ready ...")
                        time.sleep(2)
                        #bar(300)

                        try:
                            Tup = ddm.case_temp
                        except:
                            Tup = '---'
                        bar(300)
                        wait_for_ready(b, time_limit=900)  # seconds
                        print("Module is ready.")
                        #bar(120)
                        time.sleep(1)
                        init_dsp(dsp)
                        bar(120)
                        time.sleep(1)
                        # ca.ControlTask(26,0,[0]*4)
                        # ca.ControlTask(27,0,[0]*4)
                        # ca.ControlTask(28,0,[0]*4)
                        # ca.ControlTask(31,0,[0]*4)
                        #ca.ControlTask(20,0,[0]*4)
                        # time.sleep(90)
                        #b.mdio_write(0xd801,0x400)
                        log_file.write('*module has been reset'+ ',' + str(Tup) + ','*35 + '\n')
                        module_restart_ts = time.time()
                    else:
                        print('*Wait ~30 mins for restart module ...')
                else:
                    print('*No need to restart module: %.2f' % c_temp)
            ###############################################################################

            # while i < (60*60//10):
            #     dsp.TriggerMonitors()
            #     i+=1
            #     time.sleep(1)
            #     dsp.TriggerMonitors()
            dsp.TriggerMonitors()
            time.sleep(1)
            dsp.TriggerMonitors()

            cha_egr = dsp.get_error_correction_statistics(0, 2)
            chc_egr = dsp.get_error_correction_statistics(2, 2)
            cha_ingr = dsp.get_error_correction_statistics(0, 1)
            chc_ingr = dsp.get_error_correction_statistics(2, 1)
            cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
            chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
            cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,1)
            chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)
            
            #dsp.SetLoopbackMode(7,0,1)
            #dsp.SetLoopbackMode(7,2,1)

            # VolDict= dsp.get_ReadLinePowerSupply(0)
            VolDict= ca.ReadLinePowerSupply(0)

            post_fec_cwc = (cha_ingr['accum_uncorrected_codeword_count'] +
                    chc_ingr['accum_uncorrected_codeword_count'])
            try:
                pre_fec_ber = (cha_ingr['accum_corrected_error_count'] + 
                    chc_ingr['accum_corrected_error_count']) / (cha_ingr['accum_bit_count'] + 
                    chc_ingr['accum_bit_count'])
                A_HRX_PRE = cha_egr['accum_corrected_error_count']/cha_egr['accum_bit_count']
                C_HRX_PRE = chc_egr['accum_corrected_error_count']/chc_egr['accum_bit_count']
            except ZeroDivisionError:
                pre_fec_ber = '---'
                A_HRX_PRE = '---'
                C_HRX_PRE = '---'
                print("ZeroDivisionError!!! Skip ...")


            # try:
            #     GetHostRxStatus2 = str(ca.GetHostRxStatus(2)).replace(",", ";")
            #     GetHostRxStatus3 = str(ca.GetHostRxStatus(3)).replace(",", ";")
            #     GetHostRxStatus4 = str(ca.GetHostRxStatus(4)).replace(",", ";")
            #     GetHostRxStatus5 = str(ca.GetHostRxStatus(5)).replace(",", ";")
            #     GetHostPulseResponse2 = str(ca.GetHostPulseResponse(2)).replace(",", ";")
            #     GetHostPulseResponse3 = str(ca.GetHostPulseResponse(3)).replace(",", ";")
            #     GetHostPulseResponse4 = str(ca.GetHostPulseResponse(4)).replace(",", ";")
            #     GetHostPulseResponse5 = str(ca.GetHostPulseResponse(5)).replace(",", ";")
            # except:
            #     GetHostRxStatus2 = '---'
            #     GetHostRxStatus3 = '---'
            #     GetHostRxStatus4 = '---'
            #     GetHostRxStatus5 = '---'
            #     GetHostPulseResponse2 = '---'
            #     GetHostPulseResponse3 = '---'
            #     GetHostPulseResponse4 = '---'
            #     GetHostPulseResponse5 = '---'


            get_cfpwr = get_cfpwr_func(b)

            log_file.write(','.join([str(i) for i in [
                time.strftime("%Y-%m-%d %H:%M:%S"),
                ddm.case_temp,
                #opm.get_dbm_value(),
                get_cfpwr,
                itla.temperature,
                ddm.tx_power,
                ddm.rx_power,
                dsp._vdd.aval,
                VolDict['tx_vdda_h']/65535,
                VolDict['tx_vdda_v']/65535,
                #*[i/4 for i in dsp.get_GetTemperature(2,8,10,11).values()],
                pre_fec_ber,
                post_fec_cwc, 
                A_HRX_PRE,                       
                cha_egr['accum_bit_count'],
                cha_egr['accum_corrected_error_count'],                  
                cha_egr['accum_uncorrected_codeword_count'],
                cha_egr_prbs['accum_prbs_bit_count'],
                cha_egr_prbs['accum_prbs_error_count'],            
                cha_ingr['accum_bit_count'],
                cha_ingr['accum_corrected_error_count'],
                cha_ingr['accum_uncorrected_codeword_count'],
                cha_ingr_prbs['accum_prbs_bit_count'],
                cha_ingr_prbs['accum_prbs_error_count'],
                C_HRX_PRE,
                chc_egr['accum_bit_count'],
                chc_egr['accum_corrected_error_count'],            
                chc_egr['accum_uncorrected_codeword_count'],
                chc_egr_prbs['accum_prbs_bit_count'],
                chc_egr_prbs['accum_prbs_error_count'],            
                chc_ingr['accum_bit_count'],
                chc_ingr['accum_corrected_error_count'],
                chc_ingr['accum_uncorrected_codeword_count'],
                chc_ingr_prbs['accum_prbs_bit_count'],
                chc_ingr_prbs['accum_prbs_error_count'],
                # the following is inphi register .....
                dsp.rr(0x80804158),
                dsp.rr(0x80804958),
                dsp.rr(0x8080c158),
                dsp.rr(0x8080c958),
                dsp.rr(0x80814158),
                dsp.rr(0x80814958),
                dsp.rr(0x8081c158),
                dsp.rr(0x8081c958),
                dsp.rr(0x848005b4),
                dsp.rr(0x848005b4),
                dsp.rr(0x858005b4),
                dsp.rr(0x858005b4),
                dsp.rr(0x848005ac),
                dsp.rr(0x848005b0),
                dsp.rr(0x858005ac),
                dsp.rr(0x858005b0),
                dsp.rr(0x8080c15c),
                dsp.rr(0x8080c95c),
                dsp.rr(0x8081415c),
                dsp.rr(0x8081495c)
                # str(dumpHex1('', dsp.GetIngressOverallStatus())),
                # str(dumpHex1('', dsp.GetEgressOverallStatus())),
                # str(dumpHex1('', dsp.GetFramerIngressOverallStatus(0))),
                # str(dumpHex1('', dsp.GetFramerIngressOverallStatus(2))),
                # str(dumpHex1('', dsp.GetFramerEgressOverallStatus(0))),
                # str(dumpHex1('', dsp.GetFramerEgressOverallStatus(2))),
                #------------------------------------------------------
                # GetHostRxStatus2,
                # GetHostRxStatus3,
                # GetHostRxStatus4,
                # GetHostRxStatus5,
                # GetHostPulseResponse2,
                # GetHostPulseResponse3,
                # GetHostPulseResponse4,
                # GetHostPulseResponse5
            ]])+'\n')


            # dsp.GetIngressOverallStatus():\t{}
            # dsp.GetEgressOverallStatus():\t{}
            # dsp.GetFramerIngressOverallStatus(0):\t{}
            # dsp.GetFramerIngressOverallStatus(2):\t{}
            # dsp.GetFramerEgressOverallStatus(0):\t{}
            # dsp.GetFramerEgressOverallStatus(2):\t{}
            print('''
            time:\t{}

            case_temp:\t{},
            Power:\t{}
            cLaser Temperature:\t{}
            cha_egr['accum_bit_count']:\t{}
            cha_egr['accum_corrected_error_count']:\t{}
            chc_egr['accum_bit_count']:\t{}
            chc_egr['accum_corrected_error_count']:\t{}
            cha_egr['accum_uncorrected_codeword_count']:\t{}
            chc_egr['accum_uncorrected_codeword_count']:\t{}
            cha_ingr['accum_bit_count']:\t{}
            cha_ingr['accum_corrected_error_count']:\t{}
            chc_ingr['accum_bit_count']:\t{}
            chc_ingr['accum_corrected_error_count']:\t{}
            cha_ingr['accum_uncorrected_codeword_count']:\t{}
            chc_ingr['accum_uncorrected_codeword_count']:\t{}
            cha_egr_prbs['accum_prbs_bit_count']:\t{}
            cha_egr_prbs['accum_prbs_error_count']:\t{}
            chc_egr_prbs['accum_prbs_bit_count']:\t{}
            chc_egr_prbs['accum_prbs_error_count']:\t{}
            cha_ingr_prbs['accum_prbs_bit_count']:\t{}
            cha_ingr_prbs['accum_prbs_error_count']:\t{}
            chc_ingr_prbs['accum_prbs_bit_count']:\t{}
            chc_ingr_prbs['accum_prbs_error_count']:\t{}
                '''.format(
                time.strftime("%Y%m%d%H%M%S"),

                ddm.case_temp,
                get_cfpwr,
                itla.temperature,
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

            log_file.flush()
            # print(i)
            
            if ddm.case_temp > 80:
                b.pin_set('LPW', 1)
                break
            # flag = 
            # if ddm.case_temp > 64 or ddm.case_temp < 0:
            #     b.pin_set('MRST',0)
            #     sleep.time(1)
            #     b.pin_set('MRST',1)
            #     time.sleep(180)
            #     print("mdio_read....")
            #     while True:
            #         print(b.mdio_read(0xB016))
            #         if b.mdio_read(0xB016) == 0x32:
            #             log_file.write('module has been reset\n')
            #             continue
            #         else:
            #             time.sleep(3)

            
            # if count % 100 == 0:
            #     b.close()

            print("count: {} \tcost: {} s".format(i, time.time() -t1))
            print('------------------------------------------------------------------------------')
        b.close()
        # except Exception as e:
        #     b.close()
        #     print('-------------------Exception-----------------------')
        #     print(e)
    except (KeyboardInterrupt):
        print("KeyboardInterrupt, exit. Bye!")

