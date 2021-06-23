import sys
sys.path.append('..')

import unittest
import random
import secrets
import time
import struct

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.canopus import Canopus



# random.seed(time.time()

if __name__ == '__main__':
    b = Broker()
    b.port = 'COM19'
    dsp = Canopus(b)
    dsp.SetPcsTestPatternGeneratorConfig(4,1,1,1)  #rx generator
    dsp.SetPcsTestPatternCheckerConfig(4,2,1,1)     #tx checker

    dsp.SetCoreCfecTestPatternGeneratorConfig(6,1)  # tx generator
    dsp.SetCoreCfecTestPatternCheckerConfig(6,1)     # rx checker
    
    # dsp.SetPcsTestPatternGeneratorConfig(4,1,1,0) 
    # dsp.SetPcsTestPatternCheckerConfig(4,2,1,0)
    # dsp.SetCoreCfecTestPatternGeneratorConfig(6,0)
    # dsp.SetCoreCfecTestPatternCheckerConfig(6,0)

    log_file = open("chameleon-BER-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    #log_file.write('Time, BITs, ERRORs,BER, host_bit_count, host_err_count, host_post_err, Postbitcount, post err_count, resync_count, accum_fas_bit_count, accum_fast_err_count, faw_ber\n')

    i = 0
    while True:
        dsp.TriggerMonitors()
        rsp = dsp.get_PcsTestPatternCheckerStatistics(4,2)
        lineside = dsp.get_CoreCfecTestPatternCheckerCounters() 
        FAW= dsp.get_FawErrorStatistics()
        # log_file.write('{}, {},{},{},{},{},{},{},{},{},{},{},{}\n'.format(time.strftime("%Y%m%d%H%M%S"),
        # rsp['accum_bit_count'],
        # rsp['accum_error_count'],
        # #rsp['ber'],
        # lineside['bit_count'],
        # lineside['error_count'],
        # lineside['resync_count'],        
        # FAW['accum_fas_bit_count'],
        # FAW['accum_fas_error_count'],
        # FAW['faw_ber']
        # ))
        # print('i %d.\n' % i)
        #print(i)
        print(i, lineside['bit_count'], lineside['error_count'], lineside['resync_count'], FAW['accum_fas_bit_count'], FAW['accum_fas_error_count'], FAW['accum_fas_error_count'] / FAW['accum_fas_bit_count'] )
        i += 1
        time.sleep(1)
    