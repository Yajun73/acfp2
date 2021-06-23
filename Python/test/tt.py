import sys
sys.path.append('..')
import time

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.pid import PID

if __name__ == '__main__':
    b = Broker()
    b.port = 'COM10'
    tt_ac = Ain(b, 'MPD_AC_ADC')
    tt_dc = Ain(b, 'MPD_DC_ADC')
    tt_vga = Aout(b, 'TRACE_R')

    tt = PID()
    tt.p = 10.0
    tt.target = 10.0

    stable = False
    stable_cnt = 0

    epoch = time.time()

    while True:
        emi = tt_ac.aval / tt_dc.aval * 100
        if abs(emi - tt.target) < 0.1:
            stable_cnt += 1
            if stable_cnt > 5:
                stable = True
        else:
            stable = False
            stable_cnt  = 0

        if stable:
            print('stablizarion takes {}s.'.format(time.time() - epoch))
            break

        print('emi = {}'.format(emi))
        tt.update(emi)
        print('PID output = {}'.format(tt.output))
        output = int(tt_vga.dval + tt.output)
        print('VGA setting = {}'.format(output))
        tt_vga.dval = output

        time.sleep(0.1)




    