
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
        if  FramerUseFlag == 1 or FramerUseFlag == 2:
            FramerUseList.append(1)
        elif FramerUseFlag == 0:
            FramerUseList.append(0)
        else:            
            FramerUseList.append(-1)
            print('Framer {} not support PRBS Test'.format(framer))
    return FramerUseList 


def PRBS_Configure(FramerUseList,GeneratorDirection,CheckDirectionList,PRBSType,Enable):    
    FramerPRBSConfigVal = 0
    position = 0
    for framer in range(4):
        if FramerUseList[framer] == 1:
            FramerPRBSConfigVal = FramerPRBSConfigVal + (1 << 8 + position)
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
            
        
    FramerPRBSConfigVal = FramerPRBSConfigVal | PRBSType | Enable<<14 | CheckerDirectionConfigVal | GeneratorDirectionConfigVal 
##    print(FramerPRBSConfigVal)
    b.mdio_write(0x9601,FramerPRBSConfigVal)
    time.sleep(5)
    

def PRBS_CheckStatistics(FramerUseList, CheckDirectionList):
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



##signal type must be OTL or FlexO  


FramerList = [1,1,1,1]
GeneratorDirection = 1              ##1 ： ingress 0: egress
CheckDirectionList = [1,2]
PRBSType = 7                    ##PRBS_31
Enable = 1
    
FramerUseList = FramerUseCheck(FramerList)
PRBS_Configure(FramerUseList,GeneratorDirection,CheckDirectionList,PRBSType,Enable)

TimeStart = time.time()
TestTime = 60
while(time.time()-TimeStart < TestTime):
    if (b.mdio_read(0xb023)>>2) & 1:   ##Performance Monitor Interval Complete Latch
        PRBS_CheckStatistics(FramerUseList, CheckDirectionList)

