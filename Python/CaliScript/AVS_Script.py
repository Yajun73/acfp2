import sys
sys.path.append('..')

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.flash import Flash
from chameleon.imc import IMC
from chameleon.crc32 import CRC32
from chameleon.version import Version
from chameleon.apc import APC
from chameleon.abc import ABC
from chameleon.itla import ITLA
from chameleon.configuration import Configuration
from chameleon.configurationOld import ConfigurationOld
from chameleon.cdm import CDM
from chameleon.canopus import Canopus
from chameleon.ltc import LTC
from chameleon.log import Log
from chameleon.config import Config
from chameleon.ddm import DDM
# from chameleon.upgrade import Upgrade
from chameleon.canopus_api import CanopusApi
import ctypes
import csv
import time

Mode = input("Module Test Mode:")
port = input("inpurt port:")
b = Broker()
b.port = 'COM'+port
b.bytesize= 8
b.parity='N'
b.stopbits=1
b.timeout=1

b.mdio_write_set_ready()
flash = Flash(b)
imc = IMC(b)
abc = ABC(b)
apc = APC(b)
itla = ITLA(b)
cfg = Configuration(b)
oldcfg = ConfigurationOld(b)
cdm = CDM(b)
dsp = Canopus(b)
log = Log(b)
ltc = LTC(b)
config = Config(b)
ddm = DDM(b)
# upgrade = Upgrade(b)
ver = Version(b)
ca = CanopusApi(dsp)



vdd_min=550
vdd_max=700
vdd_current=vdd_max
vdd_step=5

###GetSN
SNList = ''
for i in range(16):
    RegVal = b.mdio_read(0x8044 + i)
    if RegVal != 0:
        SNList = SNList + chr(RegVal)
print('Module SN:',SNList)
Date = time.strftime('_%Y-%m-%d',time.localtime(time.time()))

# dsp.SetHostIngressLanePolarity(0x62)
# time.sleep(3)
##dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(1,1,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(3,1,7,0,1)
##dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(1,1,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(3,1,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(1,2,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(3,2,7,1)
dsp.TriggerMonitors()
b.disable_polling(1)
b.disable_pm(1)
b.mdio_write_bit(0x9016,11,1)

for i in range(4):
    ca.SetPcsMode(0,3)
##### MAIN LOOP
for j in range(1, 11, 1): #Cycles from 1% to 10% AVS ratios in 1% steps
### INITIALIZE PARAMETERS
    vdd_current=vdd_max # Initial VDD Voltage Setting in mV
    vdd_step=5 # Voltage adjustment step in mV. Regulator dependent.
    avs_ratio = 2*j # 0% to 9% in 1% steps. Note U5.1 format thus the x2 factor
    ### OPEN NEW CSV FILE
    CSV_FILE = "logs/" + SNList + Mode +b.port + Date + '_' + str(j) + ".csv"
    print (CSV_FILE)
    try:
        f = open(CSV_FILE, 'w', newline='')
    except:
        print ('File cannot be opened:', CSV_FILE)
        exit()
    writer = csv.writer(f)
    # Write the header row:
    writer.writerow( ('Length', 'Status', 'INFO', 'AVSSTATUS', 'Flag', 'ROGoalVT1', 'ROGoalVT2', 'ROGoalVT3', 'RODropGoalVT1', 'RODropGoalVT2', 'RODropGoalVT3', 'ROMinCountVT1' , 'ROMinCountVT2', 'ROMinCountVT3', 'VDD', 'PTOTAL', 'Tx Power', 'Rx Power', 'pre-fec-ber', 'post-fec-cwc') ) #Header row
    ### CONVERGE AVS VDD VOLTAGE
    # evk.power_set(vdd=str(vdd_max/1000.0)) # set to max
    ltc.vout_set(0.7)
    for index in range(40):
        AVS_CTRL= ca.ControlAvs(Ctrl=1, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=0, AVSRate=avs_ratio, Prv=0, Reserved=0)
        AVS_CTRL= ca.ControlAvs(Ctrl=0, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=0, AVSRate=avs_ratio, Prv=0, Reserved=0)
        while AVS_CTRL['AVSStatus'] != 2:
            AVS_CTRL= ca.ControlAvs(Ctrl=0, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=0, AVSRate=avs_ratio, Prv=0, Reserved=0)
            #print AVS_CTRL
        if AVS_CTRL['Flag'] == 0: #0
            print (" Steady State:", vdd_current)
            break
        if AVS_CTRL['Flag'] == 1: #1
            print ("Decrease VDD:", vdd_current)
            vdd_current = vdd_current - vdd_step
        if AVS_CTRL['Flag'] == 2: #2
            print ("Increase VDD:", vdd_current)
            vdd_current = vdd_current + vdd_step
        if (vdd_current <= vdd_min) or (vdd_current >= vdd_max): # safety exit
            break
        # evk.power_set(vdd=str(min(vdd_current/1000.0,0.650)))
        ltc.vout_set(float(min(vdd_current/1000.0,0.70)))
    ### RUN AVS ANALYSIS MODE
    # Pdata=evk.get_canopus_power() # Get power data
    # PVDD=Pdata["VDD_Current"]*Pdata['VDD_Voltage']
    # PTOTAL = Pdata['Total_Power']
    voltage =  b.btn_get_cfpv()
    current =  b.btn_get_cfpi()
    PTOTAL =  voltage*current
    for i in range(300):
        print(i)
        AVS_CTRL= ca.ControlAvs(Ctrl=1, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=1, AVSRate=avs_ratio, Prv=0, Reserved=0)
        AVS_CTRL= ca.ControlAvs(Ctrl=0, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=1, AVSRate=avs_ratio, Prv=0, Reserved=0)
    # Wait until AVS Analysis Finished.
        while AVS_CTRL['AVSStatus'] != 2:
            AVS_CTRL=ca.ControlAvs(Ctrl=0, Vstep=vdd_step, CurrentV=vdd_current, AVSAnalysisMode=0, AVSRate=avs_ratio, Prv=0, Reserved=0)
        # Pdata=evk.get_canopus_power() # Get power data
        # PVDD=Pdata["VDD_Current"]*Pdata['VDD_Voltage']
        # PTOTAL = Pdata['Total_Power']
        voltage =  b.btn_get_cfpv()
        current =  b.btn_get_cfpi()
        PTOTAL =  voltage*current
        opval=b.mdio_read(0xb4a0)
        opval= (int(opval)-65535)/100
        ipval=b.mdio_read(0xb4e0)
        ipval= (int(ipval)-65535)/100 
        time.sleep(0.5)
        dsp.TriggerMonitors()
        time.sleep(0.2)
        ls= dsp.ber()
        # print ("######")
        # print (tuple(AVS_CTRL.values()))
        writer.writerow(tuple(AVS_CTRL.values()) + (vdd_current, PTOTAL, opval, ipval, ls["pre-fec-ber"], ls["post-fec-cwc"])) #add results and current VDD to csv file
        f.flush()
    ### CLOSE THE CSV FILE
    f.close()
    ##### MAIN LOOP END
    
##dsp.SetOtuClientTestPatternGeneratorConfig(0,0,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(1,0,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(2,0,7,0,1)
##dsp.SetOtuClientTestPatternGeneratorConfig(3,0,7,0,1)
##dsp.SetOtuClientTestPatternCheckerConfig(0,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(1,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(2,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(3,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(0,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(1,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(2,0,7,1)
##dsp.SetOtuClientTestPatternCheckerConfig(3,0,7,1)    
