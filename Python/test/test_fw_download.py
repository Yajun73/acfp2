import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct


from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC
from chameleon.fwdownload import Fwdownload

PORTAL = 'COM33'

if __name__ == '__main__':
    count = 10
    b = Broker()
    b.port = PORTAL
    fw = Fwdownload(b)

    while count:
        count -= 1
        state = fw.start()
        if state:
            print('start success.')
        else:
            print('start fail at numbet %d' % count)
            break
        state1 = fw.download()
        if state1:
            print('download success')
        else:
            print('download fail at number %d' % count)
            break
        state2 = fw.complete()   
        if state2:
            print('verify success')
        else:
            print('verify fail at number %d' % count)
            break     
        # state2 = fw.run()
        # if state2:
        #     print('run success')
        # else:
        #     print('run fail at number %d' % count)
        #     break 
        # state2 = fw.commit()
        # if state2:
        #     print('commit success')
        # else:
        #     print('commit fail at number %d' % count)
        #     break
    


