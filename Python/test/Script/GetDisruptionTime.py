
import sys
import time
import ctypes

from broker import Broker
from Upgrade import Upgrade

b = Broker()


def GetDisruptionTime():
    b.mdio_write(0x9611,1)
    time.sleep(5)
    DisruptionTime = b.mdio_read(0x9699)<<16 | b.mdio_read(0x969A)
    print('DisruptionTime:%dus'%(DisruptionTime))
    
##GetDisruptionTime()
