import sys
sys.path.append('..')

class PARAMETER:
    def CaliModeList(self):
        # ModeList = '''
        #             Common
        #             C_200G_QPSK_HP
        #             C_200G_16QAM_PS
        #             C_400G_16QAM_SDFEC
        #             C_400G_16QAMps_67G
        #             C_400G_16QAMps_69G
        #             C_400G_16QAM_ZR_400GE
        #             C_400G_16QAM_ZR_4x100GE
        #             '''.split()
        ModeList = '''
                    Common
                    C_200G_QPSK_HP
                    C_200G_16QAM_PS
                    C_400G_16QAM_SDFEC
                    C_400G_16QAMps_67G
                    C_400G_16QAMps_69G
                    C_400G_16QAM_ZR_400GE                    
                    '''.split()
        return ModeList
    
    def LineSymbolRate(self):
        '''
        C_200G_QPSK_HP
        C_200G_16QAM_PS
        C_400G_16QAM_SDFEC
        C_400G_16QAMps_67G
        C_400G_16QAMps_69G
        C_400G_16QAM_ZR_400GE                    
        '''
        return [64.012684, 41.076926, 64.054332, 67.378141, 69, 59.84375]
    
    def LineRx_osr(self):
        '''
        C_200G_QPSK_HP
        C_200G_16QAM_PS
        C_400G_16QAM_SDFEC
        C_400G_16QAMps_67G
        C_400G_16QAMps_69G
        C_400G_16QAM_ZR_400GE                    
        '''
        return [1.5, 1.5, 1.5, 1.2, 1.2, 1.2]


    def DrvParamModeInit(self, DrvVendor, DspMode):
        PkdTar, GainInit, PkdOffset, Step0 = 0,0,0,0
        if DrvVendor == 'MACOM':
            PkdOffset,Step = 5,2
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
            PkdOffset,Step = 2,1
            if DspMode == 'C_200G_16QAM_PS': 
                PkdTar,GainInit = 60,80
            elif DspMode == 'C_200G_QPSK_HP': 
                PkdTar,GainInit = 70,90
            elif DspMode == 'C_400G_16QAM_SDFEC':
                PkdTar,GainInit = 58,80
            elif DspMode == 'C_400G_16QAMps_67G':
                PkdTar,GainInit = 58,80
            elif DspMode == 'C_400G_16QAMps_69G':
                PkdTar,GainInit = 58,80
            elif DspMode == 'C_400G_16QAM_ZR_400GE':
                PkdTar,GainInit = 58,60
            elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
                PkdTar,GainInit = 58,60
        else:
            PkdOffset,Step = 2,2
            if DspMode == 'C_200G_16QAM_PS': 
                PkdTar,GainInit, = 65,140
            elif DspMode == 'C_200G_QPSK_HP': 
                PkdTar,GainInit = 70,120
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
        return [PkdTar,GainInit,PkdOffset,Step]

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

    def DefaultDSPMode(self):
        DspMode = 'C_400G_16QAMps_67G'
        Index = 3
        if DspMode == 'C_200G_16QAM_PS': 
            Index = 1
        elif DspMode == 'C_200G_QPSK_HP': 
            Index = 0
        elif DspMode == 'C_400G_16QAM_SDFEC':
            Index = 2
        elif DspMode == 'C_400G_16QAMps_67G':
            Index = 3
        elif DspMode == 'C_400G_16QAMps_69G':
            Index = 4
        elif DspMode == 'C_400G_16QAM_ZR_400GE':
            Index = 5
        elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
            Index = 6
        return Index

    def CaliParamInit(self,DspMode):
        TarPower = -2  ##配置表中的默认参数
        RxAgcRef =[]
        OSNRInit = 0.0
        BerTH = 0.0
        VGAParms = []
        if DspMode == 'C_200G_16QAM_PS': ##15.8
            RxAgcRef = [28,0.18]
            OSNRInit = 15.8
            BerTH = 2.4e-2
            VGAParms = [60,20]
        elif DspMode == 'C_200G_QPSK_HP': ##13.8
            RxAgcRef = [28,0.18]
            OSNRInit = 13.8
            BerTH = 2.4e-2
            VGAParms = [60,20]
        elif DspMode == 'C_400G_16QAM_SDFEC': ##21.5
            RxAgcRef = [28,0.18]
            OSNRInit = 21.5
            BerTH = 2.3e-2
            VGAParms = [60,20]
        elif DspMode == 'C_400G_16QAMps_67G': ##20.5
            RxAgcRef = [28,0.18]
            OSNRInit = 20.8
            BerTH = 2.45e-2
            VGAParms = [60,20]
        elif DspMode == 'C_400G_16QAMps_69G': ##20.2
            RxAgcRef = [28,0.18]
            OSNRInit = 20
            BerTH = 2.3e-2
            VGAParms = [60,20]
        elif DspMode == 'C_400G_16QAM_ZR_400GE': ##26
            RxAgcRef = [28,0.2]
            OSNRInit = 24
            BerTH = 1.1e-2
            VGAParms = [60,20]
        elif DspMode == 'C_400G_16QAM_ZR_4x100GE':
            RxAgcRef = [28,0.2]
            OSNRInit = 28
            BerTH = 1.1e-2
            VGAParms = [60,20]
        return [TarPower, RxAgcRef, OSNRInit, BerTH, VGAParms]



