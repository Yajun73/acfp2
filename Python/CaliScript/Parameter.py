import sys
sys.path.append('..')

class PARAMETER:
    def DrvParamModeInit(self, DrvVendor, DspMode):
        if DrvVendor == 'MACOM':
            PkdOffset,Step,Scope = 5,10,40
            if DspMode == 'C_200G_16QAM_PS': 
                PkdTar,GainInit = 1500,120
            elif DspMode == 'C_200G_QPSK_HP': 
                PkdTar,GainInit = 1650,200
            elif DspMode == 'C_400G_16QAM_SDFEC':
                PkdTar,GainInit = 1500,120
            elif DspMode == 'C_400G_16QAMps_67G':
                PkdTar,GainInit = 1480,120
            elif DspMode == 'C_400G_16QAMps_69G':
                PkdTar,GainInit = 1480,120
            elif DspMode == 'C_400G_16QAM_ZR_400GE':
                PkdTar,GainInit = 1480,120
            elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
                PkdTar,GainInit = 1480,120

        elif DrvVendor == 'Inphi':
            PkdOffset,Step,Scope = 2,5,20
            if DspMode == 'C_200G_16QAM_PS': 
                PkdTar,GainInit = 65,80
            elif DspMode == 'C_200G_QPSK_HP': 
                PkdTar,GainInit = 72,80
            elif DspMode == 'C_400G_16QAM_SDFEC':
                PkdTar,GainInit = 60,80
            elif DspMode == 'C_400G_16QAMps_67G':
                PkdTar,GainInit = 60,60
            elif DspMode == 'C_400G_16QAMps_69G':
                PkdTar,GainInit = 60,60
            elif DspMode == 'C_400G_16QAM_ZR_400GE':
                PkdTar,GainInit = 60,60
            elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
                PkdTar,GainInit = 60,60
        else:
            PkdOffset,Step,Scope = 2,5,20
            if DspMode == 'C_200G_16QAM_PS': 
                PkdTar,GainInit, = 65,140
            elif DspMode == 'C_200G_QPSK_HP': 
                PkdTar,GainInit = 72,120
            elif DspMode == 'C_400G_16QAM_SDFEC':
                PkdTar,GainInit = 60,90
            elif DspMode == 'C_400G_16QAMps_67G':
                PkdTar,GainInit = 60,90
            elif DspMode == 'C_400G_16QAMps_69G':
                PkdTar,GainInit = 60,90
            elif DspMode == 'C_400G_16QAM_ZR_400GE':
                PkdTar,GainInit = 60,90
            elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
                PkdTar,GainInit = 60,90
        return [PkdTar,GainInit,PkdOffset,Step,Scope]

    def DrvParamCommonInit(self, DrvVendor):
        if DrvVendor == 'MACOM':
            PeakCtrl = 63  
        elif DrvVendor == 'Inphi':
            PeakCtrl = 20
        else:
            PeakCtrl = 0        
        return [PeakCtrl]

    def RxGcLimit(self):
        return [0.4, 2.2]

    def ModeSignalTypeAndLineMaping(self, SignalType):
        LineMapping = 0
        if SignalType == 1:
            LineMapping = 6
        elif SignalType == 2:
            LineMapping = 4        
        elif SignalType == 3 or SignalType == 4 or SignalType == 5:
            LineMapping = 7
        elif SignalType == 6:
            LineMapping = 6        
        return LineMapping

    def CaliParamInit(self,DspMode):
        TarPower = -4
        if DspMode == 'C_200G_16QAM_PS': ##15.8
            RxAgcRef = [28,0.15]
            OSNRInit = 15.8
            VGAParms = [60,15]
        elif DspMode == 'C_200G_QPSK_HP': ##13.8
            RxAgcRef = [28,0.15]
            OSNRInit = 13.8
            VGAParms = [60,15]
        elif DspMode == 'C_400G_16QAM_SDFEC': ##21.5
            RxAgcRef = [28,0.18]
            OSNRInit = 21.5
            VGAParms = [60,15]
        elif DspMode == 'C_400G_16QAMps_67G': ##20.5
            RxAgcRef = [28,0.18]
            OSNRInit = 20.5
            VGAParms = [60,15]
        elif DspMode == 'C_400G_16QAMps_69G': ##20.2
            RxAgcRef = [28,0.18]
            OSNRInit = 20
            VGAParms = [60,15]
        elif DspMode == 'C_400G_16QAM_ZR_400GE': ##26
            RxAgcRef = [28,0.2]
            OSNRInit = 23.8
            VGAParms = [60,15]
        elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
            RxAgcRef = [28,0.2]
            OSNRInit = 28
            VGAParms = [60,15]
        return [TarPower, RxAgcRef, OSNRInit, VGAParms]



