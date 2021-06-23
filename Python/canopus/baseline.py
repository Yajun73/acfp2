####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################

from canopus.evk.leopard.leopard_board import Leopard_Evk
import canopus.chip.startups.modes.QPSK_200G_4_I_66_PAM4 as startup
from time import sleep
from api.canopus_enum import *

evk = Leopard_Evk("localhost:7001",1)
print 'Running...'
evk.startup()
chip = evk.chips[0]

chip.load_and_boot_fw('')

startup.run(chip=chip)

''''
 Checking ISM status
'''
time_out = 0
while (chip.api.ReadRegister(chip.api.ReadRegister(0x800002d0)['value']| 0x10000000)['value'] != 0xFF and (time_out<100)):
    print 'Waiting for Line Ingress SM'
    sleep(1)
    time_out +=1
    if time_out >=100:
        print "Time out reached"



'''
Enable Line framed prbs generator and checker.
'''
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternGeneratorConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__EGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.DISABLE, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)
chip.api.SetOtuClientTestPatternCheckerConfig(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS , Framer_Gen_Check_Signal_Type.FRAMER_PRBS_31, Enable.ENABLE)

'''
Reading checkers post-fec errors

'''
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_A, Direction.DIRECTION__INGRESS)
chip.api.GetOtuTestPatternCheckerStatistics(Framer_Channel.FRAMER_CH_C, Direction.DIRECTION__INGRESS)


'''
Turn on Host Far Loopback

'''
chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_A, True)
chip.api.SetLoopbackMode(Lpbk_Mode.LPBK_HOST_FAR, Framer_Channel.FRAMER_CH_C, True)

'''
Faw error statistics
'''
chip.api.GetFawErrorStatistics()
