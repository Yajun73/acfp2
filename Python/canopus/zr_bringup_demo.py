####################################################
#          Copyright (c) 2019 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################

import time
import sys, os
import numpy as np
from matplotlib.pyplot import  *
from canopus.evk.leopard.leopard_board import Leopard_Evk
#from canopus.evk.cheetah.cheetah_board import Cheetah_Evk
from canopus.evk.poseidon.poseidon_board import Poseidon_Evk
from api.canopus_enum import *
from canopus.chip.shortcuts import Shortcuts
import canopus.chip.startups.electrical_startup as startup
from common.test_utils import set_fw_release_path
from virtual_lib.test_bench import test_bench
from utils_canopus import *
#tb = test_bench(1)

for dvt_lib in ['CANOPUS_USR_DV/DVT/cau',
                'CANOPUS_USR_DV/DVT/pll',
                'CANOPUS_USR_DV/DVT/ltx',
                'CANOPUS_USR_DV/DVT/lrx',
                'CANOPUS_USR_DV/usr/hxu']:
    if not dvt_lib in sys.path:
        sys.path.append(os.environ['WORKAREA'] + dvt_lib)
from u_canopus import *

print 'Running...'
oevk = Poseidon_Evk('localhost:7001', 'bench18', 'lab')
#evk = Cheetah_Evk('localhost:7001')
evk = Leopard_Evk('localhost:7001', 'bench18', 'lab')
### replace evk.startup() by
evk = power_cycle_evk(evk)

global chip
chip = evk.chips[0]
s=Shortcuts(chip)
set_fw_release_path(r'C:\lab\canopus_dv_A\CANOPUS_CHIP_DV\trunk\canopus\fw\bin')

chip.init_ahbl()
chip.load_and_boot_fw(fw_image_path=r"C:\lab\canopus_dv_A\CANOPUS_CHIP_DV\trunk\canopus\fw\bin\flash_image_normal.bin")
chip.api.SetHostBallMap( [0, 1, 2, 3], [0, 1, 2, 3])

stm_args = {'path'                    : Path.BOTH,
            'line_fec'                : Line_Fec.ZR,
            'pilot_symbol_separation' : 0,
            'line_shaping'            : 0,
            'line_modulation'         : Line_Modulation.LM_QAM16,
            'bcd_mode'                : 0,
            'ltx_osr'                 : Osr_Line.ONE,
            'lrx_osr'                 : Osr_Line.SIX_OVER_FIVE,
            'reference_clock'         : 0,
            'signal_type'             : [6,6,6,6],
            'line_mapping'            : [Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE],
            'host_modulation'         : Host_Modulation.HM_PAM4}

chip.api.SetTransceiverMode(**stm_args)
set_chip_zr(chip, test_scenario='line_framed_prbs')
print '--------STM is done'

#######################  tx skew
tx_skew = [0, -0.64, 0.05, -1.02]
for ii in range(4):
    skew = int(round(tx_skew[ii] * 512)) + 1024
    dSkew = skew % 512
    nSkew = skew / 512
    #print skew, nSkew, dSkew
    #chip.api.SetLineEgressLowSrLaneSkew(ii, 0, skew)
    
tx_skew = [0, -0.61, 0.5, -0.62]
for ii in range(4):
    if ii > 0:
        skew = int(round(tx_skew[ii] * 512))
        print ii, skew
        chip.api.SetLineEgressLowSrLaneSkew(ii, skew, 0)
# chip.api.SetLineEgressLowSrLaneSkew(1, 0, int(round(-0.74 * 512)) + 1024)
###################### pre-emp
coefs = [int(-3) & 0x1ff, int(-4) & 0x1ff, int(-12) & 0x1ff, int(1 * 100) & 0x1ff, int(-12) & 0x1ff,
                 int(-4) & 0x1ff, int(-3) & 0x1ff]
chip.api.SetLineEgressLowSrFilterCoefficients(0, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(1, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(2, coefs)
chip.api.SetLineEgressLowSrFilterCoefficients(3, coefs)
##################### tx amp
tx_amp = [0.78, 0.87, 0.90, 0.83] #[1.0,1.0,1.0,1.0]
tx_amp = [xx * 1.0 for xx in tx_amp]
for ii in range(4):
    x = int(round((1 - tx_amp[ii]) * ((1<<16) - 1)))
    chip.api.SetLineEgressLowSrLaneAttenuation(ii, x)
gain_icr = 1.6
oevk.power_adjust.VG1_DRVR.set_value(gain_icr)
oevk.power_adjust.VG2_DRVR.set_value(gain_icr)
oevk.power_adjust.VG3_DRVR.set_value(gain_icr)
oevk.power_adjust.VG4_DRVR.set_value(gain_icr)
#################### RX skew
chip.api.SetLineIngressSkew(0, 2)
chip.api.SetLineIngressSkew(1, 5)

time.sleep(5)
if 1:
    oevk.set_icr_agc(oa = [1.08, 1.01, 0.97, 1.06])
    
    
time.sleep(30)
chip.support.sm_ingress.get_sm_data()