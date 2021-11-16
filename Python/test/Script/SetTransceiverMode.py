
import sys
import time

from broker import Broker
from Upgrade import Upgrade

b = Broker()
upgrade = Upgrade(b)

################################################################################################
#
#         0      Host lane0,1        ->      FramerA    
#         1      Host lane2,3        ->
#         2      Host lane4,5        ->
#         3      Host lane6,7        ->
#
#         0      Host lane0,1        ->      FramerB    
#         1      Host lane2,3        ->
#         2      Host lane4,5        ->
#         3      Host lane6,7        ->
#
#         0      Host lane0,1        ->      FramerC    
#         1      Host lane2,3        ->
#         2      Host lane4,5        ->
#         3      Host lane6,7        ->
#
#         0      Host lane0,1        ->      FramerD    
#         1      Host lane2,3        ->
#         2      Host lane4,5        ->
#         3      Host lane6,7        ->
#           
#
################################################################################################
def BallMap(Hrx_Map, Htx_Map):    
    if b.mdio_read(0xb016) == 2:
        [FramerD_Map,FramerC_Map,FramerB_Map,FramerA_Map] = Hrx_Map
        b.mdio_write(0x9002, FramerD_Map<<14 | FramerC_Map<<12 | FramerB_Map<<10 | FramerA_Map<<8)
        [FramerD_Map,FramerC_Map,FramerB_Map,FramerA_Map] = Htx_Map
        b.mdio_write(0x9002, FramerD_Map<<6 | FramerC_Map<<4 | FramerB_Map<<2 | FramerA_Map<<8)        
    

def HostModulation(Mode):
    HostModulationIndex = 0
    if Mode == 'NRZ':
        HostModulationIndex = 1
    elif Mode == 'PAM4':
        HostModulationIndex = 0
    else:
        HostModulationIndex = -1

    return HostModulationIndex


################################################################################################
#HostModulationIndex: 0 for PAM4, 1 for NRZ
#LineMode: '200G_QPSK', '200G_16QAMps', '400G_16QAM', '400G_16QAMps', '400ZR'
#SignalType: [FramerD_Type, FramerC_Type, FramerB_Type, FramerA_Type]
#           unused:                 0
#           OTL:                    1
#           FlexO:                  2
#           100GE_NO_FEC:           3
#           100GE_FEC_528_514:      4
#           100GE_FEC_544_514:      5
#           400GE:                  6
#           
#
################################################################################################


def SetTransceiverMode(LineMode, HostModulationIndex, SignalType, CdRange):
    if b.mdio_read(0xb016) == 2:        
        if LineMode == '200G_QPSK':
            if HostModulationIndex == 1:
                RegVal = 0x1500
            else:
                RegVal = 0x500
            MaxCdLimit = 40000
                
        elif LineMode == '200G_16QAMps':
            if HostModulationIndex == 1:
                RegVal = 0x1501
            else:
                RegVal = 0x501
            MaxCdLimit = 40000

        elif LineMode == '400G_16QAM':
            RegVal = 0x0502
            MaxCdLimit = 40000

        elif LineMode == '400G_16QAMps':
            RegVal = 0x0203
            MaxCdLimit = 36000

        elif LineMode == '400ZR':
            RegVal = 0x0205
            MaxCdLimit = 50000

        b.mdio_write(0x900b, RegVal)
        b.mdio_write(0x9003, SignalType[0]<<12 | SignalType[1]<<8 | SignalType[2]<<4 | SignalType[3])

        if CdRange > MaxCdLimit:
            print('CD set is out of range, please make sure smaller than %d'%(MaxCdLimit))
            CdRange = MaxCdLimit
        
        b.mdio_write(0x9005, int(CdRange/10))
        

BallMap([3,2,1,0],[3,2,1,0])

## 200G QPSK NRZ 2x100GE FEC(544,514); framerA,C used; cd 20000ps/nm        
HostModulationIndex = HostModulation('NRZ')
SetTransceiverMode('200G_QPSK', HostModulationIndex, [0,5,0,5], 20000)

## 400G 16QAMps PAM4 4x100GE FEC(544,514); framerA,B,C,D used; cd 20000ps/nm        
HostModulationIndex = HostModulation('PAM4')
SetTransceiverMode('400G_16QAMps', HostModulationIndex, [5,5,5,5], 20000)








