
# Release Note for ACFP2 Module Firmware
### 2023-04-11(Formal version)
    Release 01020502(v0.1.2.5.2), customer version (1.2.5), hitless_magic_version = 0x20221103
    1. fixed bug in SIOP alarm/warning(0x9096,0x9097), previous release version would always report Low alarm by error.
    2. added switch for disabling 400GE(dis_400ge) in non_ZR mode(400g16qamps/400g16qam sdfec), 0x9003 cannot be set as 0x6666 if dis_400ge ==1 in these dsp modes, and "dis_400ge" can be set via vendor register 0xd183.
    3. added evm source select option for ONSR calibration, 0/-1(default) means EVM value using GetLineOpticalChannelMonitorsAll, 1 means GetLineIngressDspStatus, and item value is ignored if osnr_cali_type = MSE.

### 2023-04-10(Cancelled)
    Release 01020501(v0.1.2.5.1), customer version (1.2.5), hitless_magic_version = 0x20221103
    1. fixed bug in SIOP alarm/warning(0x9096,0x9097), previous release version would always report Low alarm by error.
    2. added switch for disabling 400GE(dis_400ge) in non_ZR mode(400g16qamps/400g16qam sdfec), 0x9003 cannot be set as 0x6666 if dis_400ge ==1 in these dsp modes, and "dis_400ge" can be set via vendor register 0xd183.
    3. added evm source select option for ONSR calibration, 0/-1(default) means EVM value using GetLineOpticalChannelMonitorsAll, 1 means GetLineIngressDspStatus, and item value is ignored if osnr_cali_type = MSE.
    
### 2023-04-10(Cancelled)
    Release 01020500(v0.1.2.5.0), customer version (1.2.5), hitless_magic_version = 0x20221103
    1. fixed bug in SIOP alarm/warning(0x9096,0x9097), previous release version would always report Low alarm by error.
    2. added switch for disabling 400GE(dis_400ge) in non_ZR mode(400g16qamps/400g16qam sdfec), 0x9003 cannot be set as 0x6666 if dis_400ge ==1 in these dsp modes, and "dis_400ge" can be set via vendor register 0xd183.
    3. added evm source select option for ONSR calibration, 0/-1(default) means EVM value using GetLineOpticalChannelMonitorsAll, 1 means GetLineIngressDspStatus, and item value is ignored if osnr_cali_type = MSE.
### 2023-03-31(Formal version)
    Release 01020400(v0.1.2.4.0), customer version (1.2.4), hitless_magic_version = 0x20221103
    1. fixed bug in Chromatic Dispersion monitor (0xb800 - 0xb810), that large cd(out of [-32768 ~ 32767] ps/nm) would cause data overflow, and value range is extended from (-32768 ~ 32767) ps/nm (previous release) to (-512000 ~ 511984) ps/nm.  
    2. optimized data coherency design for multi-words(0xb800-0xb810, 0xb820-0xb830, 0xb840-0xb850, 0xb860-0xb870). 
    3. optimized ITLA uart robustness, to avoid the risk of response array shift.
    4. optimized OSNR monitor calibration, by adding average filter for EVM(Error Vector Magnitude) of DSP line ingress signal.
    Pyhon Lib:
    1. supported multi words write/read with step>1, e.g. b.mdio_read_int32(0xb800,1,step=0x10)
    2. added wdt.py

### 2023-03-23(Temporary version)
    Release 01020302(v0.1.2.3.2), customer version (1.2.3), hitless_magic_version = 0x20221103
    1.fixed bug in Chromatic Dispersion monitor(0xb800, 0xb810), that large cd(>2097ns/nm) would cause data overflow in previous version.
    2.added itla detailed eventlog if Fault.
    3.added uart rx clear before each ITLA read/write register process.
    4.added vendor regs:0xd803.bit12 as debug switch of "hold on power in Fault state".

### 2023-03-22(Temporary version)
    Release f1020301(v15.1.2.3.1), customer version (1.2.3), hitless_magic_version = 0x20221103
    1.added itla detailed eventlog.
    2.added 0xd822 to configure delay in itla write and read process
    3.added 0xd803.bit12 as switch of "hold on power in Fault state".
    
### 2023-03-16(Temporary version)
    Release 01020301(v0.1.2.3.1), customer version (1.2.3), hitless_magic_version = 0x20221103
    1.fixed bug in Chromatic Dispersion monitor(0xb800, 0xb810), that large cd(>2097ns/nm) would cause data overflow in previous version.

### 2023-02-24(Formal version)
    Release 01020300(v0.1.2.3.0), customer version (1.2.3), hitless_magic_version = 0x20221103
    1.added linear calibration for SOP monitor(0x97B7)
    2.added moving average for SOP monitor(0x97B7), and average period could be configured via private reg 0x90f0.
    3.optimized mdio timing.
    python lib:
    1.fixed bug at downloading config tab in release v1.2.2.0
    2.addded new config params, added signed type in config tab template

### 2023-02-23(Temporary version)
    Release 01020204(v0.1.2.2.4), customer version (1.2.2), hitless_magic_version = 0x20221103
    1.added SOP linear calibration
    2.update python lib, fixed bug at downloading config tab

### 2023-02-20(Temporary version)
    Release 01020203(v0.1.2.2.3), customer version (1.2.2), hitless_magic_version = 0x20221103
    1.added moving average for SOP monitor(0x97B7), and average period could be configured via private reg 0x90f0.
    2.(removed)mdio timing optimized

### 2023-02-17(Temporary version, Cancelled)
    Release 01020202(v0.1.2.2.2), customer version (1.2.2), hitless_magic_version = 0x20221103
    1.added moving average for SOP monitor(0x97B7), and average period could be configured via private reg 0x90f0.
    2.mdio timing optimized

### 2023-02-17(Temporary version, Cancelled)
    Release 01020201(v0.1.2.2.1), customer version (1.2.2), hitless_magic_version = 0x20221103
    1.added moving average for SOP monitor(0x97B2), and average period could be configured via private reg 0x90f0.
    2.mdio timing optimized

### 2023-02-06(Formal version)
    Release 01020200(v0.1.2.2.0), customer version (1.2.2), hitless_magic_version = 0x20221103
    1.fixed bug that FEC statistics count increased even if dsp is unlocked(module in rxlos)
    2.optimized data coherency design for MDIO Multi-Word Reading, mainly oriented to PM statistics registers, host must read lower addr first, then upper addr, in multi word reading procedure
    3.added ICR OA loop control based on DSP line RMS, switch key in config-tab could choose the OA control method(based on RMS or ICR PI)
    4.added fourth-order polynomial piecewise fitting calibration for rxpower monitor
    5.added Linear compensation for PDL monitor, including regs 0xB940, 0xB950, 0xB960, 0xB970
    6.enabled watchdog, which was temporarily disabled in the previous releases

    python update:
    1.added parameters for pdl and irc oa loop control in Python\chameleon\configuration.py 
    2.fixed bug in saveAll() in Python\chameleon\configuration.py 
    3.redesigned Multi-Word Read Procedure in Python\chameleon\broker.py, refer to MSA, including mdio_read_float(), mdio_read_uint32(), mdio_read_uint48(),mdio_read_uint64() 

 

### 2022-12-27(Formal version)
    Release 01020100(v0.1.2.1.0), customer version (1.2.1), hitless_magic_version = 0x20221103
    1.added TXpower compensation based on case temperature and itla frequency.
    2.optimized ABC performance in bias voltage control stability, by adjusting internal vga gain to improve demod snr.
    3.added demodCalcFactor to solve the limited options problem in vga calibration.
    4.supported hardware version-Beta003, ABC demodCalcFactor, demod theta will differ from previous hardware
    5.updated vga self calibration process via 0x900a.bit4, demodCalcFactor will be adjusted if all vga options cannot reach the demod target.
    6.added 0x90ef for VGA calibration flag, flags of all dsp mode will be refreshed if set 0x90ef.bit15 High
    7.fixed the bug in export, import and backwards compatibility of config tab when the parameter's value is n*0xff(nan) and type is float or double 
    8.enabled cdm driver gain loop control in low temperature(<50 celsius degree), which is disabled in previous version.
    9.removed invalid option(22000ps/nm) of 0x9005(BCD setting) in 300G-16QAMps
    10.fixed bug that during the FW upgrade between the same hitless version(without dsp bundle), if only one valid dsp image existed, module would be forced to restart hitfully by mistake.

### 2022-12-26(Temporary version)
    Release 01020007(v0.1.2.0.7), customer version (1.2.0), hitless_magic_version = 0x20221103
    1.supported hardware version-beta003, ABC demodCalcFactor, demod theta will differ from previous hardware
    2.updated vga self calibration process via 0x900a.bit4, demodCalcFactor will be adjusted if all vga options cannot reach the demod target.
    3.added 0x90ef for VGA calibration flag, flags of all dsp mode will be refreshed if set 0x90ef.bit15 High

### 2022-12-14(Temporary version)
    Release 01020005(v0.1.2.0.5), customer version (1.2.0), hitless_magic_version = 0x20221103
    1.enabled cdm driver gain loop control in low temperature(<50 celsius degree)
    
### 2022-12-14(Temporary version)
    Release 01020004(v0.1.2.0.4), customer version (1.2.0), hitless_magic_version = 0x20221103
    1.added TXpower compensation based on temperature and frequency
    2.adjusted internal vga gain to improve bias voltage control stability
    3.added demodCalcFactor to solve the limited options problem in vga calibration.
    4.fixed the bug in export, import and backwards compatibility of config tab when the parameter's value is n*0xff(nan) and type is float or double 

### 2022-11-08(Temporary version)
    Release 01020001(v0.1.2.0.1), customer version (1.2.0), hitless_magic_version = 0x20221103
    1.special release for ABC noise analysis, using DMA with FS_22K_P1p8K_C1p1K and adc iteration, for modified hardware(TIA, OPA, Filter)

### 2022-11-04(Formal version)
    Release 01020000(v0.1.2.0.0), customer version (1.2.0), hitless_magic_version = 0x20221103
    1.supported 300G16QAMps, updated 0x900B,0x9005 and config-tab format
    2.fixed a potential bug, which may cause mdio write halt in non-Ready if write any dsp function registers during the transient from TXOff/Ready to Lowpwr state
    3.optimized ABC control params(adjusted pid, re-calib demod theta)
    4.added vga_parent in calibration tab, ABC may use individual vga value in parent and child phase
    5.added 0x900A.bit4 for auto vga(child &parent) calibration, need time 20~100 seconds, need vendor password verified
    6.updated dsp c-lib and py-lib to 1.31.0.0
    7.optimized hitless forward compatibility
    8.added num of EQ balance compensation frequency points from 12 to 30 

### 2022-11-04(Temporary version)
    Release 01011306(v0.1.1.19.6), customer version (1.1.19), hitless_magic_version = 0x20221103
    1.added vga_parent in calibration tab, parent and child phase in ABC may use individual vga value 
    2.added 0x900A.bit4 for auto vga(child &parent) calibration, need time 20~100 seconds, need vendor password verified
    3.updated dsp c-lib and py-lib to 1.31.0.0
    4.optimized hitless compatibility

### 2022-11-02(Temporary version)
    Release 01011305(v0.1.1.19.5), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.special release for GPT-IIR ABC implement instead of DMA ABC, need special hardware modified, used for Noise Analysis

### 2022-10-31(Temporary version)
    Release 01011304(v0.1.1.19.4), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.added 300G16QAMps
    2.added ABC theta calibration
    3.added ABC vga calibration

### 2022-10-21(Temporary version)
    Release 01011303(v0.1.1.19.3), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.optimized ABC pid

### 2022-10-21(Temporary version)
    Release 01011302(v0.1.1.19.2), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.reduce vga_debug_gain to 8, optimized ABC PID parameters

### 2022-10-21(Formal version)
    Release 01011301(v0.1.1.19.1), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.special release for modified hardware about TIA resistance 
    
### 2022-10-13(Formal version)
    Release 01011300(v0.1.1.19.0), customer version (1.1.19), hitless_magic_version = 0x20220928
    1.special release for hitless test with v1.1.18, with the same hitless_magic_version(0x20220928)

### 2022-09-30(Formal version)
    Release 01011201(v0.1.1.18.1), customer version (1.1.18), hitless_magic_version = 0x20220928
    1.optimized Bias Control stability, including demod filter, demod caculation and pid parameters, added several ABC debug interface
    2. updated case temp monitor interval, from 500ms to 200ms

### 2022-09-30(Cancelled)
    Release 01011200(v0.1.1.18.0), customer version (1.1.18), hitless_magic_version = 0x20220928
    1.optimized Bias Control stability, including demod filter, demod caculation and pid parameters, added several ABC debug interface
    
### 2022-09-06(Formal version)
    Release 01011101(v0.1.1.17.1), customer version (1.1.17)
    1.fixed potential bug in watchdog, it may cause mdio read return 0xffff while repeated switching of state machine

### 2022-09-02
    Release 01011100(v0.1.1.17.0), customer version (1.1.17), hitless_magic_version = 0x20220902
    1.added 0x90EB~0x90EE for OtnOhpSinkDdegThreshold
    2.disabled DSP hitless downgrade(backwards upgrade from higher version to lower), module will auto reset if trial run from higher dsp version image to lower one, due to upgrade notes of canopus dsp.
    3.fixed bug that case temperature was temporarily abnormal(close to 0) when just poweron or soft-reset  

### 2022-08-22(Formal version)
    Release 01011000(v0.1.1.16.0), customer version (1.1.16), hitless_magic_version = 0x20220822
    1.added 0x9E00~0x9F67 for OtnOhpPmCounters
    2.supported 0x90EA&0x90A6 in Txoff-State 
    3.optimized DSP api delay time of performance monitor task
    4.updated c/python dsp lib to version 1.28.0.1
### 2022-08-15(Formal version)
    Release 01010F00(v0.1.1.15.0), customer version (1.1.15), hitless_magic_version = 0x20220729
    1.added 0x90EA as OtuServerTestPatternChecker PRBS sync status
    2.added 0x9100~0x91AE as Alarms latch registers
    3.fixed bug that erasing eventlog via 0xD816.BIT15 would erase DSP Image A fw
    4.redesigned case temperature fault condition from 1s to 10s continuous high temperature
    5.0xB5CF(SIOP) will report -40dBm if ultra low Rxpower (< -34dBm)
    6.fixed bug that 400GE mode did not report OtnOhpAlarm in framer A/B/C/D

### 2022-07-29(Formal version)
    Release 01010E00(v0.1.1.14.0), customer version (1.1.14), hitless_magic_version = 0x20220729
    1.added WatchDog to monitor FW tasks running status
    2.added 0x9615 for OtuServerTestPattern configuration
    3.redefined 0x9630~0x967f as buffer of GetOtuTestPatternCheckerStatistics(PRBS)
    4.added 0x969B~0x96EA as buffer of GetPcsTestPatternCheckerStatistics(PCS)
    5.changed UserNvr CRC16 byte order to Big-endian, removed UserNvr read password
    6.added short-term overtemp protect of case temperature, module will enter Fault if continuous high temperature(default 75) operation for 110 hours
    7.added 0x921E as CDM Tie Temperature

### 2022-07-11(Formal version)
    Release 01010D00(v0.1.1.13.0), customer version (1.1.13), hitless_magic_version = 0x20220711
    1.fixed potential bug of internal SPI design, which may cause module mcu crash in long-term run

### 2022-07-06(Formal version)
    Release 01010C00(v0.1.1.12.0), customer version (1.1.12), hitless_magic_version = 0x20220701
    1.added 0x90DE-0x90E5 for module type and running info, details in MIS
    2.redefined 0x97E0 for OTUCn/OTU4 alarm
    3.added 0x90E6/0x90E7 for RXLOS threshold value config
    4.optimized TxPower Control(APC) to be compatible with second-source TXVOA
    5.disabled DriverGainLoopControl in low temperature(<50 degrees Celsius)
    6.supported OSNR calibration based on EVM
    7.fixed bug in upgrade between encryption and unencryption dsp fw, FW would force to do hitful upgrade between different encryption type DSP FW in image A and B. 
    8.removed 0x9BF0~0x9BFF (OtnOhpPmCounters), replaced by ODCC CDB command 4(0x0F03)
    9.updated DSP lib to 1.25.2


### 2022-06-14(Formal version)
    Release 01010B02(v0.1.1.11.2), customer version (1.1.11), hitless_magic_version = 0x20220527
    1.fixed hardfault bug by deleting (2.optimized I2C communication procedure with LTC3884, FW will get IC busy status before writting registers)

### 2022-06-08(Cancelled)
    Release 01010B01(v0.1.1.11.1), customer version (1.1.11), hitless_magic_version = 0x20220527
    1.fixed hang up bug in v1.1.11.0
    2.extended uptime count to 32bits(0x90dc~0x90dd)

### 2022-06-01(Cancelled)
    Release 01010B00(v0.1.1.11.0), customer version (1.1.11), hitless_magic_version = 0x20220527
    1.optimized UART communication procedure with ITLA
    2.optimized I2C communication procedure with LTC3884, FW will get IC busy status before writting registers
    3.redesigned EventLog, simplified method of grabbing log info, using 0x900a.bit2/CDB could copy log info to memory 0xacxx, and each log was added a suffix of FSM state.
    4.fixed bug of 0x9451/0x9452 test pattern signal type inconsistent with MIS
    5.redesigned 0xb400/0xb420, don’t trigger off/on laser if configured TX/RX channel with same value.
    6.redesigned tti regs (0x9404 ~0x9436), supported Operator Specific(OS) configuration
    7.redesigned 0x902c for OtnOhpSourceBdi Config
    8.added 0x90DC as uptime count
    9.added 0x9045 for OtnOhpSourceCsf Config
    10.added low temperature compensation of CDM driver Gain loop control 


### 2022-05-10(Formal version)
    Release 01010A02(v0.1.1.10.2), customer version (1.1.10), hitless_magic_version = 0x20220429
    1.updated dsp lib to 1.22.2

### 2022-05-09(Cancelled)
    Release 01010A01(v0.1.1.10.1), customer version (1.1.10), hitless_magic_version = 0x20220429
    1.fixed bug that module worked abnormally under 400 ZR in Release v1.1.10.0
    2.fixed bug in dsp fw selection(0x902b) in Release v1.1.10.0
    3.fixed bug in 0x9002(changing htx_mapping did not work)

### 2022-05-07(Cancelled)
    Release 01010A00(v0.1.1.10.0), customer version (1.1.10), hitless_magic_version = 0x20220429
    1.added regs 0x90A7~0x90D3 to support dsp encryption config
    2.added 0x900a.bit0 to switch source of SerDes pin-25, 0(default): Pin-25 = RXLOS,1:Pin-25 = RXLOS||RXLOF, recover 0xB00A as MSA definition
    3.fixed bug in upgrade with FW+ITLA merged release
    4.added 0x90D4~0x90DA for LLDP mask config
    5.added 0x90DB for dynamically changing client signal type
    6.optimized TXpower control in 200G-QPSK
    7.redesigned 0x9610 to support data-holding after power-off
    8.redefined hostlane in regs(0xB600~0xB637, 0x960a, 0x9609, 0x9688~0x968E), based on MSA-SERDES definition
    9.updated dsp library to v1.21.2
    10.added FAULT info(0xd808==12) if no valid dsp fw to be loaded 

### 2022-04-15(Formal version)
    Release 01010901(v0.1.1.9.1), customer version (1.1.9), hitless_magic_version = 0x20220408
    1.fixed bug that module entered Fault-State by mistake under low Laser temperature

### 2022-04-08
    Release 01010900(v0.1.1.9.0), customer version (1.1.9), hitless_magic_version = 0x20220408
    1.fixed bug in 0x9445(LLDP)
    2.fixed bug in 0x9005, removed invalid optional val in bcd list
    3.fixed bug in 0xB440(unable to config rx finetune in Lowpwr/TXDIS)
    4.fixed bug in 0xb400/0xb420 in v1.1.8.0(unable to switch laser frequency in Lowpwr-state)
    5.redefined regs 0x9010/0x9011 for Loopback config, supported readback
    6.redefined 0x9014(MaintenanceSignalConfig), supported readback
    7.added 0x9044,0xb04a,0xb04b for constellation upload.
    8.added 0x9612,0x9613,0x9614, supported PRBS/PCS/HostUnframer testpattern config readback
    9.added 0x90A9 for PRBS sync status
    10.Changed default value of 0xB00A(PRG_ALRM1 Source Select) == 11(LOF), PIN_20(PRG_ALRM1) will be equal to LOF state, RX_LOS(PIN-25) will be equal to RX_LOS state
    11.supported PCBA beta-002 hardware


### 2022-03-22(Formal version)
    Release 01010800(v0.1.1.8.0), customer version (1.1.8), hitless_magic_version = 0x20220318
    1.Fixed bug in switching laser frequency(added grid limit in 0xb400)
    2.Fixed bug that relations between some FAWS regs(0xB180,0xB01F,0xB01D) and state-machine did not meet MSA.
    3.Fixed bug in RxNetworkLOL(0xb01d)
    4.Fixed potential bug in fast Lowpower interrupt
    5.Fixed bug in 0x9042 for Flexo Overhead insertion(PHY ID, GROUP ID)
    6.Fixed potential bug in  0xb400/0xb430 about MDIO WIRTE flow control
    7.Redefined 0x9005(BCD setting will be normalized to a series of discrete values, details in MIS)
    8.Redefined 0x9012 for SERDES TX/RX pin Polarity, details in MIS
    9.Optimized the implementation of 0xb01d/0xb023(Module General Status), to solve potential muti-task synchronization problem.
    10.Added 0xb5c0(Corrected Bits count),0xb5c3(Uncorrectable Codeword count over PM interval)
    11.Added 0x9043 for SetHostIngressLaneMute, details in MIS
   


### 2022-03-04(Formal version)
    Release 01010700(v0.1.1.7.0), customer version (1.1.7), hitless_magic_version = 0x20220225
    1. Fixed bug about RxNetworkLOL(0xb01d)
    2. supported “EventLog”, added vendor register “0xd816” to config EventLog (erase, enable ,level)
    3. Added 0x921d~0x9222 for component temperature monitor (ad5592, ltc3884, aduCM410, et.al)
    4. Added 0xd802.bit3 for CDM squelch all
    5. Added 0x903F_0X9041 for Flexo Overhead insertion(PHY ID, GROUP ID)
    6. Added regs 0x97dc~0x97e2 for alarms of SerDes/Ethernet/FlexO/OTU4/ODU.


### 2022-02-16(Formal version)
    Release 01010601(v0.1.1.6.1), customer version (1.1.6), hitless_magic_version = 0x20220215
    1.fixed bug in polling itla and modulator bias voltage(0xb3a0-0xb3f0) 
    2.fixed bug in reg(0x903d) for setLineIngressBps
    3.fixed potential bug in ABC control during hitless upgrade 
    4.fixed bug in rxNetworkLOL alarm(0xb01d.bit4)
    5.added vendor reg 0xd815 to indicate the dsp encryption type(0:dsp without encrpytion, 1:dsp with encrpytion), redefined hardware version adc range to support beta-002 PCBA.
    6.fixed bug in reg 0x9010/0x9011 while setting loop back

### 2022-01-29
    Release 01010600(v0.1.1.6.0), customer version (1.1.6), hitless_magic_version = 0x20220129
    1.added private regs(0x9200~0x921c) to monitor LASER/VOA/ICR/CDM working status
    2.added 0x903d/0x903e to get/set the window length of the Blind Phase Search(Get/SetLineIngressBps)
    3.bug fixed in dsp hitless upgrade(added workround in DSP 1.18.1 hitless upgrade according to INPHI lastest docu), FW upgrade in Lowpwr-State will auto switch dsp image(0x902b)
    4.redesigned 0x9008, bit3(Itla Ready) =0 while itla in process of switching finetune frequency, bit4(ABC ready) now is status bit instead of latch bit
    5.updated dsp c-lib, python-lib to 1.18.1 
    6.disabled OHA feature in ZR mode, according to INPHI docu
    7.fixed bug in 0x9010/0x9011(added workround in Loopback)
    8.fixed bug in 0x9039(GetFlexeOhaConfig)


### 2022-01-21(Formal version)
    Release 01010501(v0.1.1.5.1), customer version (1.1.5), hitless_magic_version = 0x20220113
    based on v0.1.1.5.0
    1.optimized apc-soa control loop PID parameter to be more steady

### 2022-01-21
    Release 01010500(v0.1.1.5.0), customer version (1.1.5), hitless_magic_version = 0x20220113
    based on v0.1.1.4.7
    1.optimized apc-soa control loop
    2.enabled PCS TestPattern in ZR Mode
    3.fixed bug in ITLA-upgrade, fixed bug in hw_id(0xd811) after hitless-upgrade. 
    4.supported OHA function, added OHA regs(0x902e ~0x903c), refer to MIS

### 2022-01-13
    Release 01010407(v0.1.1.4.7), customer version (1.1.4), hitless_magic_version = 0x20220113
    1.fixed bug in setting finetune frequency(0xb430/b440)
    2.disabled PRBS/PCS test pattern generator in ZR mode to prevent dsp from entering an abnormal state
    3.updated dsp library from 1.14.2 to 1.16.2
    4.AVS control interval is 0.5s by default, configurated via 0xd814(refer to MIS), and ArmAvsBoost was enabled.
    5.added 0x902b to select dsp fw image A/B in low power state, added 0x9027-902a to get dsp image A/B fw version, (refer to MIS)
    6.(Only Beta Module)added itla reset in low-power state, please upgrade ITLA fw version higher than v10.3.14(Important! Low version will cause Fault-state)
    7.Vendor could set TXpower <-20dBm 
    8.added 0x902c/0x902d for SetOtnOhpSourceBdi(refer to MIS)
    9.supported module-fw hitless upgrade(only in steady state:Lowpwr/TXoff/Ready), hitless_magic_version = 0x20220113, module could hitless upgrade between the firmware with the same hitless_magic_version.
    10.supported dsp hitless upgrade(only in TXoff/Ready), vendor could use 0x902b to test dsp hitless upgrade in Ready-State((refer to vendor-MIS)).

### 2022-01-12(cancellation)
    Release 01010406(v0.1.1.4.6), customer version (1.1.4)
    1.fixed bug in setting finetune frequency(0xb430/b440)
    2.disabled PRBS/PCS test pattern generator in ZR mode to prevent dsp from entering an abnormal state
    3.updated dsp library from 1.14.2 to 1.16.2
    4.AVS control interval is 0.5s by default, configurated via 0xd814(refer to MIS), and ArmAvsBoost was enabled.
    5.added 0x902b to select dsp fw image A/B in low power state, added 0x9027-902a to get dsp image A/B fw version, (refer to MIS)
    6.added itla reset in low-power state, please upgrade ITLA fw version higher than v10.3.14(Important! Low version will cause Fault-state)
    7.Vendor could set TXpower <-20dBm 
    8.added 0x902c/0x902d for SetOtnOhpSourceBdi(refer to MIS)
    9.supported module-fw hitless upgrade, hitless_magic_version = 0x20220112, module could hitless upgrade between the the firmware with the same hitless_magic_version.
    10.supported dsp hitless upgrade, vendor could use 0x902b to test dsp hitless upgrade in Ready-State((refer to vendor-MIS)).

### 2021-12-29
    Release 01010403(v0.1.1.4.3), customer version (1.1.4)
    1.added mean-filter in ddm-temperatue sampling
    2.clear performance-monitor data buffer in lowpower-state
    3.corrected BCD range in 400G-16QAMps(refer to MIS)
    4.RXVOA control loop period can be configured by 0xd813(refer to MIS)
    5.removed ITLA RESET-pin operation(deassert) in Lowpower-state/Fault-state
    6.added TxPower Target limit(>= -20dBm)      


### 2021-12-23
    Release 01010400(v0.1.1.4.0), customer version (1.1.4)
    1.optimized CDM PeakDetector-Gain control loop, for Alpha/Beta module
    2.optimized 5V_TX power-on sequence to reduce inrush current, for Beta-Module
    3.reduced ITLA power dissipation in state-LOWPWR/FAULT via ITLA_RESET, for Beta-Module
    4.added SOA-PowerSupply voltage control loop to reduce power dissipation of SOA current intransistor, for Beta-Module


### 2021-12-17
    Release 01010301(v0.1.1.3.1), customer version (1.1.3)
    1.adjusted hardware version ADC range
    2.optimized ICR PI-OA control loop 
    3.added CDM PeakDetector-Gain control loop


### 2021-12-13
    Release 01010300(v0.1.1.3.0), customer version (1.1.3)
    1.added customer-regs 0x9025(ABC lock point ctrl)/0x9026(SetEnableConsequentActions), updated MIS
    2.added vendor-regs 0xD811(HardWare Version id, alpha:0 beta:1)
    3.adjusted APC/SOA PID
    4.supported Beta Hardware Module, supported ITLA download via GUI


### 2021-12-8
    Release 01010201(v0.1.1.2.1), customer version (1.1.2)
    1.added latch reg in odcc
    2.adjusted APC PID

### 2021-12-6
    Release 01010200(v0.1.1.2.0), customer version (1.1.2)
    1.copy of Release 0101010B

### 2021-12-3
    Release 0101010B(v0.1.1.1.11), customer version (1.1.1)
    1.re-edited DSP TransceiverMode-BCD as val in 9005 in stead of bcd_max, to avoid high power consumption, redefined DSP TransceiverMode-BCD-max in 200G-16QAMPS to 140000(prev is 151000),unit:ps/nm
    2.optimized APC/APC-SOA PID


### 2021-12-1
    Release 0101010A(v0.1.1.1.10), customer version (1.1.1)
    1.fixed bugs in odcc-reg(0x9464)
    2.fixed DSP TransceiverMode-BCD setting bug in 400G
    3.added MSA regs(0xB038/B039/B310/B630)
    4.optimized CDM TEC PID, optimized IMC

### 2021-11-25
    Release 01010109(v0.1.1.1.9), customer version (1.1.1)
    1.fixed itla/uart timeout fault bug, add uart debug DDB
    2.fixed bugs in odcc regs
    3.added 0x9024(PulseShaping)
    4.redefined 0x926f(module type), 0: CFP2, 1:aCFP2 with CDM, 2: aCFP2 with aCDM, read only, needed vendor password verified.
    5.added item "cdm_type" in config tab("Common" Sheet)(0: aCDM; 1:CDM)
    6.  redefined PIN-25 and PIN_20 source: 
        by default, PIN-25(RX_LOS) will be asserted High if RX_LOS or LOF asserted, deasserted if both RX_LOS and LOF deasserted. 
        if 0xB00A(PRG_ALRM1 Source Select) == 11(LOF), PIN_20(PRG_ALRM1) will be equal to LOF state, RX_LOS(PIN-25) will be equal to RX_LOS state


### 2021-11-19
    Release 01010108(v0.1.1.1.8)
    1.fixed bug in itla upgrade, fixed bugs in regs(0x9012-0x901A) in BringUp_DSP(LowPwr),fixed hardware reset while goto_Fault
    2.optimized MOD_LOWPWR transient current
    3.optimized RX-LOS timing
    4.optimized APC/SOA control
    5.supported ODCCv0.4
    

### 2021-11-12
    Release 01010107(v0.1.1.1.7)
    1.fixed bug in performance-monitor trigger

### 2021-11-12
    Release 01010106(v0.1.1.1.6)
    1.updated Canopus-DSP c-Lib/py-Lib to v010E0200(v1.14.2.0)
    2.fixed bugs in regs(0x901B)
    3.added regs (0X909E-0X90A5)(client all framer uncorrected codeword count/accumulated)
    4.RxPower lower than -34.0dBm(preval was -35.5dBm) will report -40.0dBm; BCDmax of 200G-16QAMps was changed to 151ns/nm(preval was 40ns/nm); corrected data unit of regs(0x97AF-0x97DB), refer to lastest MIS
    5.supported ODCCv0.4(except BER-alarm-Pin&LinePerformance), related regs: 0x9400`0x95FF, 0xACXX~0xAFFF, refer to lastest ODCCv0.4_RegisterMap

### 2021-11-08
    Release 01010105(v0.1.1.1.5)
    1.update UserNVR CRC16 algorithm
    2.fixed bugs in regs(0xb430,0xb440,0x9015,0x901B), fixed high power dissipation in Fault-state.
    3.add reg 0x926f(aCFP2/CFP2 classify magic word), add reg 0x9098~_0x909D(host/line pre/post fec BER)

### 2021-10-29
    Release 01010104(v0.1.1.1.4)
    1.redefine FW version format
    2.fix bugs in regs(0x9015,0x9601,0x9602), switching laser frequency, user-nvr password verification 
    3.add read-protection of vendor regs, add MSA regs-0xb013, add TX-Modulator Bias monitor, add abc-monitor polling

### 2021-10-26
    Release 01010103(v1.1.1.0.3)(newformat: 0.1.1.1.3)
    1.update MIS 0x9000_Regs(0x9010~0x9048), TestFunction Regs(0x96xx), 0xD000_Regs(0xD000 ~0xD80B)
    2.Fix several bugs, such as Upgrade, powerClass, etc.

### 2021-10-20
    Release 01010102(v1.1.1.0.2)(newformat: 0.1.1.1.2)
    1.support itla download via MSA-regs and DDB regs, support 115200 baud-rate for itla
    2.support Mutil-Component-Merged-FW upgrade
    3.update MIS 0x9000_Regs(0x9003,0x9004)
    4.several bug fixed

### 2021-10-08
    Release 01010101(v1.1.1.0.1)(newformat: 0.1.1.1.1)
    1.update MIS 0x9000_Regs(0x9000 ~ 0x900B), Alarm Regs(0x97xx), PerformanceMonitor_Regs(0x98xx)
    2.support NPSBF-FW upgrade
    3.CFG/NVR/UserNvr upload and download, modified/saved by mis-regs
    4.dsp-bringup