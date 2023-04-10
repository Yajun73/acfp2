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
import datetime
sys.path.append("..")

from .broker import Broker
from .flash import Flash
from .version import Version
from .canopus import Canopus
import math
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
IDX_Sign_Type = 8

DSP_CFG_PARAMETERS = [
    ('crc32_other', 0, 4, '<I', IS_INT, '', '', '', 0),
    ('hrx_mapping_0', 4, 2, '<h', IS_INT, 'SetHostBallMap', '', 'D402', 1),
    ('hrx_mapping_1', 6, 2, '<h', IS_INT, '', '', 'D403', 1),
    ('hrx_mapping_2', 8, 2, '<h', IS_INT, '', '', 'D404', 1),
    ('hrx_mapping_3', 10, 2, '<h', IS_INT, '', '', 'D405', 1),
    ('htx_mapping_0', 12, 2, '<h', IS_INT, '', '', 'D406', 1),
    ('htx_mapping_1', 14, 2, '<h', IS_INT, '', '', 'D407', 1),
    ('htx_mapping_2', 16, 2, '<h', IS_INT, '', '', 'D408', 1),
    ('htx_mapping_3', 18, 2, '<h', IS_INT, '', '', 'D409', 1),
    ('path', 20, 2, '<h', IS_INT, 'SetTransceiverMode', '', 'D40A', 1),
    ('line_fec', 22, 2, '<h', IS_INT, '', '', 'D40B', 1),
    ('pilot_symbol_separation', 24, 2, '<h', IS_INT, '', 'Only Canopus', 'D40C', 1),
    ('line_shaping', 26, 2, '<h', IS_INT, '', 'Only Canopus', 'D40D', 1),
    ('line_modulation', 28, 2, '<h', IS_INT, '', '4:QPSK, 6:QAM8, 8: QAM16', 'D40E', 1),
    ('bcd_mode', 30, 4, '<I', IS_INT, '', 'unit:ps/nm', 'D40F', 0),
    ('ltx_osr', 34, 2, '<h', IS_INT, '', '1:highsr  0/2: lowsr', 'D411', 1),
    ('lrx_osr', 36, 2, '<h', IS_INT, '', '', 'D412', 1),
    ('reference_clock', 38, 4, '<i', IS_INT, '', '', 'D413', 1),
    ('signal_type_0', 42, 2, '<h', IS_INT, '', '', 'D415', 1),
    ('signal_type_1', 44, 2, '<h', IS_INT, '', '', 'D416', 1),
    ('signal_type_2', 46, 2, '<h', IS_INT, '', '', 'D417', 1),
    ('signal_type_3', 48, 2, '<h', IS_INT, '', '', 'D418', 1),
    ('line_mapping_0', 50, 2, '<h', IS_INT, '', '', 'D419', 1),
    ('line_mapping_1', 52, 2, '<h', IS_INT, '', '', 'D41A', 1),
    ('line_mapping_2', 54, 2, '<h', IS_INT, '', '', 'D41B', 1),
    ('line_mapping_3', 56, 2, '<h', IS_INT, '', '', 'D41C', 1),
    ('host_modulation', 58, 2, '<h', IS_INT, '', '0:PAM4, 1:NRZ', 'D41D', 1),
    ('host_engress_lane_polarity', 60, 2, '<h', IS_INT, 'SetHostEgressLanePolarity', '', 'D41E', 1),
    ('host_ingress_lane_polarity', 62, 2, '<h', IS_INT, 'SetHostIngressLanePolarity', '', 'D41F', 1),
    ('rxLosSrc', 64, 2, '<h', IS_INT, 'Rx los threshold', ' 0:RX_MPD_ADC , 1: PI_XI', 'D420', 1),
    ('rxLosAssert', 66, 4, '<f', IS_FLOAT, '', '', 'D421', 1),
    ('rxLosDeassert', 70, 4, '<f', IS_FLOAT, '', '', 'D423', 1),
    ('temp_K ', 74, 8, '<d', IS_DOUBLE, 'Case Temp', '', 'D425', 1),
    ('temp_B', 82, 8, '<d', IS_DOUBLE, '', '', 'D429', 1),
    ('roll_off_factor', 90, 2, '<h', IS_INT, 'SetLineEgressHighSrPulseShaping', '', 'D42D', 1),
    ('pulse_shaping_filter', 92, 2, '<h', IS_INT, '', '', 'D42E', 1),
    ('lane_amp_atte', 94, 4, '<i', IS_INT, 'SetLineEgressHighSrLaneAmplitude SetLineEgressLowSrLaneAttenuation',
     'factor = Val/65535/2, 4xLane', 'D42F', 1),
    ('lane_skew[0]', 98, 2, '<h', IS_INT, 'SetLineEgressHighSrLaneSkew SetLineEgressLowSrLaneSkew',
     'HighSr:Skew_float = Val/192&0xFFFF, LowSr:Skew_float = Val/512&0xFFFF', 'D431', 1),
    ('lane_skew[1]', 100, 2, '<h', IS_INT, '', '', 'D432', 1),
    ('lane_skew[2]', 102, 2, '<h', IS_INT, '', '', 'D433', 1),
    ('lane_skew[3]', 104, 2, '<h', IS_INT, '', '', 'D434', 1),
    ('high26_low0_coeff', 106, 2, '<h', IS_INT, 'SetLineEgressHighSrPreEmphasis SetLineEgressLowSrFilterCoefficients',
     'HighSr:Val = Val&0xFF, LowSr:Val= Val&0x1FF, HighSr_Tap[26]/LowSr_Tap[0]', 'D435', 1),
    ('high27_low1_coeff', 108, 2, '<h', IS_INT, '', 'HighSr_Tap[27]/LowSr_Tap[1]', 'D436', 1),
    ('high28_low2_coeff', 110, 2, '<h', IS_INT, '', 'HighSr_Tap[28]/LowSr_Tap[2]', 'D437', 1),
    ('high29_low3_coeff', 112, 2, '<h', IS_INT, '', 'HighSr_Tap[29]/LowSr_Tap[3]', 'D438', 1),
    ('high30_low4_coeff', 114, 2, '<h', IS_INT, '', 'HighSr_Tap[30]/LowSr_Tap[4]', 'D439', 1),
    ('high31_low5_coeff', 116, 2, '<h', IS_INT, '', 'HighSr_Tap[31]/LowSr_Tap[5]', 'D43A', 1),
    ('high32_low6_coeff', 118, 2, '<h', IS_INT, '', 'HighSr_Tap[32]/LowSr_Tap[6]', 'D43B', 1),
    ('polarization_h_skew', 120, 2, '<h', IS_INT, 'SetLineIngressSkew', 'polarization_H', 'D43C', 1),
    ('polarization_v_skew', 122, 2, '<h', IS_INT, '', 'polarization_V', 'D43D', 1),
    ('signal_reference', 124, 2, '<h', IS_INT, 'SetLineIngressAgcConfig', '4xLane', 'D43E', 1),
    ('Gain0', 126, 2, '<h', IS_INT, 'CDM Driver', '', 'D43F', 1),
    ('Gain1', 128, 2, '<h', IS_INT, '', '', 'D440', 1),
    ('Gain2', 130, 2, '<h', IS_INT, '', '', 'D441', 1),
    ('Gain3', 132, 2, '<h', IS_INT, '', '', 'D442', 1),
    ('PeakingDetector0', 134, 2, '<h', IS_INT, '', '', 'D443', 1),
    ('PeakingDetector1', 136, 2, '<h', IS_INT, '', '', 'D444', 1),
    ('PeakingDetector2', 138, 2, '<h', IS_INT, '', '', 'D445', 1),
    ('PeakingDetector3', 140, 2, '<h', IS_INT, '', '', 'D446', 1),
    ('PeakControl', 142, 2, '<h', IS_INT, '', '', 'D447', 1),
    ('VDR_Bias_Vol', 144, 4, '<f', IS_FLOAT, '', '*1000, Vol = 5.03 - 4V_DRV_DAC', 'D448', 1),
    ('tecTargetTemp', 148, 2, '<h', IS_INT, '', 'Celsius', 'D44A', 1),
    ('vga', 150, 2, '<h', IS_INT, '', '', 'D44B', 1),
    ('TxPowerTargetDefault', 152, 4, '<f', IS_FLOAT, '', 'dBm', 'D44C', 1),
    ('default_ph_xi_dac', 156, 4, '<f', IS_FLOAT, '', 'V', 'D44E', 1),
    ('default_ph_xq_dac', 160, 4, '<f', IS_FLOAT, '', 'V', 'D450', 1),
    ('default_ph_xp_dac', 164, 4, '<f', IS_FLOAT, '', 'V', 'D452', 1),
    ('default_ph_yi_dac', 168, 4, '<f', IS_FLOAT, '', 'V', 'D454', 1),
    ('default_ph_yq_dac', 172, 4, '<f', IS_FLOAT, '', 'V', 'D456', 1),
    ('default_ph_yp_dac', 176, 4, '<f', IS_FLOAT, '', 'V', 'D458', 1),
    ('TIA_OA_XI', 180, 4, '<f', IS_FLOAT, '', '*V', 'D45A', 1),
    ('TIA_OA_XQ', 184, 4, '<f', IS_FLOAT, '', '*V', 'D45C', 1),
    ('TIA_OA_YI', 188, 4, '<f', IS_FLOAT, '', '*V', 'D45E', 1),
    ('TIA_OA_YQ', 192, 4, '<f', IS_FLOAT, '', '*V', 'D460', 1),
    ('TIA_Peaking_XI', 196, 4, '<f', IS_FLOAT, '', '*V', 'D462', 1),
    ('TIA_Peaking_XQ', 200, 4, '<f', IS_FLOAT, '', '*V', 'D464', 1),
    ('TIA_Peaking_YI', 204, 4, '<f', IS_FLOAT, '', '*V', 'D466', 1),
    ('TIA_Peaking_YQ', 208, 4, '<f', IS_FLOAT, '', '*V', 'D468', 1),
    ('TIA_GA_Min', 212, 4, '<f', IS_FLOAT, '', '*V', 'D46A', 1),
    ('TIA_GA_Max', 216, 4, '<f', IS_FLOAT, '', '*V', 'D46C', 1),
    ('avs_ratio', 220, 2, '<h', IS_INT, '', '(/10)%', 'D46E', 1),
    ('gc_x6Param', 222, 8, '<d', IS_DOUBLE, 'Siop polynomial fit coeff', '', 'D46F', 1),
    ('gc_x5Param', 230, 8, '<d', IS_DOUBLE, '', '', 'D473', 1),
    ('gc_x4Param', 238, 8, '<d', IS_DOUBLE, '', '', 'D477', 1),
    ('gc_x3Param', 246, 8, '<d', IS_DOUBLE, '', '', 'D47B', 1),
    ('gc_x2Param', 254, 8, '<d', IS_DOUBLE, '', '', 'D47F', 1),
    ('gc_x1Param', 262, 8, '<d', IS_DOUBLE, '', '', 'D483', 1),
    ('gc_x0Param', 270, 8, '<d', IS_DOUBLE, '', '', 'D487', 1),
    ('rxvoa_att_0', 278, 4, '<f', IS_FLOAT, 'Rx VOA Loop', '*dB', 'D48B', 1),
    ('rxvoa_att_1', 282, 4, '<f', IS_FLOAT, '', '*dB', 'D48D', 1),
    ('rxvoa_att_2', 286, 4, '<f', IS_FLOAT, '', '*dB', 'D48F', 1),
    ('rxvoa_att_3', 290, 4, '<f', IS_FLOAT, '', '*dB', 'D491', 1),
    ('rxvoa_att_4', 294, 4, '<f', IS_FLOAT, '', '*dB', 'D493', 1),
    ('rxvoa_att_5', 298, 4, '<f', IS_FLOAT, '', '*dB', 'D495', 1),
    ('rxvoa_att_6', 302, 4, '<f', IS_FLOAT, '', '*dB', 'D497', 1),
    ('rxvoa_vol_0', 306, 4, '<f', IS_FLOAT, '', '*V', 'D499', 1),
    ('rxvoa_vol_1', 310, 4, '<f', IS_FLOAT, '', '*V', 'D49B', 1),
    ('rxvoa_vol_2', 314, 4, '<f', IS_FLOAT, '', '*V', 'D49D', 1),
    ('rxvoa_vol_3', 318, 4, '<f', IS_FLOAT, '', '*V', 'D49F', 1),
    ('rxvoa_vol_4', 322, 4, '<f', IS_FLOAT, '', '*V', 'D4A1', 1),
    ('rxvoa_vol_5', 326, 4, '<f', IS_FLOAT, '', '*V', 'D4A3', 1),
    ('rxvoa_vol_6', 330, 4, '<f', IS_FLOAT, '', '*V, rxvoa turn on voltage', 'D4A5', 1),
    ('rxvoa_siop_target', 334, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A7', 1),
    ('siop_high_alarm', 338, 4, '<f', IS_FLOAT, '', 'dBm', 'D4A9', 1),
    ('siop_high_warning', 342, 4, '<f', IS_FLOAT, '', 'dBm', 'D4AB', 1),
    ('siop_low_warning', 346, 4, '<f', IS_FLOAT, '', 'dBm', 'D4AD', 1),
    ('siop_low_alarm', 350, 4, '<f', IS_FLOAT, '', 'dBm', 'D4AF', 1),
    ('trace_tone_enable', 354, 2, '<h', IS_INT, 'trace_tone_ctrl', '', 'D4B1', 1),
    ('mi_mode_sel', 356, 2, '<h', IS_INT, '', '', 'D4B2', 1),
    ('mi_loop_enable', 358, 2, '<h', IS_INT, '', '', 'D4B3', 1),
    ('mi_target', 360, 2, '<h', IS_INT, '', '', 'D4B4', 1),
    ('mi_target_error', 362, 2, '<h', IS_INT, '', '', 'D4B5', 1),
    ('mi_coeff_k_5', 364, 8, '<d', IS_DOUBLE, '', '', 'D4B6', 1),
    ('mi_coeff_b_5', 372, 8, '<d', IS_DOUBLE, '', '', 'D4BA', 1),
    ('mi_coeff_k_10', 380, 8, '<d', IS_DOUBLE, '', '', 'D4BE', 1),
    ('mi_coeff_b_10', 388, 8, '<d', IS_DOUBLE, '', '', 'D4C2', 1),
    ('num_of_SIOP_re', 396, 2, '<h', IS_INT, 'OSNR Monitor by MSE', 'num of valid siop reference, (0: disable)', 'D4C6',
     1),
    ('siop_re[0]', 398, 4, '<f', IS_FLOAT, '', '', 'D4C7', 1),
    ('mse_x4param[0]', 402, 8, '<d', IS_DOUBLE, '', '', 'D4C9', 1),
    ('mse_x3param[0]', 410, 8, '<d', IS_DOUBLE, '', '', 'D4CD', 1),
    ('mse_x2param[0]', 418, 8, '<d', IS_DOUBLE, '', '', 'D4D1', 1),
    ('mse_x1param[0]', 426, 8, '<d', IS_DOUBLE, '', '', 'D4D5', 1),
    ('mse_x0param[0]', 434, 8, '<d', IS_DOUBLE, '', '', 'D4D9', 1),
    ('siop_re[1]', 442, 4, '<f', IS_FLOAT, '', '', 'D4DD', 1),
    ('mse_x4param[1]', 446, 8, '<d', IS_DOUBLE, '', '', 'D4DF', 1),
    ('mse_x3param[1]', 454, 8, '<d', IS_DOUBLE, '', '', 'D4E3', 1),
    ('mse_x2param[1]', 462, 8, '<d', IS_DOUBLE, '', '', 'D4E7', 1),
    ('mse_x1param[1]', 470, 8, '<d', IS_DOUBLE, '', '', 'D4EB', 1),
    ('mse_x0param[1]', 478, 8, '<d', IS_DOUBLE, '', '', 'D4EF', 1),
    ('siop_re[2]', 486, 4, '<f', IS_FLOAT, '', '', 'D4F3', 1),
    ('mse_x4param[2]', 490, 8, '<d', IS_DOUBLE, '', '', 'D4F5', 1),
    ('mse_x3param[2]', 498, 8, '<d', IS_DOUBLE, '', '', 'D4F9', 1),
    ('mse_x2param[2]', 506, 8, '<d', IS_DOUBLE, '', '', 'D4FD', 1),
    ('mse_x1param[2]', 514, 8, '<d', IS_DOUBLE, '', '', 'D501', 1),
    ('mse_x0param[2]', 522, 8, '<d', IS_DOUBLE, '', '', 'D505', 1),
    ('siop_re[3]', 530, 4, '<f', IS_FLOAT, '', '', 'D509', 1),
    ('mse_x4param[3]', 534, 8, '<d', IS_DOUBLE, '', '', 'D50B', 1),
    ('mse_x3param[3]', 542, 8, '<d', IS_DOUBLE, '', '', 'D50F', 1),
    ('mse_x2param[3]', 550, 8, '<d', IS_DOUBLE, '', '', 'D513', 1),
    ('mse_x1param[3]', 558, 8, '<d', IS_DOUBLE, '', '', 'D517', 1),
    ('mse_x0param[3]', 566, 8, '<d', IS_DOUBLE, '', '', 'D51B', 1),
    ('default current', 574, 2, '<h', IS_INT, 'SOA', 'mA', 'D51F', 1),
    ('soa_fit_coeff_A2', 576, 8, '<d', IS_DOUBLE, '', '', 'D520', 1),
    ('soa_fit_coeff_A1', 584, 8, '<d', IS_DOUBLE, '', '', 'D524', 1),
    ('soa_fit_coeff_A0', 592, 8, '<d', IS_DOUBLE, '', '', 'D528', 1),
    ('osnr_cali_type', 600, 2, '<h', IS_INT, 'OSNR Cali Type', '0/-1: MSE, 1: EVM', 'D52C', 1),
    ('vga_parent', 602, 2, '<h', IS_INT, 'ABC Cali', 'parent phase vga', 'D52D', 1),
    ('demodCalcFactor_child', 604, 4, '<f', IS_FLOAT, '', '', 'D52E', 1),
    ('demodCalcFactor_parent', 608, 4, '<f', IS_FLOAT, '', '', 'D530', 1),
    ('en_rms_loop_ctrl', 612, 2, '<h', IS_INT, 'OA_RMS_LOOP_CTRL', '0/-1:OA ctrl based on ICR PI, 1:based on dsp rms',
     'D532', 1),
    ('rms_target_dval_XI_vq', 614, 2, '<H', IS_INT, '', 'DSP XI(vq) rms dval target', 'D533', 0),
    ('rms_target_dval_XQ_vi', 616, 2, '<H', IS_INT, '', 'DSP XQ(vi) rms dval target', 'D534', 0),
    ('rms_target_dval_YI_hq', 618, 2, '<H', IS_INT, '', 'DSP YI(hq) rms dval target', 'D535', 0),
    ('rms_target_dval_YQ_hi', 620, 2, '<H', IS_INT, '', 'DSP YQ(hi) rms dval target', 'D536', 0),
    ('rms_tar_dval_offset_XI_vq', 622, 2, '<H', IS_INT, '', 'rms control dval target offset for XI(vq) ', 'D537', 0),
    ('rms_tar_dval_offset_XQ_vi', 624, 2, '<H', IS_INT, '', 'rms control dval target offset for XQ(vi)', 'D538', 0),
    ('rms_tar_dval_offset_YI_hq', 626, 2, '<H', IS_INT, '', 'rms control dval target offset for YI(hq) ', 'D539', 0),
    ('rms_tar_dval_offset_YQ_hi', 628, 2, '<H', IS_INT, '', 'rms control dval target offset for YQ(hi) ', 'D53A', 0),
    ('en_pdl_calib', 630, 2, '<h', IS_INT, 'PDL_calibration', '0/-1: disable calib, 1:enable', 'D53B', 1),
    ('pdl_k', 632, 4, '<f', IS_FLOAT, '', '', 'D53C', 1),
    ('pdl_b', 636, 4, '<f', IS_FLOAT, '', 'unit:0.1dB', 'D53E', 1),
    ('en_sop_calib', 640, 2, '<h', IS_INT, 'SOP_calibration', '0/-1: disable calib, 1:enable', 'D540', 1),
    ('sop_k', 642, 4, '<f', IS_FLOAT, '', '', 'D541', 1),
    ('sop_b', 646, 4, '<f', IS_FLOAT, '', 'U16.4, unit:kHz', 'D543', 1),
    ('evm_src', 650, 2, '<h', IS_INT, 'OSNR_EVM_Source_select',
     '0/-1(default): GetLineOpticalChannelMonitorsAll, 1:GetLineIngressDspStatus, evm source for ONSR calib', 'D545',
     1),

]

COMMON_PARAMETERS = [
    ('crc32_common', 0, 4, '<I', IS_INT, '', '', '', 0),
    ('cfg_version', 4, 4, '<I', IS_INT, '', 'Configure Table Version, 1: init, 2:add 300G 16QAMps', 'D002', 0),
    ('dsp_mode', 8, 2, '<h', IS_INT, 'Default_DSP_WorkMode',
     'Canopus(bit3:0): 0: 200G-QPSK HP, 1: 200G-16QAMps, 2: 400G-16QAM-SDFEC, 3: 400G-16QAMps-67Gbd, 4: 400G-16QAMps-69Gbd, 5: 400G-16QAM-ZR_400GE, 6: 400G-16QAM-ZR_4x100GE, 7: 300G_16QAMps; Deneb(bit7:4): 16: 400G-16QAM ZR, 17: 100G-QPSK OpenZR+, 18: 200G-QPSK OpenZR+, 19: 300G-8QAM OpenZR+, 20: 400G-16QAM OpenZR+, 21: 100G-QPSK OpenRoadm, 22: 200G-16QAM OpenRoadm, 23: 200G-QPSK OpenRoadm, 24: 300G-8QAM OpenRoadm, 25: 400G-16QAM OpenRoadm',
     'D004', 1),
    ('dsp_type', 10, 2, '<h', IS_INT, 'DSP Type', '0: Canopus 1: Deneb', 'D005', 1),
    ('dsp_version_id', 12, 2, '<h', IS_INT, '', '1: S01, 2: S02', 'D006', 1),
    ('txK', 14, 8, '<d', IS_DOUBLE, 'TX MPD linefit coeffs', 'TX_MPD_K', 'D007', 1),
    ('txB', 22, 8, '<d', IS_DOUBLE, '', 'TX_MPD_B', 'D00B', 1),
    ('rxK', 30, 8, '<d', IS_DOUBLE, 'RX MPD linefit coeffs', 'RX_MPD_K', 'D00F', 1),
    ('rxB', 38, 8, '<d', IS_DOUBLE, '', 'RX_MPD_B', 'D013', 1),
    ('tx_pwr_c_casetemp[0]', 46, 4, '<f', IS_FLOAT, 'TxRx Power Power Temp Compesation',
     'TxPowerCompesation_CaseTemp_0 (Celsius)', 'D017', 1),
    ('tx_pwr_c_casetemp[1]', 50, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_CaseTemp_1 (Celsius)', 'D019', 1),
    ('tx_pwr_c_casetemp[2]', 54, 4, '<f', IS_FLOAT, '', 'TxPowerCompesation_CaseTemp_2 (Celsius)', 'D01B', 1),
    ('tx_pwr_temp_c_en', 58, 2, '<h', IS_INT, '', 'TxPowerTempCompesation Enable(1),Disable(0/-1)', 'D01D', 1),
    ('tx_pwr_offset_temp[0]', 60, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at Temp 0, Chan 1', 'D01E', 1),
    ('tx_pwr_offset_temp[1]', 64, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at Temp 1, Chan 1', 'D020', 1),
    ('tx_pwr_offset_temp[2]', 68, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at Temp 2, Chan 1', 'D022', 1),
    ('rx_pwr_c_en', 72, 2, '<h', IS_INT, '', 'RxPowerCompesation_enable', 'D024', 1),
    ('rx_pwr_c_ddmpower[0]', 74, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_0', 'D025', 1),
    ('rx_pwr_c_ddmpower[1]', 78, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_1 ', 'D027', 1),
    ('rx_pwr_c_ddmpower[2]', 82, 4, '<f', IS_FLOAT, '', 'RxPowerCompesation_DDMPower_2  ', 'D029', 1),
    ('vccK', 86, 8, '<d', IS_DOUBLE, 'VCC linefit coeffs', 'VCC_K', 'D02B', 1),
    ('vccB', 94, 8, '<d', IS_DOUBLE, '', 'VCC_B', 'D02F', 1),
    ('txVoa_vmin', 102, 4, '<f', IS_FLOAT, 'Tx VOA Att sweep', 'TX VOA  VOL MIN      (V)', 'D033', 1),
    ('txVoa_v[0]', 106, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 0      (V)', 'D035', 1),
    ('txVoa_v[1]', 110, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 1      (V)', 'D037', 1),
    ('txVoa_v[2]', 114, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 2      (V)', 'D039', 1),
    ('txVoa_v[3]', 118, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 3      (V)', 'D03B', 1),
    ('txVoa_v[4]', 122, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL 4      (V)', 'D03D', 1),
    ('txVoa_vmax', 126, 4, '<f', IS_FLOAT, '', 'TX VOA  VOL MAX(shutdown)      (V)', 'D03F', 1),
    ('txVoa_amin', 130, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  MIN       (dB)', 'D041', 1),
    ('txVoa_a[0]', 134, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  0       (dB)', 'D043', 1),
    ('txVoa_a[1]', 138, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  1       (dB)', 'D045', 1),
    ('txVoa_a[2]', 142, 4, '<f', IS_FLOAT, '                             ', 'TX VOA ATT  2       (dB)', 'D047', 1),
    ('txVoa_a[3]', 146, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  3       (dB)', 'D049', 1),
    ('txVoa_a[4]', 150, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  4       (dB)', 'D04B', 1),
    ('txVoa_amax', 154, 4, '<f', IS_FLOAT, '', 'TX VOA ATT  MAX       (dB)', 'D04D', 1),
    ('vb_K', 158, 8, '<d', IS_DOUBLE, 'VB', 'vb_K', 'D04F', 1),
    ('vb_B', 166, 8, '<d', IS_DOUBLE, '', 'vb_B', 'D053', 1),
    ('temp_protect_en', 174, 2, '<h', IS_INT, 'Temperature protect', '', 'D057', 1),
    ('max_dsp_junction_temp', 176, 2, '<h', IS_INT, '', '', 'D058', 1),
    ('max_laser_case_temp', 178, 2, '<h', IS_INT, '', '', 'D059', 1),
    ('max_module_case_temp', 180, 2, '<h', IS_INT, '', '', 'D05A', 1),
    ('nrz_low_eye', 182, 2, '<H', IS_INT, 'SetHostIngressFilterCoefficients_NRZ', 'low_eye', 'D05B', 0),
    ('nrz_high_eye', 184, 2, '<H', IS_INT, '', 'high_eye', 'D05C', 0),
    ('nrz_host_ing_filter_coeffs[0][0]', 186, 2, '<h', IS_INT, '', '', 'D05D', 1),
    ('nrz_host_ing_filter_coeffs[0][1]', 188, 2, '<h', IS_INT, '', '', 'D05E', 1),
    ('nrz_host_ing_filter_coeffs[0][2]', 190, 2, '<h', IS_INT, '', '', 'D05F', 1),
    ('nrz_host_ing_filter_coeffs[1][0]', 192, 2, '<h', IS_INT, '', '', 'D060', 1),
    ('nrz_host_ing_filter_coeffs[1][1]', 194, 2, '<h', IS_INT, '', '', 'D061', 1),
    ('nrz_host_ing_filter_coeffs[1][2]', 196, 2, '<h', IS_INT, '', '', 'D062', 1),
    ('nrz_host_ing_filter_coeffs[2][0]', 198, 2, '<h', IS_INT, '', '', 'D063', 1),
    ('nrz_host_ing_filter_coeffs[2][1]', 200, 2, '<h', IS_INT, '', '', 'D064', 1),
    ('nrz_host_ing_filter_coeffs[2][2]', 202, 2, '<h', IS_INT, '', '', 'D065', 1),
    ('nrz_host_ing_filter_coeffs[3][0]', 204, 2, '<h', IS_INT, '', '', 'D066', 1),
    ('nrz_host_ing_filter_coeffs[3][1]', 206, 2, '<h', IS_INT, '', '', 'D067', 1),
    ('nrz_host_ing_filter_coeffs[3][2]', 208, 2, '<h', IS_INT, '', '', 'D068', 1),
    ('nrz_host_ing_filter_coeffs[4][0]', 210, 2, '<h', IS_INT, '', '', 'D069', 1),
    ('nrz_host_ing_filter_coeffs[4][1]', 212, 2, '<h', IS_INT, '', '', 'D06A', 1),
    ('nrz_host_ing_filter_coeffs[4][2]', 214, 2, '<h', IS_INT, '', '', 'D06B', 1),
    ('nrz_host_ing_filter_coeffs[5][0]', 216, 2, '<h', IS_INT, '', '', 'D06C', 1),
    ('nrz_host_ing_filter_coeffs[5][1]', 218, 2, '<h', IS_INT, '', '', 'D06D', 1),
    ('nrz_host_ing_filter_coeffs[5][2]', 220, 2, '<h', IS_INT, '', '', 'D06E', 1),
    ('nrz_host_ing_filter_coeffs[6][0]', 222, 2, '<h', IS_INT, '', '', 'D06F', 1),
    ('nrz_host_ing_filter_coeffs[6][1]', 224, 2, '<h', IS_INT, '', '', 'D070', 1),
    ('nrz_host_ing_filter_coeffs[6][2]', 226, 2, '<h', IS_INT, '', '', 'D071', 1),
    ('nrz_host_ing_filter_coeffs[7][0]', 228, 2, '<h', IS_INT, '', '', 'D072', 1),
    ('nrz_host_ing_filter_coeffs[7][1]', 230, 2, '<h', IS_INT, '', '', 'D073', 1),
    ('nrz_host_ing_filter_coeffs[7][2]', 232, 2, '<h', IS_INT, '', '', 'D074', 1),
    ('pam4_low_eye', 234, 2, '<H', IS_INT, 'SetHostIngressFilterCoefficients_PAM4', '', 'D075', 0),
    ('pam4_high_eye', 236, 2, '<H', IS_INT, '', '', 'D076', 0),
    ('pam4_host_ing_filter_coeffs[0][0]', 238, 2, '<h', IS_INT, '', '', 'D077', 1),
    ('pam4_host_ing_filter_coeffs[0][1]', 240, 2, '<h', IS_INT, '', '', 'D078', 1),
    ('pam4_host_ing_filter_coeffs[0][2]', 242, 2, '<h', IS_INT, '', '', 'D079', 1),
    ('pam4_host_ing_filter_coeffs[1][0]', 244, 2, '<h', IS_INT, '', '', 'D07A', 1),
    ('pam4_host_ing_filter_coeffs[1][1]', 246, 2, '<h', IS_INT, '', '', 'D07B', 1),
    ('pam4_host_ing_filter_coeffs[1][2]', 248, 2, '<h', IS_INT, '', '', 'D07C', 1),
    ('pam4_host_ing_filter_coeffs[2][0]', 250, 2, '<h', IS_INT, '', '', 'D07D', 1),
    ('pam4_host_ing_filter_coeffs[2][1]', 252, 2, '<h', IS_INT, '', '', 'D07E', 1),
    ('pam4_host_ing_filter_coeffs[2][2]', 254, 2, '<h', IS_INT, '', '', 'D07F', 1),
    ('pam4_host_ing_filter_coeffs[3][0]', 256, 2, '<h', IS_INT, '', '', 'D080', 1),
    ('pam4_host_ing_filter_coeffs[3][1]', 258, 2, '<h', IS_INT, '', '', 'D081', 1),
    ('pam4_host_ing_filter_coeffs[3][2]', 260, 2, '<h', IS_INT, '', '', 'D082', 1),
    ('pam4_host_ing_filter_coeffs[4][0]', 262, 2, '<h', IS_INT, '', '', 'D083', 1),
    ('pam4_host_ing_filter_coeffs[4][1]', 264, 2, '<h', IS_INT, '', '', 'D084', 1),
    ('pam4_host_ing_filter_coeffs[4][2]', 266, 2, '<h', IS_INT, '', '', 'D085', 1),
    ('pam4_host_ing_filter_coeffs[5][0]', 268, 2, '<h', IS_INT, '', '', 'D086', 1),
    ('pam4_host_ing_filter_coeffs[5][1]', 270, 2, '<h', IS_INT, '', '', 'D087', 1),
    ('pam4_host_ing_filter_coeffs[5][2]', 272, 2, '<h', IS_INT, '', '', 'D088', 1),
    ('pam4_host_ing_filter_coeffs[6][0]', 274, 2, '<h', IS_INT, '', '', 'D089', 1),
    ('pam4_host_ing_filter_coeffs[6][1]', 276, 2, '<h', IS_INT, '', '', 'D08A', 1),
    ('pam4_host_ing_filter_coeffs[6][2]', 278, 2, '<h', IS_INT, '', '', 'D08B', 1),
    ('pam4_host_ing_filter_coeffs[7][0]', 280, 2, '<h', IS_INT, '', '', 'D08C', 1),
    ('pam4_host_ing_filter_coeffs[7][1]', 282, 2, '<h', IS_INT, '', '', 'D08D', 1),
    ('pam4_host_ing_filter_coeffs[7][2]', 284, 2, '<h', IS_INT, '', '', 'D08E', 1),
    ('PID_Parent_p', 286, 4, '<f', IS_FLOAT, 'ABC  PID Params', '', 'D08F', 1),
    ('PID_Parent_i', 290, 4, '<f', IS_FLOAT, '', '', 'D091', 1),
    ('PID_Parent_d', 294, 4, '<f', IS_FLOAT, '', '', 'D093', 1),
    ('PID_Parent_range', 298, 4, '<f', IS_FLOAT, '', '', 'D095', 1),
    ('PID_Parent_ditherAmp', 302, 4, '<f', IS_FLOAT, '', '', 'D097', 1),
    ('PID_Parent_polarity', 306, 2, '<h', IS_INT, '', '', 'D099', 1),
    ('PID_Parent_Theta', 308, 2, '<h', IS_INT, '', '', 'D09A', 1),
    ('PID_Parent_fFineStageThresh', 310, 2, '<h', IS_INT, '', '', 'D09B', 1),
    ('PID_Child_p', 312, 4, '<f', IS_FLOAT, '', '', 'D09C', 1),
    ('PID_Child_i', 316, 4, '<f', IS_FLOAT, '', '', 'D09E', 1),
    ('PID_Child_d', 320, 4, '<f', IS_FLOAT, '', '', 'D0A0', 1),
    ('PID_Child_range', 324, 4, '<f', IS_FLOAT, '', '', 'D0A2', 1),
    ('PID_Child_ditherAmp', 328, 4, '<f', IS_FLOAT, '', '', 'D0A4', 1),
    ('PID_Child_polarity', 332, 2, '<h', IS_INT, '', '', 'D0A6', 1),
    ('PID_Child_Theta', 334, 2, '<h', IS_INT, '', '', 'D0A7', 1),
    ('PID_Child_fFineStageThresh', 336, 2, '<h', IS_INT, '', '', 'D0A8', 1),
    ('num_of_EQ_freq', 338, 2, '<h', IS_INT, 'EQ compensation', 'num of valid eq_balance frequency, (0: disable)',
     'D0A9', 1),
    ('frequency[0]', 340, 4, '<I', IS_INT, '', 'GHz', 'D0AA', 0),
    ('eq_y[0]', 344, 4, '<f', IS_FLOAT, '', '(V)', 'D0AC', 1),
    ('eq_x[0]', 348, 4, '<f', IS_FLOAT, '', '(V)', 'D0AE', 1),
    ('frequency[1]', 352, 4, '<I', IS_INT, '', 'GHz', 'D0B0', 0),
    ('eq_y[1]', 356, 4, '<f', IS_FLOAT, '', '(V)', 'D0B2', 1),
    ('eq_x[1]', 360, 4, '<f', IS_FLOAT, '', '(V)', 'D0B4', 1),
    ('frequency[2]', 364, 4, '<I', IS_INT, '', 'GHz', 'D0B6', 0),
    ('eq_y[2]', 368, 4, '<f', IS_FLOAT, '', '(V)', 'D0B8', 1),
    ('eq_x[2]', 372, 4, '<f', IS_FLOAT, '', '(V)', 'D0BA', 1),
    ('frequency[3]', 376, 4, '<I', IS_INT, '', 'GHz', 'D0BC', 0),
    ('eq_y[3]', 380, 4, '<f', IS_FLOAT, '', '(V)', 'D0BE', 1),
    ('eq_x[3]', 384, 4, '<f', IS_FLOAT, '', '(V)', 'D0C0', 1),
    ('frequency[4]', 388, 4, '<I', IS_INT, '', 'GHz', 'D0C2', 0),
    ('eq_y[4]', 392, 4, '<f', IS_FLOAT, '', '(V)', 'D0C4', 1),
    ('eq_x[4]', 396, 4, '<f', IS_FLOAT, '', '(V)', 'D0C6', 1),
    ('frequency[5]', 400, 4, '<I', IS_INT, '', 'GHz', 'D0C8', 0),
    ('eq_y[5]', 404, 4, '<f', IS_FLOAT, '', '(V)', 'D0CA', 1),
    ('eq_x[5]', 408, 4, '<f', IS_FLOAT, '', '(V)', 'D0CC', 1),
    ('frequency[6]', 412, 4, '<I', IS_INT, '', 'GHz', 'D0CE', 0),
    ('eq_y[6]', 416, 4, '<f', IS_FLOAT, '', '(V)', 'D0D0', 1),
    ('eq_x[6]', 420, 4, '<f', IS_FLOAT, '', '(V)', 'D0D2', 1),
    ('frequency[7]', 424, 4, '<I', IS_INT, '', 'GHz', 'D0D4', 0),
    ('eq_y[7]', 428, 4, '<f', IS_FLOAT, '', '(V)', 'D0D6', 1),
    ('eq_x[7]', 432, 4, '<f', IS_FLOAT, '', '(V)', 'D0D8', 1),
    ('frequency[8]', 436, 4, '<I', IS_INT, '', 'GHz', 'D0DA', 0),
    ('eq_y[8]', 440, 4, '<f', IS_FLOAT, '', '(V)', 'D0DC', 1),
    ('eq_x[8]', 444, 4, '<f', IS_FLOAT, '', '(V)', 'D0DE', 1),
    ('frequency[9]', 448, 4, '<I', IS_INT, '', 'GHz', 'D0E0', 0),
    ('eq_y[9]', 452, 4, '<f', IS_FLOAT, '', '(V)', 'D0E2', 1),
    ('eq_x[9]', 456, 4, '<f', IS_FLOAT, '', '(V)', 'D0E4', 1),
    ('frequency[10]', 460, 4, '<I', IS_INT, '', 'GHz', 'D0E6', 0),
    ('eq_y[10]', 464, 4, '<f', IS_FLOAT, '', '(V)', 'D0E8', 1),
    ('eq_x[10]', 468, 4, '<f', IS_FLOAT, '', '(V)', 'D0EA', 1),
    ('frequency[11]', 472, 4, '<I', IS_INT, '', 'GHz', 'D0EC', 0),
    ('eq_y[11]', 476, 4, '<f', IS_FLOAT, '', '(V)', 'D0EE', 1),
    ('eq_x[11]', 480, 4, '<f', IS_FLOAT, '', '(V)', 'D0F0', 1),
    ('Frequency[12]', 484, 4, '<I', IS_INT, '', 'GHz', 'D0F2', 0),
    ('eq_y[12]', 488, 4, '<f', IS_FLOAT, '', '(V)', 'D0F4', 1),
    ('eq_x[12]', 492, 4, '<f', IS_FLOAT, '', '(V)', 'D0F6', 1),
    ('Frequency[13]', 496, 4, '<I', IS_INT, '', 'GHz', 'D0F8', 0),
    ('eq_y[13]', 500, 4, '<f', IS_FLOAT, '', '(V)', 'D0FA', 1),
    ('eq_x[13]', 504, 4, '<f', IS_FLOAT, '', '(V)', 'D0FC', 1),
    ('Frequency[14]', 508, 4, '<I', IS_INT, '', 'GHz', 'D0FE', 0),
    ('eq_y[14]', 512, 4, '<f', IS_FLOAT, '', '(V)', 'D100', 1),
    ('eq_x[14]', 516, 4, '<f', IS_FLOAT, '', '(V)', 'D102', 1),
    ('Frequency[15]', 520, 4, '<I', IS_INT, '', 'GHz', 'D104', 0),
    ('eq_y[15]', 524, 4, '<f', IS_FLOAT, '', '(V)', 'D106', 1),
    ('eq_x[15]', 528, 4, '<f', IS_FLOAT, '', '(V)', 'D108', 1),
    ('Frequency[16]', 532, 4, '<I', IS_INT, '', 'GHz', 'D10A', 0),
    ('eq_y[16]', 536, 4, '<f', IS_FLOAT, '', '(V)', 'D10C', 1),
    ('eq_x[16]', 540, 4, '<f', IS_FLOAT, '', '(V)', 'D10E', 1),
    ('Frequency[17]', 544, 4, '<I', IS_INT, '', 'GHz', 'D110', 0),
    ('eq_y[17]', 548, 4, '<f', IS_FLOAT, '', '(V)', 'D112', 1),
    ('eq_x[17]', 552, 4, '<f', IS_FLOAT, '', '(V)', 'D114', 1),
    ('Frequency[18]', 556, 4, '<I', IS_INT, '', 'GHz', 'D116', 0),
    ('eq_y[18]', 560, 4, '<f', IS_FLOAT, '', '(V)', 'D118', 1),
    ('eq_x[18]', 564, 4, '<f', IS_FLOAT, '', '(V)', 'D11A', 1),
    ('Frequency[19]', 568, 4, '<I', IS_INT, '', 'GHz', 'D11C', 0),
    ('eq_y[19]', 572, 4, '<f', IS_FLOAT, '', '(V)', 'D11E', 1),
    ('eq_x[19]', 576, 4, '<f', IS_FLOAT, '', '(V)', 'D120', 1),
    ('Frequency[20]', 580, 4, '<I', IS_INT, '', 'GHz', 'D122', 0),
    ('eq_y[20]', 584, 4, '<f', IS_FLOAT, '', '(V)', 'D124', 1),
    ('eq_x[20]', 588, 4, '<f', IS_FLOAT, '', '(V)', 'D126', 1),
    ('Frequency[21]', 592, 4, '<I', IS_INT, '', 'GHz', 'D128', 0),
    ('eq_y[21]', 596, 4, '<f', IS_FLOAT, '', '(V)', 'D12A', 1),
    ('eq_x[21]', 600, 4, '<f', IS_FLOAT, '', '(V)', 'D12C', 1),
    ('Frequency[22]', 604, 4, '<I', IS_INT, '', 'GHz', 'D12E', 0),
    ('eq_y[22]', 608, 4, '<f', IS_FLOAT, '', '(V)', 'D130', 1),
    ('eq_x[22]', 612, 4, '<f', IS_FLOAT, '', '(V)', 'D132', 1),
    ('Frequency[23]', 616, 4, '<I', IS_INT, '', 'GHz', 'D134', 0),
    ('eq_y[23]', 620, 4, '<f', IS_FLOAT, '', '(V)', 'D136', 1),
    ('eq_x[23]', 624, 4, '<f', IS_FLOAT, '', '(V)', 'D138', 1),
    ('Frequency[24]', 628, 4, '<I', IS_INT, '', 'GHz', 'D13A', 0),
    ('eq_y[24]', 632, 4, '<f', IS_FLOAT, '', '(V)', 'D13C', 1),
    ('eq_x[24]', 636, 4, '<f', IS_FLOAT, '', '(V)', 'D13E', 1),
    ('Frequency[25]', 640, 4, '<I', IS_INT, '', 'GHz', 'D140', 0),
    ('eq_y[25]', 644, 4, '<f', IS_FLOAT, '', '(V)', 'D142', 1),
    ('eq_x[25]', 648, 4, '<f', IS_FLOAT, '', '(V)', 'D144', 1),
    ('Frequency[26]', 652, 4, '<I', IS_INT, '', 'GHz', 'D146', 0),
    ('eq_y[26]', 656, 4, '<f', IS_FLOAT, '', '(V)', 'D148', 1),
    ('eq_x[26]', 660, 4, '<f', IS_FLOAT, '', '(V)', 'D14A', 1),
    ('Frequency[27]', 664, 4, '<I', IS_INT, '', 'GHz', 'D14C', 0),
    ('eq_y[27]', 668, 4, '<f', IS_FLOAT, '', '(V)', 'D14E', 1),
    ('eq_x[27]', 672, 4, '<f', IS_FLOAT, '', '(V)', 'D150', 1),
    ('Frequency[28]', 676, 4, '<I', IS_INT, '', 'GHz', 'D152', 0),
    ('eq_y[28]', 680, 4, '<f', IS_FLOAT, '', '(V)', 'D154', 1),
    ('eq_x[28]', 684, 4, '<f', IS_FLOAT, '', '(V)', 'D156', 1),
    ('Frequency[29]', 688, 4, '<I', IS_INT, '', 'GHz', 'D158', 0),
    ('eq_y[29]', 692, 4, '<f', IS_FLOAT, '', '(V)', 'D15A', 1),
    ('eq_x[29]', 696, 4, '<f', IS_FLOAT, '', '(V)', 'D15C', 1),
    ('cdm_type', 700, 2, '<h', IS_INT, 'cdm type', '0: aCDM; 1:CDM', 'D15E', 1),
    ('module_case_overtemp', 702, 2, '<h', IS_INT, 'short term case_overtemp', 'celsius degree', 'D15F', 1),
    ('tx_pwr_chan_c_en', 704, 2, '<h', IS_INT, 'tx_power channel compensation',
     'TxPowerChanCompensation, Enable(1), Disable(0/-1)', 'D160', 1),
    ('tx_pwr_c_chan[0]', 706, 2, '<h', IS_INT, '', 'channel 0', 'D161', 1),
    ('tx_pwr_c_chan[1]', 708, 2, '<h', IS_INT, '', 'channel 1', 'D162', 1),
    ('tx_pwr_c_chan[2]', 710, 2, '<h', IS_INT, '', 'channel 2', 'D163', 1),
    (
    'tx_pwr_offset_chan[0]', 712, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at channel 0,Temp 1', 'D164', 1),
    (
    'tx_pwr_offset_chan[1]', 716, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at channel 1,Temp 1', 'D166', 1),
    (
    'tx_pwr_offset_chan[2]', 720, 4, '<f', IS_FLOAT, '', 'offset(RealPower-ddmTxPower) at channel 2,Temp 1', 'D168', 1),
    ('rx_poly_c_en', 724, 2, '<h', IS_INT, 'rxPower polynomial calibration',
     'Enable(1) or Disable(-1/0) rxpower 4-order polynomial calibration ', 'D16A', 1),
    ('rxmpd_aval_th_low', 726, 4, '<f', IS_FLOAT, '', 'threshold_low(RxMpd.aval) to switch linear to 4-order', 'D16B',
     1),
    ('rxmpd_aval_th_high', 730, 4, '<f', IS_FLOAT, '', 'threshold_high(RxMpd.aval) to switch 4-order to linear', 'D16D',
     1),
    ('rx_x4param', 734, 8, '<d', IS_DOUBLE, '', '', 'D16F', 1),
    ('rx_x3param', 742, 8, '<d', IS_DOUBLE, '', '', 'D173', 1),
    ('rx_x2param', 750, 8, '<d', IS_DOUBLE, '', '', 'D177', 1),
    ('rx_x1param', 758, 8, '<d', IS_DOUBLE, '', '', 'D17B', 1),
    ('rx_x0param', 766, 8, '<d', IS_DOUBLE, '', '', 'D17F', 1),
    ('dis_400ge', 774, 2, '<h', IS_INT, 'Switch for disabling 400GE',
     '0/-1(default): enable 400GE, 1: disable 400GE, only for ITU map(non-ZR)', 'D183', 1),

]

class Configuration:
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

        for row in Flash.availModes:
            self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)

    def loadCommon(self):
        self.loadOne('Common', Flash.CFG_ADDR_COMMON, COMMON_PARAMETERS)

    def saveCommon(self):
        self.saveOne('Common', Flash.CFG_ADDR_COMMON, COMMON_PARAMETERS)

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
        '''
        load data to dict self.config: {key: mode_name(sheetname), value: dict(key:item name in entries, value:data stored in flash)}
        :param title:   cfg sheet name
        :param startAddr:  data start addr in norflash
        :param entries: data struct defined by DSP_CFG_PARAMETERS/COMMON_PARAMETERS
        :return:
        '''
        self.config[title] = {}
        f = self.flash
        entryBytesCount = self.getParametersLength(entries)
        print("{},len = {}".format(title, entryBytesCount))
        self.raw_data = f.rb_bulk(startAddr, entryBytesCount)
        self.config[title] = {}
        for entry in entries:
            # self.config[title][entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0]
            val = struct.unpack(entry[IDX_PACK_CODE], self.raw_data[entry[IDX_OFFSET]:entry[IDX_OFFSET] + entry[IDX_BLEN]])[0]
            if math.isnan(val):
                val = 'NAN'
            self.config[title][entry[IDX_NAME]] = val
            # print("{} : {}".format(entry[IDX_NAME], self.config[title][entry[IDX_NAME]]))
        print("{} load completed".format(title))


    def saveOne(self, title, startAddr, entries):
        f = self.flash
        self.save_data = bytearray()
        for entry in entries[1:]:
            # multiply = pow(10, entry[5])
            # print(entry[0], self.config[title][entry[0]], multiply)
            if 'NAN' == self.config[title][entry[IDX_NAME]]:
                if '<d' == entry[IDX_PACK_CODE]:
                    self.save_data += b'\xff\xff\xff\xff\xff\xff\xff\xff'
                elif '<f' == entry[IDX_PACK_CODE]:
                    self.save_data += b'\xff\xff\xff\xff'
                else:
                    print("unexpected NAN, title={}, name = {}, pack_code = {}".format(title,
                                                                                       entry[IDX_NAME],
                                                                                       entry[IDX_PACK_CODE]))
                    return
            else:
                self.save_data += struct.pack(entry[IDX_PACK_CODE], self.config[title][entry[IDX_NAME]])
        self.save_data = insertCrc32Ahead(self.save_data) 
        f.erase_sector_4k(startAddr)
        f.program_bulk(startAddr, self.save_data)
    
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
        ws.cell(1, 5, "DataType(0:INT,1:FLOAT32,2:DOUBLE)")  # data_type
        ws.cell(1, 6, "Notes")  # Notes
        ws.cell(1, 7, "Regs")
        ws.cell(1, 8, "SignedType(1:Signed,0:Unsigned)")
        i = 2
        for entry in entries[1:]:                               # skip crc
            ws.cell(i, 1, entry[IDX_API])                       # pre comment
            ws.cell(i, 2, entry[IDX_NAME])                      # name
            ws.cell(i, 3, entry[IDX_BLEN])                      # bytes len
            ws.cell(i, 4, self.config[title][entry[IDX_NAME]])  # raw value
            ws.cell(i, 5, entry[IDX_TYPE])                      # data_type
            ws.cell(i, 6, entry[IDX_NOTES])                     # Notes
            ws.cell(i, 7, entry[IDX_Regs])                      # Regs
            ws.cell(i, 8, entry[IDX_Sign_Type])                 # SignedType
            i += 1
        print("{} export completed".format(title))
    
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
        # there is no formula in config-tab 
        # because openpyxl does not evalute the formula, so just use MS EXCEL to calculate the formula(open and save)
        # https://groups.google.com/forum/#!topic/openpyxl-users/TWbBZjLj8Q0
        # import win32com.client
        # import pythoncom
        # pythoncom.CoInitialize()
        # xlApp = win32com.client.Dispatch('Excel.Application')
        # # xlBook = xlApp.Workbooks.Open(r'C:\hbhe\project\zte\Python\xxx.xlsx', ReadOnly = False)
        # xlBook = xlApp.Workbooks.Open(os.path.abspath(filename), ReadOnly=False)
        # xlBook.Save()
        # xlApp.quit()
        return filename

    def export(self, filename='cfg.xlsx'):
        if 'cfg.xlsx' == filename:
            dt = datetime.datetime.now()
            dt_str = dt.strftime("%Y-%m-%d-%H-%M-%S")
            module_sn_str = self._b.get_module_sn()
            file_dir = "../../Release/CFG/"
            if not (os.path.exists(file_dir)):
                os.makedirs(file_dir)
            filename = os.path.join(file_dir, 'ACFP2-'+ str(module_sn_str).strip() + '-CFG-' + dt_str + '.xlsx')
        self.exportAll(filename)
