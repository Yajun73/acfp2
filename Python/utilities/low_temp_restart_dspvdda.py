import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import time

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.dpin import DPin
from chameleon.ddm import DDM

def btn_set_cfpwroff(broker, cfpwroff_set_p1):
    broker.open()
    tx1 = ("*CFPWROFF "+ "-s " + str(cfpwroff_set_p1) + "\r\n").encode()
    broker.write(tx1)
    time.sleep(0.1)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(broker.read(broker.inWaiting()))
        if str(broker.read(broker.inWaiting())) == 'b\'\'':
            break

    broker.close()
    return "OK" 

broker = Broker()
broker.port = 'COM10'
dsp=Canopus(broker)
ddm=DDM(broker)
psen = DPin(broker, 'PS_EN')
en5vtx = DPin(broker, 'EN_5V_TX')
rstn = DPin(broker, 'DSP_RST_N')
        
log_file = open("Chameleon-DSP-Voltage-auto_startup-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
log_file.write("Time, vdd18, vdd, vddm, vdda, vdda12,"\
"rx_vdda_0, rx_vdda_1, rx_vdda_2, rx_vdda_3, rx_vdda_4, rx_vdda_5,"\
"rx_vssa_0, rx_vssa_1, rx_vssa_2, rx_vssa_3, rx_vssa_4, rx_vssa_5, rx_vssa_6, rx_vssa_7, rx_vssa_8, rx_vssa_9,"\
"tx_vdda_h, tx_vddd_h, tx_vdda_v, tx_vddd_v,"\
"temperature_id_0, temperature_id_1, temperature_id_2, temperature_id_3\n")
         
for i in range(1, 3): #51
    psen.state = 1
    en5vtx.state = 1
    dsp.power(1)
    rstn.state = 0
    rstn.state = 1
    print('bringup_host_spi...')
    dsp.bringup_host_spi()
    dsp._vdda.avg_aval(20)
    dsp.load_firmware()
    
    dsp.SetHostBallMap(0x03020100, 0x03020100)
    dsp.SetTransceiverMode(0,1,20,0,4,17000,1,1,0,0x00000202,0x00000404,0)
    
    print(dsp.read_firmware_information())
    
    print ("Test times: ", i)
    print ("Test start time: ", time.strftime("%Y%m%d%H%M%S"))
	
    print("Step3: get 200 times dsp power value without configuraion:")
    for cycle in range (1, 101, 1): #101
        print(cycle)
        
        print ("Step1: get temperature from dsp monitor ")        
        TemDict= dsp.get_GetTemperature(2,8,10,11)
		# time.sleep(1)
  
        print ("Step2: get voltage from dsp monitor")
        VolDict= dsp.get_ReadLinePowerSupply(0)
        log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                    time.strftime("%Y%m%d%H%M%S"),
                    dsp._vdd18.avg_aval(20),
                    dsp._vdd.avg_aval(20),
                    dsp._vddm.avg_aval(20),
                    dsp._vdda.avg_aval(20),
                    dsp._vdda12.avg_aval(20),
                    VolDict['rx_vdda'][0]/65536,
                    VolDict['rx_vdda'][1]/65536,
                    VolDict['rx_vdda'][2]/65535,
                    VolDict['rx_vdda'][3]/65535,
                    VolDict['rx_vdda'][4]/65535,
                    VolDict['rx_vdda'][5]/65535,
                    VolDict['rx_vssa'][0]/65535,
                    VolDict['rx_vssa'][1]/65535,
                    VolDict['rx_vssa'][2]/65535,
                    VolDict['rx_vssa'][3]/65535,
                    VolDict['rx_vssa'][4]/65535,
                    VolDict['rx_vssa'][5]/65535,
                    VolDict['rx_vssa'][6]/65535,
                    VolDict['rx_vssa'][7]/65535,
                    VolDict['rx_vssa'][8]/65535,
                    VolDict['rx_vssa'][9]/65535,
                    VolDict['tx_vdda_h']/65535,
                    VolDict['tx_vddd_h']/65535,
                    VolDict['tx_vdda_v']/65535,
                    VolDict['tx_vddd_v']/65535,
                    TemDict['temperature_id_0']/4,
                    TemDict['temperature_id_1']/4,
                    TemDict['temperature_id_2']/4,
                    TemDict['temperature_id_3']/4))						
    psen.state = 0
    en5vtx.state = 0
    dsp.power(0)
    print ("Begin to module power cycle and do next!")
    btn_set_cfpwroff(broker, 1)
    time.sleep(5)    
    btn_set_cfpwroff(broker, 0)
    #check_module_ready(broker)
 
