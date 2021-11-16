
import sys
import time
import ctypes

from broker import Broker
from Upgrade import Upgrade

b = Broker()


def GetHostRxStatus(lane):
    b.mdio_write(0x960a, 1 << 8)  ##RelinkHostRx 
    time.sleep(5)
    b.mdio_write(0x960a, 1 << 9 | lane)
    time.sleep(5)

    LaneStatus = b.mdio_read(0x968F)
    print('SignalDetectStatus: %d\t HostRxCDRLocked:%d'%(LaneStatus>>8,LaneStatus&0xFF))

    csTune = b.mdio_read(0x9690)
    rsTune = b.mdio_read(0x9691)
    vgaGain1 = b.mdio_read(0x9692)
    vgaGain2 = b.mdio_read(0x9693)
    termAtt = b.mdio_read(0x9694)

    print('csTune:%d\t rsTune:%d\t VgaGain1:%d\t VgaGain2:%d\t Att:%d'%(csTune,rsTune,vgaGain1,vgaGain2,termAtt))

    PulseResponse_Pre1 = b.mdio_read(0x9695) << 16 | b.mdio_read(0x9696)
    PulseResponse_Pre1 = ctypes.c_int32(PulseResponse_Pre1).value

    PulseResponse_Post1 = b.mdio_read(0x9697) << 16 | b.mdio_read(0x9698)
    PulseResponse_Post1 = ctypes.c_int32(PulseResponse_Post1).value

    print('Pre: %d\t Post:%d'%(PulseResponse_Pre1,PulseResponse_Post1))

for lane in range(8):
    GetHostRxStatus(lane)
