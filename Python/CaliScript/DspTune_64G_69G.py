import sys
sys.path.append('..')

from chameleon.canopus import Canopus
from chameleon.broker import Broker

# To improve optical performance in 64G or 69G mode
# To improve optical performance in 64G or 69G mode
class DSPTUNE:
    def __init__(self,b):
        self.dsp = Canopus(b)
        
    def write_bit_field(self, address=0,mask=0xFFFFFFFF,value=0):
        dsp = self.dsp
        read = dsp.read_register(address)
        print(hex(read))
        read &= ~mask
        read |= value & mask
        # print(hex(read))
        # dsp.WriteRegister(address,read)

    def enable_ml_api(self,parm0, parm1, parm3):
        self.write_bit_field(0x8b00013c,3 << 0, (parm1<<1)|parm0)
        self.write_bit_field(0x8b000144,0b1111111,parm3)
        self.write_bit_field(0x8b000140,0b1111111,parm3)

    # BPS
    def enable_bps_api(self,parm0, parm1):
        '''
        default = 0, 121
        improv0 = 0, 125
        '''
        self.write_bit_field(0x8b000130,1,parm0)
        self.write_bit_field(0x8b000138,0b1111111, parm1)
        self.write_bit_field(0x8b000134,0b1111111, parm1)

    # Cycle Slip Corrector
    def enable_csc_api(self,parm0, parm1, parm2):
        '''
        default = 1, 17, 160
        imprv0 = 0, 8, 40
        '''
        tmp0 = 0
        tmp1 = 0

        if ((parm1% 2) != 0):
            tmp1      = -1 ;
            tmp0 = int(parm2/ (2 * 4));
        else:
            tmp1      = 0
            tmp0 = 0

        self.write_bit_field(0x8f000048,1<<14,parm0<<14)
        self.write_bit_field(0x8f00002C,1<<14, parm0<<14)
        self.write_bit_field(0x8f000048,0b11111, parm1)
        self.write_bit_field(0x8f000048,0b1111111111 <<21, tmp1<<21)
        self.write_bit_field(0x8f00004c,0b11111,tmp0)
        self.write_bit_field(0x8f00002C,0b11111, parm1)
        self.write_bit_field(0x8f00002C,0b1111111111 <<21, tmp1<<21)
        self.write_bit_field(0x8f000030,0b11111, tmp0)

    # Interpolator Timing Recovery
    def set_itr_api(self,parm0, parm1, parm2):
        '''
        default = [1, 80, 2, 4, 2], [1, 32, 128], 1
        imprv0 =  [1, 80, 2, 1, 2], [1, 32, 128], 1
        '''
        cp = parm0
        tn = parm1
        self.write_bit_field(0x8a00005c,1<<24,cp[0]<<24)
        self.write_bit_field(0x8a000058,0b11111111, cp[1])
        self.write_bit_field(0x8a000058,0b11<<8, cp[2]<<8)
        self.write_bit_field(0x8a00005c,0b111<<25, cp[3]<<25)
        self.write_bit_field(0x8a00005c,0b111<<28, cp[4]<<28)
        self.write_bit_field(0x8a000060,0b11111111<<17,tn[0]<<17)
        self.write_bit_field(0x8a000064,0b11111111, tn[1])
        self.write_bit_field(0x8a000064,0b1111111111<<8, tn[2]<<8)
        self.write_bit_field(0x8a000084,1<<26, parm2<<26)

    # FFE
    def set_ffe_api(self,parm0, parm1, parm2, parm3, parm4, parm5, parm6):
        '''
        default = 0, 3, 3, 5, 1, [1,0], 1.2
        imrpv0  = 0, 4, 4, 7, 0, [1,0], 0.8
        09.11:  = 0, 4, 4, 7, 0, [1,3], 0.8
        '''
        bg, hg, lg = parm1, parm2, parm3
        bg = bg << 9 | bg << 6 | bg << 3 | bg << 0
        hg = hg << 9 | hg << 6 | hg << 3 | hg << 0
        lg = lg << 9 | lg << 6 | lg << 3 | lg << 0
        self.write_bit_field(0x8980008c,0b11111111111111111111, parm0)
        self.write_bit_field(0x89800078,0xFFFFFF, hg<<12|bg)
        self.write_bit_field(0x8980007c,0b111111111111, lg)
        self.write_bit_field(0x89800080,1<<23, parm4<<23)
        self.write_bit_field(0x8980007c,1<<14, parm5[0]<<14)
        self.write_bit_field(0x8980007c,3<<15, parm5[1]<<14)
        self.write_bit_field(0x89800080,0b111111111111, parm6)

    # FCR
    def set_fcr_api(self,parm0, parm1, parm2):
        '''
        default = 1, 20, [13,14] # ref13: 1,19, [13,14]
        imprv0  = 7, 21, [15,15]
        09.11   = 5, 21, [15,15]
        '''
        self.write_bit_field(0x8a8002fc,3<<23, parm0<<23)
        self.write_bit_field(0x8a8002fc,0b11111<<25, parm1<<25)
        self.write_bit_field(0x88800178,0b1111<<26,  parm2[0]<<26)
        self.write_bit_field(0x8880017c,0b1111<<14, parm2[1]<<14)

    # FCR (filter constant)
    def set_fcr2_api(self,parm0):
        '''
        default = 45
        imprv0  = 53
        '''
        self.write_bit_field(0x8a8002fc,0b11111111<<11, parm0<<11)


# Example
def run():
    b = Broker()
    Port = input("inpurt port:")
    b.port = 'COM' + Port
    DspTune = DSPTUNE(b)

    DspTune.enable_bps_api( 0, 125)
    DspTune.enable_ml_api( 0, 0, 125)
    DspTune.set_ffe_api(0x20, 3, 3, 5, 1, [1, 3], 205)
    DspTune.set_fcr_api( 1, 20, [13, 14])
    DspTune.set_itr_api( [1, 80, 2, 1, 2], [1, 32, 128], 1)
    DspTune.set_fcr2_api(53)
    DspTune.enable_csc_api(0,17,160)


run()





