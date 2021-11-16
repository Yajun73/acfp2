
import sys
import time

from broker import Broker
from Upgrade import Upgrade

b = Broker()
upgrade = Upgrade(b)


def GetFreqMaxChan(GridTHz):
    FreqStart = (b.mdio_read(0x818A)<<8) + b.mdio_read(0x818B) + \
                ((b.mdio_read(0x818C)<<8) + b.mdio_read(0x818D))/20000
    FreqEnd = (b.mdio_read(0x818E)<<8) + b.mdio_read(0x818F) + \
                ((b.mdio_read(0x8190)<<8) + b.mdio_read(0x8191))/20000
    MaxChan = int((FreqEnd - FreqStart)/GridTHz) + 1
    return [FreqStart,MaxChan]


def SetModuleFreq(FreqTHz):
    WaveReg = b.mdio_read(0xb400)
    GridReg = WaveReg&0xA000
    ChanNow = WaveReg&0x3FF
    
    if GridReg == (0<<13):
        GridTHz = 0.1
    elif GridReg == (1<<13):
        GridTHz = 0.05
    elif GridReg == (2<<13):
        GridTHz = 0.033
    elif GridReg == (3<<13):
        GridTHz = 0.025
    elif GridReg == (4<<13):
        GridTHz = 0.0125
    elif GridReg == (5<<13):
        GridTHz = 0.00625

    [FreqStart,MaxChan] = GetFreqMaxChan(GridTHz)
        
    FreqNow = round(FreqStart + (ChanNow - 1) * GridTHz,5)
    if FreqNow == FreqTHz:
        Sta = 1
        print('Freq Set %f Ready!'%(FreqTHz))
    else:        
        ChanSet = round((FreqTHz - FreqStart)/GridTHz,1) + 1            
        if ChanSet%1 == 0:
            ChanSet = int(ChanSet)
        else:
            ChanSet = int(ChanSet)
        WaveReg = GridReg + ChanSet
        b.mdio_write(0xb400,WaveReg)
        while not b.mdio_write_is_ready():
            continue
        print('Freq Set %f Success!'%(FreqTHz))

    
SetModuleFreq(193)







