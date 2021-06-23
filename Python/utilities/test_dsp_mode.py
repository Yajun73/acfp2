#cd chameleon; python mod.py
import sys
sys.path.append('..')

import time
import struct
import secrets

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.itla import ITLA
from chameleon.cdm import CDM
from chameleon.abc import ABC
from chameleon.canopus import Canopus
from chameleon.flash import Flash

CONFIG_SECTOR = Flash.SECTOR_COUNT - 1
CONFIG_ADDRESS = Flash.SECTOR_SIZE * CONFIG_SECTOR

LINE_FEC_SDFEC_SC = 0
LINE_FEC_SDFEC_DC = 1
LINE_FEC_CFEC = 2
LINE_FEC_STAIRCASE = 3
LINE_FEC_ZR = 4
LINE_FEC_SDFEC_LP_SC = 5
LINE_FEC_SDFEC_LP_DC = 6

LM_QPSK = 4
LM_QAM8 = 6
LM_QAM16 = 8

OSR_LINE_ONE = 0
OSR_LINE_THREE_OVER_TWO = 1
OSR_LINE_SIX_OVER_FIVE = 2

SIGNAL_TYPE_ST_DISABLE = 0
SIGNAL_TYPE_ST_OTL = 1
SIGNAL_TYPE_ST_FLEXO = 2
SIGNAL_TYPE_ST_100GEBA = 3
SIGNAL_TYPE_ST_100GEBJSR = 4
SIGNAL_TYPE_ST_100GEBJLR = 5
SIGNAL_TYPE_ST_400GE = 6

LINE_MAPPING_GMP_NONE = 0
LINE_MAPPING_GMP_4 = 1
LINE_MAPPING_GMP_C = 2
LINE_MAPPING_GMP_4C = 3
LINE_MAPPING_GMP_P = 4
LINE_MAPPING_GMP_4P = 5
LINE_MAPPING_GMP_CP = 6
LINE_MAPPING_GMP_4CP = 7

HOST_MODULATION_HM_PAM4 = 0
HOST_MODULATION_HM_NRZ = 1
 
POLARIZATION_H = 0
POLARIZATION_V = 1

PULSE_SHAPING_FILTER_RAISED_COSINE = 0
PULSE_SHAPING_FILTER_ROOT_RAISED_COSINE = 1

class Mod:
    def __init__(self, b):
        self._b = b
        self.laser = ITLA(b)
        self.cdm = CDM(b)
        self.abc = ABC(b)
        self.canopus = Canopus(b)
        # self.startup()

    def startup(self):
        print('*** Start up CFP2-DCO chameleon module #{} ***'.format(self.id))
        print('=============================================')
        # pre_coefs = [-0.03, 0.03, -0.09, 0.7, -0.09, 0.03, -0.03]
        # coefs = [(int(k*128)) for k in pre_coefs]
        # print(coefs)
        # sys.exit(0)

        # power enable #1
        sys.stdout.write('Enable EN_5V_TX and EN_N4V ... ')
        sys.stdout.flush()
        self.ps_en = DPin(self._b, 'PS_EN')
        self.en5vtx = DPin(self._b, 'EN_5V_TX')
        self.enn5v = DPin(self._b, 'EN_N4V')
        self.UMODTEC_EN = DPin(self._b, 'UMODTEC_EN')
		
        self.ps_en.state = 1
        time.sleep(1)

        self.en5vtx.state = 1
        time.sleep(1)

        self.enn5v.state = 1
        time.sleep(1)

        self.UMODTEC_EN.state = 1
        time.sleep(1)

        # cdm tec enable
        sys.stdout.write('Enable CDM TEC ... ')
        sys.stdout.flush()
        #self.UMODTEC_EN.state = 1
        self.cdm.tec.target = 50.0
        self.cdm.tec.service = 1
        sys.stdout.write('done.\n')
        self.temp = Ain(self._b, 'MOD_THERM_ADC')
        # print('Current CDM TEC temperature: {} degree.'.format(self.temp.aval))
        # abc vga = 0
		
        sys.stdout.write('Set ABC VGA to 1-multiply ... ')
        sys.stdout.flush()
        time.sleep(2)
        self.vga = Aout(self._b, 'ABC_VGA_R')
        self.vga.aval = 3000.0
        sys.stdout.write('done.\n')

        # enable laser
        sys.stdout.write('Enable ITLA ... ')
        sys.stdout.flush()
        self.laser.rst_n = 1
        time.sleep(1)
        self.laser.frequency = 193.60
        self.laser.power = 16.5
        time.sleep(1)
        self.laser.dis_n = 1
        sys.stdout.write('done.\n')

        # power up cdm
        sys.stdout.write('Powering up CDM ... ')
        sys.stdout.flush()
        self.cdm.power = True
        sys.stdout.write('done.\n')

        # power up cdm
        sys.stdout.write('Set CDM EQ-X/Y ... ')
        sys.stdout.flush()
        self.cdm._eqx.aval = 8.0
        self.cdm._eqy.aval = 8.0
        sys.stdout.write('done.\n')

        # enable abc
        sys.stdout.write('Running ABC ... ')
        sys.stdout.flush()
        self.mpd = Ain(self._b, 'MZ_MPD1_DC_ADC')
        self.abc.setting = 1, 600, 0, 1024
        for ph in range(6):
            self.abc.theta_set(ph,355)
            self.abc.pid_set(ph, (1e-5, 0, 0, 0, 1))
            # self.abc.theta_set(ph, 160)
            # if ph in [0, 3]:
            #     self.abc.method_set(ph, 2)
            # else:
            #     self.abc.method_set(ph, 1)
        self.abc.service = 0x3f
        # ticks = 0
        # while True:
        #     ticks += 1
        #     if ticks > 20:
        #         break
        #     else:
        #         print(self.mpd.dval)
        #         time.sleep(3)
        # self.abc.service = 0x0
        # self.abc.setting = 1, 400, 0, 1024
        # for ph in [0, 3]:
        #     self.abc.method_set(ph, 2)
        # self.abc.service = 0x3f
        sys.stdout.write('done.\n')

        # power enable #2
        sys.stdout.write('Enable RX powers (ICR related) ... ')
        sys.stdout.flush()
        self.en5vrx = DPin(self._b, 'EN_5V_RX')
        self.en3v3icr = DPin(self._b, 'EN_3V3_ICR')
        self.icr_sd_n = DPin(self._b, 'ICR_SD_N')
        self.mgc_agc_sel = DPin(self._b, 'MGC_AGC_SEL')
        self.en5vrx.state = 1
        self.en3v3icr.state = 1
        self.icr_sd_n.state = 1
        self.mgc_agc_sel.state = 1
        sys.stdout.write('done.\n')

        # power up dsp
        #sys.stdout.write('Powering up DSP ... ')
        #sys.stdout.flush()
        #self.canopus.startup()
        #while 9 != self.canopus.state(): pass
        #sys.stdout.write('done.\n')
        self._rstn = DPin(self._b, 'DSP_RST_N')
        # self._psen.state = 1
        # self._en5vtx.state = 1
        #print('Phase 1: Power-Up and Hardware Reset...')
        self.canopus.power(1)
        self._rstn.state = 0
        time.sleep(0.001)
        self._rstn.state = 1

        self.dsp_host_spi_echo()

        #200G-QPSK mode
        #self.test_200g_qpsk()

        #400ZR mode
        self.test_400zr()
        
        #16QAM-PS mode
        #self.test_16qam_ps()
        
        # driver setting
        sys.stdout.write('Configure RF Driver ... ')
        sys.stdout.flush()
        for ch in range(4):
            if 3 == self.id or 4 == self.id:
                self.cdm.drv.gain_set(ch, 255)
                self.cdm.drv.pkctl_set(ch, 255)
            else:
                self.cdm.drv.gain_set(ch, 500)
                self.cdm.drv.pkctl_set(ch, 63)
        sys.stdout.write('done.\n')

        # icr oa
        sys.stdout.write('Configure ICR OAs ... ')
        sys.stdout.flush()
        self.oa_xi = Aout(self._b, 'OA_XI')
        self.oa_xq = Aout(self._b, 'OA_XQ')
        self.oa_yi = Aout(self._b, 'OA_YI')
        self.oa_yq = Aout(self._b, 'OA_YQ')
        if 3 == self.id:
            self.oa_xi.aval = 0.20
            time.sleep(1)
            self.oa_xq.aval = 0.25
            time.sleep(1)
            self.oa_yi.aval = 0.25
            time.sleep(1)
            self.oa_yq.aval = 0.25
        else:
            self.oa_xi.aval = 0.16
            time.sleep(1)
            self.oa_xq.aval = 0.12
            time.sleep(1)
            self.oa_yi.aval = 0.16
            time.sleep(1)
            self.oa_yq.aval = 0.15
        sys.stdout.write('done.\n')

        # dsp configures
        # sys.stdout.write('Configure DSP ... ')
        # sys.stdout.flush()
        # # Set Line Egress Pre-emphasis: all enable 2.5dB
        # self.canopus.api(b'\x6c\x00\x11\x00\x04\x00\x0f\x02' + b'\x00' * 100)
        # # Set Line Egress Attenuation: all AnalogSwing <= Medium
        # self.canopus.api(b'\x0c\x00\x10\x00\x04\x00\x0f\x00\x00\x01\x00\x00')
        # if 3 == self.id:
        #     # Set Line Egress Lane Skew: HQ <= 35
        #     # b'\x0c\x00\r\x00\x04\x00\x02\x00\x00\x0c\x00\x00'
        #     self.canopus.api(b'\x0c\x00\r\x00\x04\x00\x02\x00\x00\x23\x00\x00')
        #     # Set Line Egress Lane Skew: VI <= 70
        #     # b'\x0c\x00\r\x00\x04\x00\x04\x00\x007\x00\x00'
        #     self.canopus.api(b'\x0c\x00\r\x00\x04\x00\x04\x00\x00\x46\x00\x00')
        #     # Set Rx Skew Calibration Words: H <= 132
        #     self.canopus.api(b'\x0c\x00\x14\x00\x04\x00\x01\x00\x84\x00\x00\x00')
        #     # Set Rx Skew Calibration Words: V <= 134
        #     self.canopus.api(b'\x0c\x00\x14\x00\x04\x00\x04\x00\x86\x00\x00\x00')
        # else:
        #     # Set Line Egress Lane Skew: HQ <= 12
        #     # b'\x0c\x00\r\x00\x04\x00\x02\x00\x00\x0c\x00\x00'
        #     self.canopus.api(b'\x0c\x00\r\x00\x04\x00\x02\x00\x00\x0c\x00\x00')
        #     # Set Line Egress Lane Skew: VI <= 55
        #     # b'\x0c\x00\r\x00\x04\x00\x04\x00\x007\x00\x00'
        #     self.canopus.api(b'\x0c\x00\r\x00\x04\x00\x04\x00\x007\x00\x00')
        #     # Set Rx Skew Calibration Words: H <= 128
        #     self.canopus.api(b'\x0c\x00\x14\x00\x04\x00\x01\x00\x80\x00\x00\x00')
        #     # Set Rx Skew Calibration Words: V <= 132
        #     self.canopus.api(b'\x0c\x00\x14\x00\x04\x00\x04\x00\x84\x00\x00\x00')
        # sys.stdout.write('done.\n')

        sys.stdout.write('Set TX VOA ... ')
        sys.stdout.flush()
        self.txvoa = Aout(self._b, 'TX_VOA_DAC')
        self.txvoa.aval = 0.0
        sys.stdout.write('done.\n')

        # self.abc.setting = 1, 600, 0, 1024
        # # for ph in [0, 3]:
        # #     self.abc.method_set(ph, 2)
        # #     self.abc.pid_set(ph, (1e-5,0,0,0,1))
        # self.abc.service = 0x3f

    def dsp_host_spi_echo(self):
    # Phase 2: Host SPI Communication Bring Up
        epoch = time.time()
        sys.stdout.write('Phase 2: Host SPI Communication Bring Up ... ')
        sys.stdout.flush()
        self.canopus.bringup_host_spi()
        print('{:.3f} s'.format(time.time() - epoch))

        #Phase 3: Load and Boot Firmware
        epoch = time.time()
        sys.stdout.write('Phase 3: Load and Boot Firmware ... ')
        sys.stdout.flush()
        self.canopus.load_firmware()
        print('{:.3f} s'.format(time.time() - epoch))

        #Step 5: Verify Successful FW load
        print('Verify Successful FW load')
        regv = self.canopus.rr(0x0800005c)
        print('0x0800005c = {}'.format(regv))

        #Phase 4: Check Firmware Response (optional)
        epoch = time.time()
        sys.stdout.write('Check Firmware API Response with Echo ... ')
        sys.stdout.flush()
        data = secrets.token_bytes(504)
        response = self.canopus.Echo(data)
        print('dsp_host_spi_echo {:.3f} s'.format(time.time() - epoch))

    def test_200g_qpsk(self):
        print('*** test_200g_qpsk')
        self.canopus.SetHostBallMap(0x00010203, 0x00010203)
        self.canopus.SetTransceiverMode(0,1,20,0,4,17000,1,1,0,0x00010001,0x00040004,1)

        self.canopus.SetLineEgressHighSrPulseShaping(0, 5, 0)
        self.canopus.SetLineEgressHighSrPulseShaping(1, 5, 0)
        self.canopus.SetLineEgressHighSrPulseShaping(2, 5, 0)
        self.canopus.SetLineEgressHighSrPulseShaping(3, 5, 0)

        self.canopus.SetLineEgressHighSrLaneAmplitude(0, 50461)
        self.canopus.SetLineEgressHighSrLaneAmplitude(1, 50461)
        self.canopus.SetLineEgressHighSrLaneAmplitude(2, 50461)
        self.canopus.SetLineEgressHighSrLaneAmplitude(3, 50461)

        self.canopus.SetLineEgressHighSrLaneSkew(0, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(1, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(2, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(3, 0)

        # coefs = [0] * 28 + [-38, 115, -38] + [0] * 29
        coefs = [0] * 28 + [0, 115, 0] + [0] * 29
        self.canopus.SetLineEgressHighSrPreEmphasis(0, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(1, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(2, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(3, coefs, 1)

        self.canopus.SetLineIngressSkew(0, 0)
        self.canopus.SetLineIngressSkew(1, 0)

        self.canopus.SetHostIngressLanePolarity(0)

        self.canopus.SetOtuClientTestPatternGeneratorConfig(0,2,7,0,1)
        self.canopus.SetOtuClientTestPatternGeneratorConfig(2,2,7,0,1)

        self.canopus.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
        self.canopus.SetOtuClientTestPatternCheckerConfig(2,1,7,1)

        #     ingress_status = dsp.GetLineIngressDspStatus()
        # else:
        #     print("FAILURE!")

        # dsp.SetOtuClientTestPatternGeneratorConfig(0,2,7,0,1)
        # dsp.SetOtuClientTestPatternGeneratorConfig(2,2,7,0,1)

        # dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
        # dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
        # dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
        # dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    
    def test_400zr(self):
        print('*** test_400zr')        
        # chip.api.SetHostBallMap( [0, 1, 2, 3], [0, 1, 2, 3])
        #self.canopus.SetHostBallMap(0x00010203, 0x00010203)
        self.canopus.SetHostBallMap(0x03020100, 0x03020100)
        # stm_args = {'path'                    : Path.BOTH,
        #             'line_fec'                : Line_Fec.ZR,
        #             'pilot_symbol_separation' : 0,
        #             'line_shaping'            : 0,
        #             'line_modulation'         : Line_Modulation.LM_QAM16,
        #             'bcd_mode'                : 0,
        #             'ltx_osr'                 : Osr_Line.ONE,
        #             'lrx_osr'                 : Osr_Line.SIX_OVER_FIVE,
        #             'reference_clock'         : 0,
        #             'signal_type'             : [6,6,6,6],
        #             'line_mapping'            : [Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE],
        #             'host_modulation'         : Host_Modulation.HM_PAM4}

        # chip.api.SetTransceiverMode(**stm_args)
        self.canopus.SetTransceiverMode(0,LINE_FEC_ZR,0,0,LM_QAM16,0,OSR_LINE_ONE,OSR_LINE_SIX_OVER_FIVE,0,0x06060606,0x0,HOST_MODULATION_HM_PAM4)
        
        # set_chip_zr(chip, test_scenario='line_framed_prbs')
        # print '--------STM is done'

        #######################  tx skew
        # tx_skew = [0, -0.64, 0.05, -1.02]
        # for ii in range(4):
        #     skew = int(round(tx_skew[ii] * 512)) + 1024
        #     dSkew = skew % 512
        #     nSkew = skew / 512
            #print skew, nSkew, dSkew
            #chip.api.SetLineEgressLowSrLaneSkew(ii, 0, skew)
            
        # tx_skew = [0, -0.61, 0.5, -0.62]
        # for ii in range(4):
        #     if ii > 0:
        #         skew = int(round(tx_skew[ii] * 512))
        #         #print ii, skew
        #         #chip.api.SetLineEgressLowSrLaneSkew(ii, skew, 0)
        #         self.canopus.SetLineEgressLowSrLaneSkew(ii, skew)
        # pass

        tx_skew = [0, -0.11, -0.37, -0.54]
        for ii in range(4):
            if ii > 0:
                #skew = int(round(tx_skew[ii] * 512)) &0xffff
                skew = int(round(tx_skew[ii] * 512))
                self.canopus.SetLineEgressLowSrLaneSkew(ii, skew)
                print(ii, skew)
                print(self.canopus.GetLineEgressLowSrLaneSkew(ii))


        # ###################### pre-emp
        # coefs = [int(-3) & 0x1ff, int(-4) & 0x1ff, int(-12) & 0x1ff, int(1 * 100) & 0x1ff, int(-12) & 0x1ff,
        #                 int(-4) & 0x1ff, int(-3) & 0x1ff]
        # self.canopus.SetLineEgressLowSrFilterCoefficients(0, coefs)
        # self.canopus.SetLineEgressLowSrFilterCoefficients(1, coefs)
        # self.canopus.SetLineEgressLowSrFilterCoefficients(2, coefs)
        # self.canopus.SetLineEgressLowSrFilterCoefficients(3, coefs)
        
        # ##################### tx amp
        # tx_amp = [0.78, 0.87, 0.90, 0.83] #[1.0,1.0,1.0,1.0]
        # tx_amp = [xx * 1.0 for xx in tx_amp]
        # for ii in range(4):
        #     x = int(round((1 - tx_amp[ii]) * ((1<<16) - 1)))
        #     self.canopus.SetLineEgressLowSrLaneAttenuation(ii, x) 
            
            
        pre_coefs = [-0.03, 0.03, -0.09, 0.7, -0.09, 0.03, -0.03]
        #coefs = [(int(k*128)&0x1ff) for k in pre_coefs]
        coefs = [(int(k*128) & 0x1ff) for k in pre_coefs]
        print(coefs)
        self.canopus.SetLineEgressLowSrFilterCoefficients(0, coefs)
        self.canopus.SetLineEgressLowSrFilterCoefficients(1, coefs)
        self.canopus.SetLineEgressLowSrFilterCoefficients(2, coefs)
        self.canopus.SetLineEgressLowSrFilterCoefficients(3, coefs)
        
        self.canopus.SetLineEgressLowSrLaneAttenuation(0, int(65536*0.60))
        self.canopus.SetLineEgressLowSrLaneAttenuation(1, int(65536*0.60))
        self.canopus.SetLineEgressLowSrLaneAttenuation(2, int(65536*0.60))
        self.canopus.SetLineEgressLowSrLaneAttenuation(3, int(65536*0.60))
            
        # gain_icr = 1.6
        # oevk.power_adjust.VG1_DRVR.set_value(gain_icr)
        # oevk.power_adjust.VG2_DRVR.set_value(gain_icr)
        # oevk.power_adjust.VG3_DRVR.set_value(gain_icr)
        # oevk.power_adjust.VG4_DRVR.set_value(gain_icr)
        #################### RX skew
        # self.canopus.SetLineIngressSkew(0, 2)
        # self.canopus.SetLineIngressSkew(1, 5)

        self.canopus.SetLineIngressSkew(0, -4)
        self.canopus.SetLineIngressSkew(1, 9)
        
        # time.sleep(5)
        # if 1:
        #     oevk.set_icr_agc(oa = [1.08, 1.01, 0.97, 1.06])
        #
        # time.sleep(30)
        # chip.support.sm_ingress.get_sm_data()

    
    def test_16qam_ps(self):
        print('*** test_16qam_ps')
        # chip.api.SetHostBallMap(hrx_mapping=[0,1,2,3], htx_mapping=[0,1,2,3])
        # self.canopus.SetHostBallMap(0x00010203, 0x00010203)
        self.canopus.SetHostBallMap(0x03020100, 0x03020100)
        # stm_args = {'path': Path.BOTH,     
        #             'line_fec': Line_Fec.SDFEC_DC,     
        #             'pilot_symbol_separation': 0,     
        #             'line_shaping': 22,     
        #             'line_modulation': Line_Modulation.LM_QAM16,     
        #             'bcd_mode': 22100,     
        #             'ltx_osr': Osr_Line.THREE_OVER_TWO,     
        #             'lrx_osr': Osr_Line.THREE_OVER_TWO,     
        #             'reference_clock': 0x0,     
        #             'signal_type': [Signal_Type.ST_FLEXO, Signal_Type.ST_FLEXO, Signal_Type.ST_DISABLE, Signal_Type.ST_DISABLE],     
        #             'line_mapping': [Line_Mapping.GMP_P, Line_Mapping.GMP_P, Line_Mapping.GMP_NONE, Line_Mapping.GMP_NONE],     
        #             'host_modulation': Host_Modulation.HM_PAM4}

        # chip.api.SetTransceiverMode(**stm_args)
        # self.canopus.SetTransceiverMode(0,LINE_FEC_SDFEC_DC,0,22,LM_QAM16,22100,OSR_LINE_THREE_OVER_TWO,OSR_LINE_THREE_OVER_TWO,0,0x02020000,0x04040000,HOST_MODULATION_HM_PAM4)
        self.canopus.SetTransceiverMode(0,LINE_FEC_SDFEC_DC,0,22,LM_QAM16,22100,OSR_LINE_THREE_OVER_TWO,OSR_LINE_THREE_OVER_TWO,0,0x00000202,0x00000404,HOST_MODULATION_HM_PAM4)
        
        # chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_HI, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
        # chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_HQ, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
        # chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_VI, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)
        # chip.api.SetLineEgressHighSrPulseShaping(lane=Line_Lane_Selector.LINE_LANE_VQ, roll_off_factor=Roll_Off_Factor.PSF_ROF_0P5, pulse_shaping_filter=Pulse_Shaping_Filter.RAISED_COSINE)

        self.canopus.SetLineEgressHighSrPulseShaping(0, 5, PULSE_SHAPING_FILTER_RAISED_COSINE)
        self.canopus.SetLineEgressHighSrPulseShaping(0, 5, PULSE_SHAPING_FILTER_RAISED_COSINE)
        self.canopus.SetLineEgressHighSrPulseShaping(2, 5, PULSE_SHAPING_FILTER_RAISED_COSINE)
        self.canopus.SetLineEgressHighSrPulseShaping(3, 5, PULSE_SHAPING_FILTER_RAISED_COSINE)

        # chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_HI, amplitude=0xD70A)
        # chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_HQ, amplitude=0xD70A)
        # chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_VI, amplitude=0xD70A)
        # chip.api.SetLineEgressHighSrLaneAmplitude(lane=Line_Lane_Selector.LINE_LANE_VQ, amplitude=0xD70A)

        self.canopus.SetLineEgressHighSrLaneAmplitude(0, 0xD70A)
        self.canopus.SetLineEgressHighSrLaneAmplitude(1, 0xD70A)
        self.canopus.SetLineEgressHighSrLaneAmplitude(2, 0xD70A)
        self.canopus.SetLineEgressHighSrLaneAmplitude(3, 0xD70A)

        # chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_HI, skew=0)
        # chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_HQ, skew=0)
        # chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_VI, skew=0)
        # chip.api.SetLineEgressHighSrLaneSkew(lane=Line_Lane_Selector.LINE_LANE_VQ, skew=0)

        self.canopus.SetLineEgressHighSrLaneSkew(0, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(1, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(2, 0)
        self.canopus.SetLineEgressHighSrLaneSkew(3, 0)

        # p = 0.3
        # coefs = [0] * 28 + [int(-p * 128) & 0xff, int(0.9 * 128) & 0xff, int(-p * 128) & 0xff] + [0] * 29
        # chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_HI, coefficients=coefs, enable=Enable.ENABLE)
        # chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_HQ, coefficients=coefs, enable=Enable.ENABLE)
        # chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_VI, coefficients=coefs, enable=Enable.ENABLE)
        # chip.api.SetLineEgressHighSrPreEmphasis(lane=Line_Lane_Selector.LINE_LANE_VQ, coefficients=coefs, enable=Enable.ENABLE)
        
        p = 0.3
        coefs = [0] * 28 + [int(-p * 128), int(0.9 * 128), int(-p * 128)] + [0] * 29    
        self.canopus.SetLineEgressHighSrPreEmphasis(0, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(1, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(2, coefs, 1)
        self.canopus.SetLineEgressHighSrPreEmphasis(3, coefs, 1)

        # chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_H, skew_phase_i=0)
        # chip.api.SetLineIngressSkew(polarization=Polarization.POLARIZATION_V, skew_phase_i=0)
        self.canopus.SetLineIngressSkew(POLARIZATION_H, 0)
        self.canopus.SetLineIngressSkew(POLARIZATION_V, 0)

        # chip.api.SetHostIngressLanePolarity(polarity=0)
        self.canopus.SetHostIngressLanePolarity(0)

        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_0, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_1, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_2, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_3, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_4, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_5, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_6, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)
        # chip.api.SetHostIngressFilterCoefficients(lane=Host_Lane.HOST_LANE_7, coefficients=[0x0,0x1F4,0x0], low_eye=0x3E8, high_eye=0x7D0)        

        coefficients=[0x0,0x1F4,0x0]
        low_eye = 0x3E8
        high_eye = 0x7D0
        self.canopus.SetHostIngressFilterCoefficients(0, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(1, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(2, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(3, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(4, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(5, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(6, coefficients, low_eye, high_eye)
        self.canopus.SetHostIngressFilterCoefficients(7, coefficients, low_eye, high_eye)

    def get_fec_data(self):
        # Set Traffic Performance Monitoring
        self.canopus.api(b'\x08\x00F\x00\x04\x00\x01\x00')
        # Get Error Correction Statistics
        resp = self.canopus.api(b'\x08\x00\xa8\x00\xac\x00\x81\x00')        
        qAccBitCount = struct.unpack('<Q', bytes(resp[4:12]))[0]
        qAccCorrectedErrorCount = struct.unpack('<Q', bytes(resp[12:20]))[0]
        qAccUncorrectedCodewordCount = struct.unpack('<Q', bytes(resp[0x1c:0x24]))[0]
        return qAccBitCount, qAccCorrectedErrorCount, qAccUncorrectedCodewordCount

    @property
    def id(self):
        flash = Flash(self._b)
        sn = flash.read(CONFIG_ADDRESS, 4)
        return int(sn, 16)

    @id.setter
    def id(self, sn):
        flash = Flash(self._b)
        flash.erase_sector(CONFIG_SECTOR)
        data = struct.pack('>I', sn)
        flash.program(CONFIG_ADDRESS, data)

    @property
    def current(self):
        return self._b.current

    @property
    def voltage(self):
        return self._b.voltage

    @property
    def temperature(self):
        if self.temp_tick == None or time.time() - self.temp_tick > 5:
            case = Ain(self._b, 'CASE_THM_ADC')
            while True:
                aval = case.aval
                if (aval > 0.0):
                    break
            self.temp_val = aval
            self.temp_tick = time.time()
        return self.temp_val

SER_PORT = "COM19"
b = Broker()
b.port = SER_PORT
d = Mod(b)
d.startup()

print ("#########")
