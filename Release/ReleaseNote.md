
# Release Note for ACFP2 Module Firmware

### 2021-11-05
    Release 01010105(v0.1.1.1.5)
    1.update UserNVR CRC16 algorithm
    2.fixed bugs in regs(0xb430,0xb440,0x9015), fixed high power dissipation in Fault-state.
    3.add reg 0x926f(aCFP2/CFP2 classify magic word), add reg 0x9098~_0x909D(host/line pre/post fec BER), add CDB(odcc cdb command1)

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