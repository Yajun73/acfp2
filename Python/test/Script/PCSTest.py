
import sys
import time
import ctypes

from broker import Broker
from Upgrade import Upgrade

b = Broker()

def FramerUseCheck(FramerList):
    FramerUseList = []
    FramerUseVal = b.mdio_read(0x9003)
    for framer in range(4):
        FramerUseFlag = (FramerUseVal>>(4 * framer)) & 0xF
        if  FramerUseFlag == 3 or FramerUseFlag == 4 or FramerUseFlag == 5:
            FramerUseList.append(1)
        elif FramerUseFlag == 0:
            FramerUseList.append(0)
        elif FramerUseFlag == 6:
            FramerUseList.append(6)
        else:            
            FramerUseList.append(-1)
            print('Framer {} not support PCS Test'.format(framer))

    return FramerUseList 


def PCS_Configure(FramerUseList,GeneratorDirection,CheckDirectionList,PCSType,Enable):    
    FramerPCSConfigVal = 0
    position = 0
    for framer in range(4):
        if FramerUseList[framer] == 1:
            FramerPCSConfigVal = FramerPCSConfigVal + (1 << (8 + position))
        elif FramerUseList[framer] == 6:
            FramerPCSConfigVal = 1 << 12
        position = position + 1

    GeneratorDirectionConfigVal = 0
    if GeneratorDirection == 2:
        GeneratorDirectionConfigVal = 1 << 5
        print('GeneratorDirection is egress')
    elif GeneratorDirection == 1:
        GeneratorDirectionConfigVal = 1 << 4
        print('GeneratorDirection is ingress')

    CheckerDirectionConfigVal = 0
    for Direction in range(2):
        if CheckDirectionList[Direction] == 2:
            print('CheckerDirection is egress')
            CheckerDirectionConfigVal = CheckerDirectionConfigVal | 1 << 7
        elif CheckDirectionList[Direction] == 1:
            print('CheckerDirection is ingress')
            CheckerDirectionConfigVal = CheckerDirectionConfigVal | 1 << 6
            
        
    FramerPCSConfigVal = FramerPCSConfigVal | PCSType | Enable<<14 | CheckerDirectionConfigVal | GeneratorDirectionConfigVal 
##    print(FramerPCSConfigVal)
    b.mdio_write(0x9602,FramerPCSConfigVal)
    time.sleep(5)
    

def PCS_CheckStatistics(FramerUseList, CheckDirectionList):
    for CheckDirection in CheckDirectionList:
        if CheckDirection == 1:
            BitCountRegStart = 0x9630
            ErrCountRegStart = 0x9634
            print('Ingress Checker Statistics:')
        elif CheckDirection == 2:
            BitCountRegStart = 0x9638
            ErrCountRegStart = 0x963C
            print('Egress Checker Statistics:')

        Position = 0
        FramerNameList = ['A','B','C','D']
        for Framer in FramerUseList:
            if Framer == 1:
                BitCount = 0
                ErrCount = 0
                for i in range(4):
                    BitCount = BitCount + (b.mdio_read(BitCountRegStart + i + Position * 16) << (16 * (3 -i)))
                    ErrCount = ErrCount + (b.mdio_read(ErrCountRegStart + i + Position * 16) << (16 * (3 -i)))
                print('Framer:{}\t BitCount:{}\t ErrCount:{}'.format(FramerNameList[Position],BitCount,ErrCount))
            
            Position = Position + 1

##Signal type must be ethernet      

FramerList = [1,1,1,1]
GeneratorDirection = 1
CheckDirectionList = [1,2]
PCSType = 1                    ##LOCAL_FAULT
Enable = 1
    
FramerUseList = FramerUseCheck(FramerList)
PCS_Configure(FramerUseList,GeneratorDirection,CheckDirectionList,PCSType,Enable)

TimeStart = time.time()
TestTime = 60
while(time.time()-TimeStart < TestTime):
    if (b.mdio_read(0xb023)>>2) & 1:   ##Performance Monitor Interval Complete Latch
        PCS_CheckStatistics(FramerUseList, CheckDirectionList)

