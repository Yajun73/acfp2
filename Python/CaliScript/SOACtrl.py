import sys
sys.path.append('..')

import time
import openpyxl
import os

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.flash import Flash
from chameleon.cdm import DriverSPI
from chameleon.ddm import DDM
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.apc import APC
from chameleon.itla import ITLA


b = Broker()
##Port = input("inpurt port:")
Port = '42'
b.port = 'COM' + Port

dsp = Canopus(b)
ca = CanopusApi(dsp)
flash = Flash(b)
abc = ABC(b)
ddm = DDM(b)
apc = APC(b)

def TxVOASweep():
    apc.service = 0
    VOADAC = Aout(b, 'TX_VOA_DAC')
    for i in range(71):
        VOASet = i * 0.1
        VOADAC.aval = VOASet
        time.sleep(1)
        Power = ddm.tx_power
        print(round(VOASet,3),round(Power,3),sep = '\t')

    apc.service = 1

def VOA_ATT(VOAVOL):
    TX_VOA_VOL_List = [0, 1, 1.5, 2, 3, 4, 7]
    TX_VOA_ATT_List = [0, 0.23, 0.82, 2.08, 7.5, 16.83, 51.07]

    if VOAVOL == TX_VOA_VOL_List[6]:
        FitIndex = 6
    else:        
        for i in range(6):
            if TX_VOA_VOL_List[i] <= VOAVOL < TX_VOA_VOL_List[i + 1]:
                FitIndex = i
                
    k = (TX_VOA_ATT_List[FitIndex + 1] - TX_VOA_ATT_List[FitIndex]) / \
        (TX_VOA_VOL_List[FitIndex + 1] - TX_VOA_VOL_List[FitIndex])
    VOA_Att = k * (VOAVOL - TX_VOA_VOL_List[FitIndex]) + TX_VOA_ATT_List[FitIndex]

    return VOA_Att
        

def ConfigTab(Mode, FreqTHz):
    
    if Mode == 'QPSK':
        SOA_default = 150
    elif Mode == '200G_16QAMps':
        SOA_default = 325
    elif Mode == '400G_16QAM':
        SOA_default = 275
    elif Mode == '400G_16QAMps':
        SOA_default = 325
    elif Mode == '400G_ZR':
        SOA_default = 325

        
    SOA_Coeff_A2 = 4.3648
    SOA_Coeff_A1 = -1685.7
    SOA_Coeff_A0 = SOA_default + SOA_Coeff_A1**2/(4 * SOA_Coeff_A2)

    SOA_Freq = SOA_Coeff_A2 * FreqTHz**2 + SOA_Coeff_A1 * FreqTHz + SOA_Coeff_A0
    
    return SOA_Freq

def SOA_Loop(Mode, TxPowerTar):
    SOADAC = Aout(b, 'SOA_DAC')
    VOADAC = Aout(b, 'TX_VOA_DAC')
    
    b.mdio_write(0xb410, TxPowerTar * 100)
    FreqTHz = b.mdio_read(0xb450) + b.mdio_read(0xb460) /20000
    SOA_Init = ConfigTab(Mode, FreqTHz)/1000
    
    SOADAC.aval = SOA_Init
    
    while(1):
        TimePoint = time.time()
        VOAVol = VOADAC.aval
        VOA_ATT = VOA_ATT(VOAVol)
        if 0.2 <= VOA_ATT <= 0.6:  ## 0.4±0.2
            SOAAdjust_Flag = 0
        elif VOA_ATT < 0.2:
            SOAAdjust_Flag = 1
        else:
            SOAAdjust_Flag = -1

        # SOADAC.aval = SOA_Init + SOAAdjust_Flag *


Mode = '400G_ZR'
##SOA_Loop(Mode, -2)



        
