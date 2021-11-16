
import sys
import time
import ctypes

from broker import Broker
from Upgrade import Upgrade

b = Broker()

def HostLaneFilter(lane,RW,Coeff):
    RxLaneList = [1,0,2,3,5,4,6,7]
    if RW == 0: #read
        b.mdio_write(0x9610, (1<<8 | lane))
        time.sleep(2)
        Coeff = []
        for i in range(3):
            Coeff.append(ctypes.c_int16(b.mdio_read(0x960b + i)).value)

        print(Coeff)
        print(b.mdio_read_uint64(0x909e,1))

    elif RW == 1: #write
        for i in range(3):
            b.mdio_write(0x960b + i, Coeff[i])
        time.sleep(1)
        b.mdio_write(0x9610, (0<<8 | lane))
        time.sleep(5)


def TestForRead(lane):          ###Read lane Filter
    HostLaneFilter(lane,0,[])

def TestForWrite(lane):     ###Set Lane Filter, can changed the HostFilterCoeffs
    HostFilterCoeffs = [[50, 300, 50],
                        [-50, 400, 15],
                        [-50, 400, 15],
                        [-40, 400, 15],
                        [-40, 400, 15],
                        [-50, 400, 15],
                        [-40, 400, 35],
                        [-65, 400, 45]]
    HostLaneFilter(lane,1,HostFilterCoeffs[lane])

lane = 0
TestForWrite(lane)
TestForRead(lane)




