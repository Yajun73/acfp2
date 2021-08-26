'''
usage:
cfg.load()
cfg.config['Common']['dsp_mode'] = 2
cfg.save()
cfg.loadAll()
cfg.saveAll()
cfg.export('demo.xlsx')
'''
import sys
import os
sys.path.append("..")

from .broker import Broker
from .flash import Flash
from .version import Version
from .canopus import Canopus

import struct
from chameleon.crc32 import insertCrc32Ahead

IS_DOUBLE = 2
IS_FLOAT = 1
IS_INT = 0

IDX_NAME = 0
IDX_OFFSET = 1
IDX_BLEN = 2
IDX_PACK_CODE = 3
IDX_TYPE = 4
IDX_API = 5
IDX_NOTES=6
IDX_Regs = 7

DSP_CFG_PARAMETERS = [
    ('crc32_other', 0, 4, '<I', IS_INT, 0, '', '', ''),
    ('hrx_mapping_0', 4, 2, '<h', IS_INT, 'SetHostBallMap', '', 'D402'),
    ('hrx_mapping_1', 6, 2, '<h', IS_INT, '', '', 'D403'),
    ('hrx_mapping_2', 8, 2, '<h', IS_INT, '', '', 'D404'),
    ('hrx_mapping_3', 10, 2, '<h', IS_INT, '', '', 'D405'),
    ('htx_mapping_0', 12, 2, '<h', IS_INT, '', '', 'D406'),
    ('htx_mapping_1', 14, 2, '<h', IS_INT, '', '', 'D407'),
    ('htx_mapping_2', 16, 2, '<h', IS_INT, '', '', 'D408'),
    ('htx_mapping_3', 18, 2, '<h', IS_INT, '', '', 'D409'),
    ('path', 20, 2, '<h', IS_INT, 'SetTransceiverMode', '', 'D40A'),
    ('line_fec', 22, 2, '<h', IS_INT, '', '', 'D40B'),
    ('pilot_symbol_separation', 24, 2, '<h', IS_INT, '', 'Only Canopus', 'D40C'),
    ('line_shaping', 26, 2, '<h', IS_INT, '', 'Only Canopus', 'D40D'),
    ('line_modulation', 28, 2, '<h', IS_INT, '', '4:QPSK, 6:QAM8, 8: QAM16', 'D40E'),
    ('bcd_mode', 30, 4, '<i', IS_INT, '', '', 'D40F'),
    ('ltx_osr', 34, 2, '<h', IS_INT, '', '', 'D411'),
    ('lrx_osr', 36, 2, '<h', IS_INT, '', '', 'D412'),
    ('reference_clock', 38, 4, '<i', IS_INT, '', '', 'D413'),
    ('signal_type_0', 42, 2, '<h', IS_INT, '', '', 'D415'),
    ('signal_type_1', 44, 2, '<h', IS_INT, '', '', 'D416'),
    ('signal_type_2', 46, 2, '<h', IS_INT, '', '', 'D417'),
    ('signal_type_3', 48, 2, '<h', IS_INT, '', '', 'D418'),
    ('line_mapping_0', 50, 2, '<h', IS_INT, '', '', 'D419'),
    ('line_mapping_1', 52, 2, '<h', IS_INT, '', '', 'D41A'),
    ('line_mapping_2', 54, 2, '<h', IS_INT, '', '', 'D41B'),
    ('line_mapping_3', 56, 2, '<h', IS_INT, '', '', 'D41C'),
    ('host_modulation', 58, 2, '<h', IS_INT, '', '0:PAM4, 1:NRZ', 'D41D'),
    ('host_engress_lane_polarity', 60, 2, '<h', IS_INT, 'SetHostEgressLanePolarity', '', 'D41E'),
    ('host_ingress_lane_polarity', 62, 2, '<h', IS_INT, 'SetHostIngressLanePolarity', '', 'D41F'),
    ('rxLosSrc', 64, 2, '<h', IS_INT, 'Rx los threshold', '', 'D420'),
    ('rxLosAssert', 66, 4, '<f', IS_FLOAT, '', '', 'D421'),
    ('rxLosDeassert', 70, 4, '<f', IS_FLOAT, '', '', 'D423'),
    ('temp_K ', 74, 8, '<d', IS_DOUBLE, 'Case Temp', '', 'D425'),
    ('temp_B', 82, 8, '<d', IS_DOUBLE, '', '', 'D429'),
    ('roll_off_factor', 90, 2, '<h', IS_INT, 'SetLineEgressHighSrPulseShaping', '', 'D42D'),
    ('pulse_shaping_filter', 92, 2, '<h', IS_INT, '', '', 'D42E'),
    ('lane_amp_atte', 94, 4, '<i', IS_INT, 'SetLineEgressHighSrLaneAmplitude SetLineEgressLowSrLaneAttenuation',
     'factor = Val/65535/2, 4xLane', 'D42F'),
    ('lane_skew[0]', 98, 2, '<h', IS_INT, 'SetLineEgressHighSrLaneSkew SetLineEgressLowSrLaneSkew',
     'HighSr:Skew_float = Val/192&0xFFFF, LowSr:Skew_float = Val/512&0xFFFF', 'D431'),
    ('lane_skew[1]', 100, 2, '<h', IS_INT, '', '', 'D432'),
    ('lane_skew[2]', 102, 2, '<h', IS_INT, '', '', 'D433'),
    ('lane_skew[3]', 104, 2, '<h', IS_INT, '', '', 'D434'),
    ('high27_low0_coeff', 106, 2, '<h', IS_INT, 'SetLineEgressHighSrPreEmphasis SetLineEgressLowSrFilterCoefficients',
     'HighSr:Val = Val&0xFF, LowSr:Val= Val&0x1FF, HighSr_Tap[27]/LowSr_Tap[0]', 'D435'),
    ('high28_low1_coeff', 108, 2, '<h', IS_INT, '', 'HighSr_Tap[28]/LowSr_Tap[1]', 'D436'),
    ('high29_low2_coeff', 110, 2, '<h', IS_INT, '', 'HighSr_Tap[29]/LowSr_Tap[2]', 'D437'),
    ('high30_low3_coeff', 112, 2, '<h', IS_INT, '', 'HighSr_Tap[30]/LowSr_Tap[3]', 'D438'),
    ('high31_low4_coeff', 114, 2, '<h', IS_INT, '', 'HighSr_Tap[31]/LowSr_Tap[4]', 'D439'),
    ('high32_low5_coeff', 116, 2, '<h', IS_INT, '', 'HighSr_Tap[32]/LowSr_Tap[5]', 'D43A'),
    ('high33_low6_coeff', 118, 2, '<h', IS_INT, '', 'HighSr_Tap[33]/LowSr_Tap[6]', 'D43B'),
    ('polarization_h_skew', 120, 2, '<h', IS_INT, 'SetLineIngressSkew', 'polarization_H', 'D43C'),
    ('polarization_v_skew', 122, 2, '<h', IS_INT, '', 'polarization_V', 'D43D'),
    ('signal_reference', 124, 2, '<h', IS_INT, 'SetLineIngressAgcConfig', '4xLane', 'D43E'),
    ('DriverGain_lane0', 126, 2, '<h', IS_INT, 'CDM Driver', '', 'D43F'),
    ('DriverGain_lane1', 128, 2, '<h', IS_INT, '', '', 'D440'),
    ('DriverGain_lane2', 130, 2, '<h', IS_INT, '', '', 'D441'),
    ('DriverGain_lane3', 132, 2, '<h', IS_INT, '', '', 'D442'),
    ('DriverPeaking_lane0', 134, 2, '<h', IS_INT, '', '', 'D443'),
    ('DriverPeaking_lane1', 136, 2, '<h', IS_INT, '', '', 'D444'),
    ('DriverPeaking_lane2', 138, 2, '<h', IS_INT, '', '', 'D445'),
    ('DriverPeaking_lane3', 140, 2, '<h', IS_INT, '', '', 'D446'),
    ('DriverPkctl', 142, 2, '<h', IS_INT, '', '', 'D447'),
    ('VDR_Bias_Vol', 144, 4, '<f', IS_FLOAT, '', '*1000, Vol = 5.03 - 4V_DRV_DAC', 'D448'),
    ('tecTargetTemp', 148, 2, '<h', IS_INT, '', '℃', 'D44A'),
    ('vga', 150, 2, '<h', IS_INT, '', '', 'D44B'),
    ('TxPowerTarget', 152, 4, '<f', IS_FLOAT, '', 'dBm', 'D44C'),
    ('default_ph_xi_dac', 156, 4, '<f', IS_FLOAT, '', '*1000', 'D44E'),
    ('default_ph_xq_dac', 160, 4, '<f', IS_FLOAT, '', '*1000', 'D450'),
    ('default_ph_xp_dac', 164, 4, '<f', IS_FLOAT, '', '*1000', 'D452'),
    ('default_ph_yi_dac', 168, 4, '<f', IS_FLOAT, '', '*1000', 'D454'),
    ('default_ph_yq_dac', 172, 4, '<f', IS_FLOAT, '', '*1000', 'D456'),
    ('default_ph_yp_dac', 176, 4, '<f', IS_FLOAT, '', '*1000', 'D458'),
    ('TIA_OA_XI', 180, 4, '<f', IS_FLOAT, '', '*1000', 'D45A'),
    ('TIA_OA_XQ', 184, 4, '<f', IS_FLOAT, '', '*1000', 'D45C'),
    ('TIA_OA_YI', 188, 4, '<f', IS_FLOAT, '', '*1000', 'D45E'),
    ('TIA_OA_YQ', 192, 4, '<f', IS_FLOAT, '', '*1000', 'D460'),
    ('TIA_Peaking_XI', 196, 4, '<f', IS_FLOAT, '', '*1000', 'D462'),
    ('TIA_Peaking_XQ', 200, 4, '<f', IS_FLOAT, '', '*1000', 'D464'),
    ('TIA_Peaking_YI', 204, 4, '<f', IS_FLOAT, '', '*1000', 'D466'),
    ('TIA_Peaking_YQ', 208, 4, '<f', IS_FLOAT, '', '*1000', 'D468'),
    ('avs_ratio', 212, 2, '<h', IS_INT, '', '(/10)%', 'D46A'),
    ('gc_x6Param', 214, 8, '<d', IS_DOUBLE, 'Siop polynomial fit coeff', '', 'D46B'),
    ('gc_x5Param', 222, 8, '<d', IS_DOUBLE, '', '', 'D46F'),
    ('gc_x4Param', 230, 8, '<d', IS_DOUBLE, '', '', 'D473'),
    ('gc_x3Param', 238, 8, '<d', IS_DOUBLE, '', '', 'D477'),
    ('gc_x2Param', 246, 8, '<d', IS_DOUBLE, '', '', 'D47B'),
    ('gc_x1Param', 254, 8, '<d', IS_DOUBLE, '', '', 'D47F'),
    ('gc_x0Param', 262, 8, '<d', IS_DOUBLE, '', '', 'D483'),
    ('rxvoa_att_0', 270, 4, '<f', IS_FLOAT, 'Rx VOA Loop', '*1000 (dB)', 'D487'),
    ('rxvoa_att_1', 274, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D489'),
    ('rxvoa_att_2', 278, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D48B'),
    ('rxvoa_att_3', 282, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D48D'),
    ('rxvoa_att_4', 286, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D48F'),
    ('rxvoa_att_5', 290, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D491'),
    ('rxvoa_att_6', 294, 4, '<f', IS_FLOAT, '', '*1000 (dB)', 'D493'),
    ('rxvoa_vol_0', 298, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D495'),
    ('rxvoa_vol_1', 302, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D497'),
    ('rxvoa_vol_2', 306, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D499'),
    ('rxvoa_vol_3', 310, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D49B'),
    ('rxvoa_vol_4', 314, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D49D'),
    ('rxvoa_vol_5', 318, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D49F'),
    ('rxvoa_vol_6', 322, 4, '<f', IS_FLOAT, '', '*1000 (V)', 'D4A1'),
    ('rxvoa_siop_target', 326, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A3'),
    ('siop_high_alarm', 330, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A5'),
    ('siop_high_warning', 334, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A7'),
    ('siop_low_warning', 338, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A9'),
    ('siop_low_alarm', 342, 4, '<f', IS_FLOAT, '', 'dBm', 'D4AB'),
    ('trace_tone_enable', 346, 2, '<h', IS_INT, 'trace_tone_ctrl', '', 'D4AD'),
    ('mi_mode_sel', 348, 2, '<h', IS_INT, '', '', 'D4AE'),
    ('mi_loop_enable', 350, 2, '<h', IS_INT, '', '', 'D4AF'),
    ('mi_target', 352, 2, '<h', IS_INT, '', '', 'D4B0'),
    ('mi_target_error', 354, 2, '<h', IS_INT, '', '', 'D4B1'),
    ('mi_coeff_k_5', 356, 8, '<d', IS_DOUBLE, '', '', 'D4B2'),
    ('mi_coeff_b_5', 364, 8, '<d', IS_DOUBLE, '', '', 'D4B6'),
    ('mi_coeff_k_10', 372, 8, '<d', IS_DOUBLE, '', '', 'D4BA'),
    ('mi_coeff_b_10', 380, 8, '<d', IS_DOUBLE, '', '', 'D4BE'),
    ('osnr_enable', 388, 2, '<h', IS_INT, 'OSNR Monitor by MSE', '', 'D4C2'),
    ('siop_re[0]', 390, 2, '<h', IS_INT, '', '', 'D4C3'),
    ('mse_x4param[0]', 392, 8, '<d', IS_DOUBLE, '', '', 'D4C4'),
    ('mse_x3param[0]', 400, 8, '<d', IS_DOUBLE, '', '', 'D4C8'),
    ('mse_x2param[0]', 408, 8, '<d', IS_DOUBLE, '', '', 'D4CC'),
    ('mse_x1param[0]', 416, 8, '<d', IS_DOUBLE, '', '', 'D4D0'),
    ('mse_x0param[0]', 424, 8, '<d', IS_DOUBLE, '', '', 'D4D4'),
    ('siop_re[1]', 432, 2, '<h', IS_INT, '', '', 'D4D8'),
    ('mse_x4param[0]', 434, 8, '<d', IS_DOUBLE, '', '', 'D4D9'),
    ('mse_x3param[0]', 442, 8, '<d', IS_DOUBLE, '', '', 'D4DD'),
    ('mse_x2param[0]', 450, 8, '<d', IS_DOUBLE, '', '', 'D4E1'),
    ('mse_x1param[0]', 458, 8, '<d', IS_DOUBLE, '', '', 'D4E5'),
    ('mse_x0param[0]', 466, 8, '<d', IS_DOUBLE, '', '', 'D4E9'),
    ('siop_re[2]', 474, 2, '<h', IS_INT, '', '', 'D4ED'),
    ('mse_x4param[0]', 476, 8, '<d', IS_DOUBLE, '', '', 'D4EE'),
    ('mse_x3param[0]', 484, 8, '<d', IS_DOUBLE, '', '', 'D4F2'),
    ('mse_x2param[0]', 492, 8, '<d', IS_DOUBLE, '', '', 'D4F6'),
    ('mse_x1param[0]', 500, 8, '<d', IS_DOUBLE, '', '', 'D4FA'),
    ('mse_x0param[0]', 508, 8, '<d', IS_DOUBLE, '', '', 'D4FE'),
    ('siop_re[3]', 516, 2, '<h', IS_INT, '', '', 'D502'),
    ('mse_x4param[0]', 518, 8, '<d', IS_DOUBLE, '', '', 'D503'),
    ('mse_x3param[0]', 526, 8, '<d', IS_DOUBLE, '', '', 'D507'),
    ('mse_x2param[0]', 534, 8, '<d', IS_DOUBLE, '', '', 'D50B'),
    ('mse_x1param[0]', 542, 8, '<d', IS_DOUBLE, '', '', 'D50F'),
    ('mse_x0param[0]', 550, 8, '<d', IS_DOUBLE, '', '', 'D513'),
    ('default current', 558, 2, '<h', IS_INT, 'SOA', 'mA', 'D517'),
]

COMMON_PARAMETERS = [
    ('crc32_common', 0, 4, '<I', IS_INT, 0, '', '', ''),
    ('cfg_version', 4, 4, '<i', IS_INT, '', 'Configure Table Version', 'D002'),
    ('dsp_mode', 8, 2, '<h', IS_INT, 'Default_DSP_WorkMode',
     'Canopus(bit3:0): 0: 200G-QPSK HP, 1: 200G-16QAMps, 2: 400G-16QAM-SDFEC, 3: 400G-16QAMps-67Gbd, 4: 400G-16QAMps-69Gbd, 5: 400G-16QAM-ZR, 6: 400G-16QAM-ZR+; Deneb(bit7:4): 16: 400G-16QAM ZR, 17: 100G-QPSK OpenZR+, 18: 200G-QPSK OpenZR+, 19: 300G-8QAM OpenZR+, 20: 400G-16QAM OpenZR+, 21: 100G-QPSK OpenRoadm, 22: 200G-16QAM OpenRoadm, 23: 200G-QPSK OpenRoadm, 24: 300G-8QAM OpenRoadm, 25: 400G-16QAM OpenRoadm',
     'D004'),
    ('dsp_type', 10, 2, '<h', IS_INT, 'DSP Type', '0: Canopus 1: Deneb', 'D005'),
    ('dsp_version_id', 12, 2, '<h', IS_INT, '', '1：S01, 2:S02', 'D006'),
    ('txK', 14, 8, '<d', IS_DOUBLE, 'TX MPD linefit coeffs', 'TX_MPD_K', 'D007'),
    ('txB', 22, 8, '<d', IS_DOUBLE, '', 'TX_MPD_B', 'D00B'),
    ('rxK', 30, 8, '<d', IS_DOUBLE, 'RX MPD linefit coeffs', 'RX_MPD_K', 'D00F'),
    ('rxB', 38, 8, '<d', IS_DOUBLE, '', 'RX_MPD_B', 'D013'),
    ('tx_pwr_c_casetemp[0]', 46, 4, '<f', IS_FLOAT, 'TxRx Power Power Temp Compesation',
     'TxPowerCompesation_CaseTemp_0 （0.01℃）', 'D017'),
    ('tx_pwr_c_casetemp[1]', 50, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_CaseTemp_1 （0.01℃）', 'D019'),
    ('tx_pwr_c_casetemp[2]', 54, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_CaseTemp_2 （0.01℃）', 'D01B'),
    ('tx_pwr_c_en', 58, 2, '<h', IS_INT, '', 'TxPowerCompesation_enable', 'D01D'),
    ('tx_pwr_c_realpower[0]', 60, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_RealPower_0   (0.01dBm)', 'D01E'),
    ('tx_pwr_c_realpower[1]', 64, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_RealPower_1   (0.01dBm)', 'D020'),
    ('tx_pwr_c_realpower[2]', 68, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_RealPower_2   (0.01dBm)', 'D022'),
    ('rx_pwr_c_en', 72, 2, '<h', IS_INT, '', 'RxPowerCompesation_enable', 'D024'),
    ('rx_pwr_c_ddmpower[0]', 74, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_0   (0.01dBm)', 'D025'),
    ('rx_pwr_c_ddmpower[1]', 78, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_1   (0.01dBm)', 'D027'),
    ('rx_pwr_c_ddmpower[2]', 82, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_2   (0.01dBm)', 'D029'),
    ('vccK', 86, 8, '<d', IS_DOUBLE, 'VCC linefit coeffs', 'VCC_K', 'D02B'),
    ('vccB', 94, 8, '<d', IS_DOUBLE, '', 'VCC   B', 'D02F'),
    ('txVoa_vmin', 102, 4, '<f', IS_FLOAT, 'Tx VOA Att sweep', 'TX VOA  VOL MIN      (mV)', 'D033'),
    ('txVoa_v[0]', 106, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 0      (mV)', 'D035'),
    ('txVoa_v[1]', 110, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 1      (mV)', 'D037'),
    ('txVoa_v[2]', 114, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 2      (mV)', 'D039'),
    ('txVoa_v[3]', 118, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 3      (mV)', 'D03B'),
    ('txVoa_v[4]', 122, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 4      (mV)', 'D03D'),
    ('txVoa_vmax', 126, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL MAX      (mV)', 'D03F'),
    ('txVoa_amin', 130, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  MIN       (dB)', 'D041'),
    ('txVoa_a[0]', 134, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  0       (dB)', 'D043'),
    ('txVoa_a[1]', 138, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  1       (dB)', 'D045'),
    ('txVoa_a[2]', 142, 4, '<f', IS_FLOAT, '                             ', 'TX VOA ATT  2       (dB)', 'D047'),
    ('txVoa_a[3]', 146, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  3       (dB)', 'D049'),
    ('txVoa_a[4]', 150, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  4       (dB)', 'D04B'),
    ('txVoa_amax', 154, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  MAX       (dB)', 'D04D'),
    ('vb_K', 158, 8, '<d', IS_DOUBLE, 'VB', 'vb_K', 'D04F'),
    ('vb_B', 166, 8, '<d', IS_DOUBLE, '', 'vb_B', 'D053'),
    ('temp_protect_en', 174, 2, '<h', IS_INT, 'Temperature protect', '', 'D057'),
    ('max_dsp_junction_temp', 176, 2, '<h', IS_INT, '', '', 'D058'),
    ('max_laser_case_temp', 178, 2, '<h', IS_INT, '', '', 'D059'),
    ('max_module_case_temp', 180, 2, '<h', IS_INT, '', '', 'D05A'),
    ('nrz_low_eye', 182, 2, '<h', IS_INT, 'SetHostIngressFilterCoefficients_NRZ', 'low_eye', 'D05B'),
    ('nrz_high_eye', 184, 2, '<h', IS_INT, '', 'high_eye', 'D05C'),
    ('nrz_host_ing_filter_coeffs[0][0]', 186, 2, '<h', IS_INT, '', '', 'D05D'),
    ('nrz_host_ing_filter_coeffs[0][1]', 188, 2, '<h', IS_INT, '', '', 'D05E'),
    ('nrz_host_ing_filter_coeffs[0][2]', 190, 2, '<h', IS_INT, '', '', 'D05F'),
    ('nrz_host_ing_filter_coeffs[1][0]', 192, 2, '<h', IS_INT, '', '', 'D060'),
    ('nrz_host_ing_filter_coeffs[1][1]', 194, 2, '<h', IS_INT, '', '', 'D061'),
    ('nrz_host_ing_filter_coeffs[1][2]', 196, 2, '<h', IS_INT, '', '', 'D062'),
    ('nrz_host_ing_filter_coeffs[2][0]', 198, 2, '<h', IS_INT, '', '', 'D063'),
    ('nrz_host_ing_filter_coeffs[2][1]', 200, 2, '<h', IS_INT, '', '', 'D064'),
    ('nrz_host_ing_filter_coeffs[2][2]', 202, 2, '<h', IS_INT, '', '', 'D065'),
    ('nrz_host_ing_filter_coeffs[3][0]', 204, 2, '<h', IS_INT, '', '', 'D066'),
    ('nrz_host_ing_filter_coeffs[3][1]', 206, 2, '<h', IS_INT, '', '', 'D067'),
    ('nrz_host_ing_filter_coeffs[3][2]', 208, 2, '<h', IS_INT, '', '', 'D068'),
    ('nrz_host_ing_filter_coeffs[4][0]', 210, 2, '<h', IS_INT, '', '', 'D069'),
    ('nrz_host_ing_filter_coeffs[4][1]', 212, 2, '<h', IS_INT, '', '', 'D06A'),
    ('nrz_host_ing_filter_coeffs[4][2]', 214, 2, '<h', IS_INT, '', '', 'D06B'),
    ('nrz_host_ing_filter_coeffs[5][0]', 216, 2, '<h', IS_INT, '', '', 'D06C'),
    ('nrz_host_ing_filter_coeffs[5][1]', 218, 2, '<h', IS_INT, '', '', 'D06D'),
    ('nrz_host_ing_filter_coeffs[5][2]', 220, 2, '<h', IS_INT, '', '', 'D06E'),
    ('nrz_host_ing_filter_coeffs[6][0]', 222, 2, '<h', IS_INT, '', '', 'D06F'),
    ('nrz_host_ing_filter_coeffs[6][1]', 224, 2, '<h', IS_INT, '', '', 'D070'),
    ('nrz_host_ing_filter_coeffs[6][2]', 226, 2, '<h', IS_INT, '', '', 'D071'),
    ('nrz_host_ing_filter_coeffs[7][0]', 228, 2, '<h', IS_INT, '', '', 'D072'),
    ('nrz_host_ing_filter_coeffs[7][1]', 230, 2, '<h', IS_INT, '', '', 'D073'),
    ('nrz_host_ing_filter_coeffs[7][2]', 232, 2, '<h', IS_INT, '', '', 'D074'),
    ('pam4_low_eye', 234, 2, '<h', IS_INT, 'SetHostIngressFilterCoefficients_PAM4', '', 'D075'),
    ('pam4_high_eye', 236, 2, '<h', IS_INT, '', '', 'D076'),
    ('pam4_host_ing_filter_coeffs[0][0]', 238, 2, '<h', IS_INT, '', '', 'D077'),
    ('pam4_host_ing_filter_coeffs[0][1]', 240, 2, '<h', IS_INT, '', '', 'D078'),
    ('pam4_host_ing_filter_coeffs[0][2]', 242, 2, '<h', IS_INT, '', '', 'D079'),
    ('pam4_host_ing_filter_coeffs[1][0]', 244, 2, '<h', IS_INT, '', '', 'D07A'),
    ('pam4_host_ing_filter_coeffs[1][1]', 246, 2, '<h', IS_INT, '', '', 'D07B'),
    ('pam4_host_ing_filter_coeffs[1][2]', 248, 2, '<h', IS_INT, '', '', 'D07C'),
    ('pam4_host_ing_filter_coeffs[2][0]', 250, 2, '<h', IS_INT, '', '', 'D07D'),
    ('pam4_host_ing_filter_coeffs[2][1]', 252, 2, '<h', IS_INT, '', '', 'D07E'),
    ('pam4_host_ing_filter_coeffs[2][2]', 254, 2, '<h', IS_INT, '', '', 'D07F'),
    ('pam4_host_ing_filter_coeffs[3][0]', 256, 2, '<h', IS_INT, '', '', 'D080'),
    ('pam4_host_ing_filter_coeffs[3][1]', 258, 2, '<h', IS_INT, '', '', 'D081'),
    ('pam4_host_ing_filter_coeffs[3][2]', 260, 2, '<h', IS_INT, '', '', 'D082'),
    ('pam4_host_ing_filter_coeffs[4][0]', 262, 2, '<h', IS_INT, '', '', 'D083'),
    ('pam4_host_ing_filter_coeffs[4][1]', 264, 2, '<h', IS_INT, '', '', 'D084'),
    ('pam4_host_ing_filter_coeffs[4][2]', 266, 2, '<h', IS_INT, '', '', 'D085'),
    ('pam4_host_ing_filter_coeffs[5][0]', 268, 2, '<h', IS_INT, '', '', 'D086'),
    ('pam4_host_ing_filter_coeffs[5][1]', 270, 2, '<h', IS_INT, '', '', 'D087'),
    ('pam4_host_ing_filter_coeffs[5][2]', 272, 2, '<h', IS_INT, '', '', 'D088'),
    ('pam4_host_ing_filter_coeffs[6][0]', 274, 2, '<h', IS_INT, '', '', 'D089'),
    ('pam4_host_ing_filter_coeffs[6][1]', 276, 2, '<h', IS_INT, '', '', 'D08A'),
    ('pam4_host_ing_filter_coeffs[6][2]', 278, 2, '<h', IS_INT, '', '', 'D08B'),
    ('pam4_host_ing_filter_coeffs[7][0]', 280, 2, '<h', IS_INT, '', '', 'D08C'),
    ('pam4_host_ing_filter_coeffs[7][1]', 282, 2, '<h', IS_INT, '', '', 'D08D'),
    ('pam4_host_ing_filter_coeffs[7][2]', 284, 2, '<h', IS_INT, '', '', 'D08E'),
    ('frequency[0]', 286, 4, '<i', IS_INT, 'EQ compensation', 'frequency[0]', 'D08F'),
    ('eq_y[0]', 290, 4, '<f', IS_FLOAT, '', 'eq_y[0]', 'D091'),
    ('eq_x[0]', 294, 4, '<f', IS_FLOAT, '', 'eq_x[0]', 'D093'),
    ('frequency[1]', 298, 4, '<i', IS_INT, '', 'frequency[1]', 'D095'),
    ('eq_y[1]', 302, 4, '<f', IS_FLOAT, '', 'eq_y[1]', 'D097'),
    ('eq_x[1]', 306, 4, '<f', IS_FLOAT, '', 'eq_x[1]', 'D099'),
    ('frequency[2]', 310, 4, '<i', IS_INT, '', 'frequency[2]', 'D09B'),
    ('eq_y[2]', 314, 4, '<f', IS_FLOAT, '', 'eq_y[2]', 'D09D'),
    ('eq_x[2]', 318, 4, '<f', IS_FLOAT, '', 'eq_x[2]', 'D09F'),
    ('frequency[3]', 322, 4, '<i', IS_INT, '', 'frequency[3]', 'D0A1'),
    ('eq_y[3]', 326, 4, '<f', IS_FLOAT, '', 'eq_y[3]', 'D0A3'),
    ('eq_x[3]', 330, 4, '<f', IS_FLOAT, '', 'eq_x[3]', 'D0A5'),
    ('frequency[4]', 334, 4, '<i', IS_INT, '', 'frequency[4]', 'D0A7'),
    ('eq_y[4]', 338, 4, '<f', IS_FLOAT, '', 'eq_y[4]', 'D0A9'),
    ('eq_x[4]', 342, 4, '<f', IS_FLOAT, '', 'eq_x[4]', 'D0AB'),
    ('frequency[5]', 346, 4, '<i', IS_INT, '', 'frequency[5]', 'D0AD'),
    ('eq_y[5]', 350, 4, '<f', IS_FLOAT, '', 'eq_y[5]', 'D0AF'),
    ('eq_x[5]', 354, 4, '<f', IS_FLOAT, '', 'eq_x[5]', 'D0B1'),
    ('frequency[6]', 358, 4, '<i', IS_INT, '', 'frequency[6]', 'D0B3'),
    ('eq_y[6]', 362, 4, '<f', IS_FLOAT, '', 'eq_y[6]', 'D0B5'),
    ('eq_x[6]', 366, 4, '<f', IS_FLOAT, '', 'eq_x[6]', 'D0B7'),
    ('frequency[7]', 370, 4, '<i', IS_INT, '', 'frequency[7]', 'D0B9'),
    ('eq_y[7]', 374, 4, '<f', IS_FLOAT, '', 'eq_y[7]', 'D0BB'),
    ('eq_x[7]', 378, 4, '<f', IS_FLOAT, '', 'eq_x[7]', 'D0BD'),
    ('frequency[8]', 382, 4, '<i', IS_INT, '', 'frequency[8]', 'D0BF'),
    ('eq_y[8]', 386, 4, '<f', IS_FLOAT, '', 'eq_y[8]', 'D0C1'),
    ('eq_x[8]', 390, 4, '<f', IS_FLOAT, '', 'eq_x[8]', 'D0C3'),
    ('frequency[9]', 394, 4, '<i', IS_INT, '', 'frequency[9]', 'D0C5'),
    ('eq_y[9]', 398, 4, '<f', IS_FLOAT, '', 'eq_y[9]', 'D0C7'),
    ('eq_x[9]', 402, 4, '<f', IS_FLOAT, '', 'eq_x[9]', 'D0C9'),
    ('frequency[10]', 406, 4, '<i', IS_INT, '', 'frequency[10]', 'D0CB'),
    ('eq_y[10]', 410, 4, '<f', IS_FLOAT, '', 'eq_y[10]', 'D0CD'),
    ('eq_x[10]', 414, 4, '<f', IS_FLOAT, '', 'eq_x[10]', 'D0CF'),
    ('frequency[11]', 418, 4, '<i', IS_INT, '', 'frequency[11]', 'D0D1'),
    ('eq_y[11]', 422, 4, '<f', IS_FLOAT, '', 'eq_y[11]', 'D0D3'),
    ('eq_x[11]', 426, 4, '<f', IS_FLOAT, '', 'eq_x[11]', 'D0D5'),
]

class ConfigurationNew:
    def __init__(self, broker):
        self._b = broker
        self.flash = Flash(self._b)
        self.config = {}  
        if not self.checkParameters(COMMON_PARAMETERS):
            print("COMMON_PARAMETERS has error, please check!")
            sys.exit(1)
        if not self.checkParameters(DSP_CFG_PARAMETERS):
            print("DSP_CFG_PARAMETERS has error, please check!")
            sys.exit(1)

    def checkParameters(self, rows):
        prev_row_offset = 0
        prev_row_bytes = 0
        for i in range(len(rows)):
            curr_row_offset = rows[i][IDX_OFFSET]
            if (prev_row_offset + prev_row_bytes != curr_row_offset):
                return False
            prev_row_offset = rows[i][1]
            prev_row_bytes = rows[i][2]
        return True
    
    def getParametersLength(self, rows):
        bytes = 0
        for row in rows:
            bytes += row[IDX_BLEN]
        return bytes

    def load(self):
        f = self.flash
        stream = f.rb(Flash.CFG_FLAGS_ADDR, 1)
        self.download = struct.unpack('B', stream[0x0:0x1])[0]
        self.config = {}
        self.loadCommon()
        found = False    
        for row in Flash.availModes:
            if self.config['Common']['dsp_mode'] == row[2]:
                found = True
                break
        if not found:
            print('invalid dsp_mode', self.config['Common']['dsp_mode'])
            return False        
        self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)
        return True

    def loadAll(self):
        f = self.flash
        stream = f.rb(Flash.CFG_FLAGS_ADDR, 1)
        self.download = struct.unpack('B', stream[0x0:0x1])[0]
        self.config = {}  
        self.loadCommon()   
        # self.loadOne('200G-QPSK', f.CFG_START_ADDR_200G_QPSK, DSP_CFG_PARAMETERS)
        for row in Flash.availModes:
            self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)

    def loadCommon(self):
        self.loadOne('Common', Flash.CFG_ADDR_COMMON, COMMON_PARAMETERS)

    def saveCommon(self):
        self.saveOne('Common', Flash.CFG_ADDR_COMMON, COMMON_PARAMETERS)

    # def loadOther(self):
    #     if self.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:    
    #         self.loadOne('16QAM-PS', Flash.CFG_START_ADDR_16QAM_PS, DSP_CFG_PARAMETERS) # 200G-16QAM-PS
    #     else:
    #         self.loadOne('200G-QPSK', Flash.CFG_START_ADDR_200G_QPSK, DSP_CFG_PARAMETERS)
            
    def save(self):
        f = self.flash
        self.saveCommon()
        found = False   
        for row in Flash.availModes:
            if self.config['Common']['dsp_mode'] == row[2]:
                found = True
                break
        if not found:
            print('invalid dsp_mode')
            return False
        self.saveOne(row[0], row[1], DSP_CFG_PARAMETERS)
        f.program(Flash.NVR_DATA_FLAG, b'\x5a')
        return True
    
    def loadDefault200G_16QAM(self):
        self.config['200G-16QAM'] = self.config['16QAM-PS'].copy() # 200G-16QAM-PS
        self.config['200G-16QAM']['line_fec'] = 0
        self.config['200G-16QAM']['line_shaping'] = 0

    def loadDefaultZR(self):
        self.config['400ZR'] = self.config['16QAM-PS'].copy() # 200G-16QAM-PS
        self.config['400ZR']['line_fec'] = 4
        self.config['400ZR']['pilot_symbol_separation'] = 0
        self.config['400ZR']['line_shaping'] = 0
        self.config['400ZR']['line_modulation'] = 8
        self.config['400ZR']['bcd_mode'] = 2400
        self.config['400ZR']['ltx_osr'] = 0
        self.config['400ZR']['lrx_osr'] = 2
        self.config['400ZR']['signal_type_0'] = 4
        self.config['400ZR']['signal_type_1'] = 4
        self.config['400ZR']['signal_type_2'] = 4
        self.config['400ZR']['signal_type_3'] = 4
        self.config['400ZR']['line_mapping_0'] = 0
        self.config['400ZR']['line_mapping_1'] = 0
        self.config['400ZR']['line_mapping_2'] = 0
        self.config['400ZR']['line_mapping_3'] = 0
        self.config['400ZR']['lane0_hi_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane1_hq_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane2_vi_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane3_vq_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane0_hi_skew'] = int(0 * 512)
        self.config['400ZR']['lane1_hq_skew'] = int(-0.11 * 512)
        self.config['400ZR']['lane2_vi_skew'] = int(-0.37 * 512)
        self.config['400ZR']['lane3_vq_skew'] = int(-0.54 * 512)
        self.config['400ZR']['polarization_h_skew_phase_i'] = -4
        self.config['400ZR']['polarization_v_skew_phase_i'] = 9
        self.config['400ZR']['lane0_hi_coefficients_28'] = -12
        self.config['400ZR']['lane0_hi_coefficients_29'] = 89
        self.config['400ZR']['lane0_hi_coefficients_30'] = -12
        self.config['400ZR']['lane1_hq_coefficients_28'] = -12
        self.config['400ZR']['lane1_hq_coefficients_29'] = 89
        self.config['400ZR']['lane1_hq_coefficients_30'] = -12
        self.config['400ZR']['lane2_vi_coefficients_28'] = -12
        self.config['400ZR']['lane2_vi_coefficients_29'] = 89
        self.config['400ZR']['lane2_vi_coefficients_30'] = -12
        self.config['400ZR']['lane3_vq_coefficients_28'] = -12
        self.config['400ZR']['lane3_vq_coefficients_29'] = 89
        self.config['400ZR']['lane3_vq_coefficients_30'] = -12
        self.config['400ZR']['avs_ratio'] = 15
        
    def saveAll(self):
        f = self.flash
        self.saveCommon()   
        for row in Flash.availModes:
            self.saveOne(row[0], row[1], DSP_CFG_PARAMETERS)             
        f.program(Flash.NVR_DATA_FLAG, b'\x5a')

    # self.loadOne('Common', Flash.CFG_ADDR_COMMON, COMMON_PARAMETERS)
    """
        config['Common'] = {item1: value1, item2: value2, ...}
    """
    def loadOne(self, title, startAddr, entries):
        self.config[title] = {}
        f = self.flash
        entryBytesCount = self.getParametersLength(entries)
        print("{},len = {}".format(title, entryBytesCount))
        self.raw_data = f.rb(startAddr, entryBytesCount)
        self.config[title] = {}
        for entry in entries:
            # self.config[title][entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0]
            self.config[title][entry[IDX_NAME]] = struct.unpack(entry[IDX_PACK_CODE], self.raw_data[entry[IDX_OFFSET]:entry[IDX_OFFSET] + entry[IDX_BLEN]])[0]
            print("{} : {}".format(entry[IDX_NAME], self.config[title][entry[IDX_NAME]]))
            # multiply = pow(10, entry[5])
            # if entry[5] == IS_INT:
            #     self.config[title][entry[0]] = int(struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0] / multiply)
            # else:
            #     self.config[title][entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0] / multiply


    def saveOne(self, title, startAddr, entries):
        f = self.flash
        self.save_data = bytearray()
        for entry in entries[1:]:
            multiply = pow(10, entry[5])               
            # print(entry[0], self.config[title][entry[0]], multiply)    
            self.save_data += struct.pack(entry[3], int(self.config[title][entry[0]] * multiply))        
        self.save_data = insertCrc32Ahead(self.save_data) 
        f.erase_sector_4k(startAddr)
        f.program(startAddr, self.save_data)
    
    def loadOneByTitle(self, title):  # loadOneByTitle('16QAM-PS')
        found = False   
        for row in Flash.availModes:
            if row[0] == title:
                found = True
                break
        if not found:
            print('invalid title')
            return False
        self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)

    def exportOne(self, wb, title, entries):
        ws = wb.create_sheet(title)
        ws.column_dimensions['A'].width = 30   # pre comment
        ws.column_dimensions['B'].width = 30   # name     
        ws.column_dimensions['C'].width = 5    # bytes len
        ws.column_dimensions['D'].width = 20   # value
        ws.column_dimensions['E'].width = 10   # data_type
        ws.column_dimensions['F'].width = 40   # post comment
        ws.column_dimensions['G'].width = 10   # Regs
        # insert Header
        ws.cell(1, 1, "Pre_Comment")  # pre comment
        ws.cell(1, 2, "Name")  # name
        ws.cell(1, 3, "Len")  # bytes len
        ws.cell(1, 4, "Value")  # value
        ws.cell(1, 5, "DataType(0:INT,1:FLOAT16,2:DOUBLE)")  # data_type
        ws.cell(1, 6, "Notes")  # Notes
        ws.cell(1, 7, "Regs")
        i = 2
        for entry in entries[1:]:                               # skip crc
            ws.cell(i, 1, entry[IDX_API])                       # pre comment
            ws.cell(i, 2, entry[IDX_NAME])                      # name
            ws.cell(i, 3, entry[IDX_BLEN])                      # bytes len
            ws.cell(i, 4, self.config[title][entry[IDX_NAME]])  # raw value
            ws.cell(i, 5, entry[IDX_TYPE])                      # data_type
            ws.cell(i, 6, entry[IDX_NOTES])                     # Notes
            ws.cell(i, 7, entry[IDX_Regs])                      # Regs
            i += 1
    
    def exportAll(self, filename='demo.xlsx'):
        self.loadAll()
        from openpyxl import load_workbook 
        from openpyxl import Workbook
        wb = Workbook()        
        self.exportOne(wb, 'Common', COMMON_PARAMETERS)
        for row in Flash.availModes:
            self.exportOne(wb, row[0], DSP_CFG_PARAMETERS)        
        wb.save(filename)

        print('exportAll', os.path.abspath(filename))
        # because openpyxl does not evalute the formula, so just use MS EXCEL to calculate the formula(open and save) 
        # https://groups.google.com/forum/#!topic/openpyxl-users/TWbBZjLj8Q0
        import win32com.client
        xlApp = win32com.client.Dispatch('Excel.Application')
        # xlBook = xlApp.Workbooks.Open(r'C:\hbhe\project\zte\Python\xxx.xlsx', ReadOnly = False)
        xlBook = xlApp.Workbooks.Open(os.path.abspath(filename), ReadOnly = False)
        xlBook.Save()
        xlApp.quit()

    def export(self, filename='demo.xlsx'):
        self.exportAll(filename)
