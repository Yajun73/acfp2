import sys
sys.path.append("..")
from time import sleep

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api_old import CanopusApi

def register_bit_write(dsp, addrs, bit_end, bit_init, data):
    val = dsp.ReadRegister(addrs)['value']
    mask = ((0xffffffff>>(31-bit_end)) & ~(0xffffffff>>(31-bit_init+1)))
    val = ((data << bit_init) & mask) | (val & (~mask))
    dsp.WriteRegister(addrs, val)

def register_bit_read(dsp, addrs, bit_end, bit_init):
    val = dsp.ReadRegister(addrs)['value']
    mask = ((0xffffffff>>(31-bit_end)) & ~(0xffffffff>>(31-bit_init+1)))
    return (val & mask) >> bit_init

def lrx_dump_status(dsp, timeout=10.0):
    _ADC_MEM = [2172653840,  2172653816, 2172653820, 2172653688, 2172653740, 2172653744, 2172653748, 2172654096, 2172654072, 2172654076, 2172653944, 2172653996, 2172654000, 2172654004, 2172654392,
    2172654368, 2172654372, 2172654240, 2172654292, 2172654296, 2172654300, 2172654648, 2172654624, 2172654628, 2172654496, 2172654548, 2172654552, 2172654556]

    _qadr = 2172653684
    # Request
    register_bit_write(dsp, addrs=_qadr, bit_end=31, bit_init=4, data=(0x4<<24)); #_qadr.write(pipe); 
    sleep(timeout)
    # print ('Reading from adr=' + str(register_bit_read(dsp, addrs=_qadr, bit_end=31, bit_init=4)>>24))

    # Mem read
    _nMEM = 28 # total of 28 regs
    _mem = [-1]*_nMEM
    for i in range(len(_ADC_MEM)):
        _mem[i] = dsp.ReadRegister(_ADC_MEM[i])['value']

    # Query
    creg = [2172653940, 2172654236, 2172654492]
    register_bit_write(dsp, addrs=creg[1], bit_end=31, bit_init=4, data=200200192 + 0x012); 
    register_bit_write(dsp, addrs=creg[0], bit_end=31, bit_init=4, data=233495534);           
    sleep(timeout)
    _mem.append(register_bit_read(dsp, addrs=creg[2], bit_end=31, bit_init=4)); 

    register_bit_write(dsp, addrs=creg[1], bit_end=31, bit_init=4, data=200200192 + 0x011); 
    register_bit_write(dsp, addrs=creg[0], bit_end=31, bit_init=4, data=233495534);            
    sleep(timeout)
    _mem.append(register_bit_read(dsp, addrs=creg[2], bit_end=31, bit_init=4)); 

    register_bit_write(dsp, addrs=creg[1], bit_end=31, bit_init=4, data=200200192 + 0x019); 
    register_bit_write(dsp, addrs=creg[0], bit_end=31, bit_init=4, data=233495534);            
    sleep(timeout)
    _mem.append(register_bit_read(dsp, addrs=creg[1], bit_end=31, bit_init=4)); 
    _mem.append(register_bit_read(dsp, addrs=creg[2], bit_end=31, bit_init=4)); 

    return _mem

if __name__ == '__main__':
    b = Broker()
    b.port = 'COM9'
    dsp = CanopusApi(Canopus(b))
    dump = lrx_dump_status(dsp, timeout=10.0)
    print(dump)