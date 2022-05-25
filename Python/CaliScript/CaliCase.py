import sys

sys.path.append('..')

import ctypes
import math
import csv
import os
import struct
import time
import numpy as np

from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.abc import ABC
from chameleon.cdm import DriverSPI
from chameleon.apc import APC
from chameleon.ddm import DDM

from Common import COMMON
from CaliCondition import CALICONDITION
from TestCase import TESTCASE


class CALICASE:
    def __init__(self, broker):
        self.b = broker
        self.apc = APC(self.b)
        self.abc = ABC(self.b)
        self.cdm = DriverSPI(self.b)

        self.Common = COMMON(self.b)
        self.CaliCondition = CALICONDITION()
        self.TestCase = TESTCASE(self.b)

    def curvefit(self, x, y, order):
        coeff = np.polyfit(x, y, order)
        return coeff

    def Polynomial_2ord_DataProcessing(self, DataX, DataY, X_SearchPoint, SearchRange):
        '''
        :return [DataX in idx_range ,DataY in idx_range], idx_range = [indexof(serchpoint) - SearchRange, indexof(serchpoint) + SearchRange,]
        '''
        DataXNew = []
        DataYNew = []
        X_SearchPointIndex = 0
        MaxIndex = max([len(DataX), len(DataY)])
        for i in range(len(DataX)):
            if X_SearchPoint == DataX[i]:
                X_SearchPointIndex = i

        for i in range(-SearchRange, SearchRange + 1, 1):
            if X_SearchPointIndex + i < 0 or (X_SearchPointIndex + i) >= MaxIndex:
                continue
            DataXNew.append(DataX[X_SearchPointIndex + i])
            DataYNew.append(DataY[X_SearchPointIndex + i])
        return [np.array(DataXNew), np.array(DataYNew)]

    def Threshold(self, In, Max, Min):
        out = 0
        if In > Max:
            out = Max
        elif In < Min:
            out = Min
        else:
            out = In
        return out

    # delete ber==1
    def BerDeleteVal(self, BerList, SetList):
        '''
        delete ber==1 in BerList and related SetList
        '''
        BerNew = []
        SetListNew = []
        for i in range(len(BerList)):
            if BerList[i] != 1:
                BerNew.append(BerList[i])
                SetListNew.append(SetList[i])
        BerNew = np.array(BerNew)
        SetListNew = np.array(SetListNew)
        return [BerNew, SetListNew]

    def Tx_PowerFit(self, Path, VOASetList):
        '''
        set every aval in VOASetList,then get curvefit[k,b] of TxPower:TxVOA, then calc VOA attenuation of VOASetList
        :param Path: path to save SweepData
        :param VOASetList: TX_VOA_DAC aval list,val in demo_cfg=[0,1,1.5,2,3,4,7]
        :return: [[k, b], VOAAttList], [k,b] is fit of TxPower:TX_MPD_DC_ADC.dval, VOAAttList is of VOASetList
        '''
        print('PowerOutputCali')

        apc = APC(self.b)
        VOADAC = Aout(self.b, 'TX_VOA_DAC')
        PDADC = Ain(self.b, 'TX_MPD_DC_ADC')

        apc.service = 0
        time.sleep(1)
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("PowerOutputCaliData\n")
            DataFile.write("{},{}\n".format('PowerADC', 'PowerMon'))
            DataFile.flush()

        PowerADC = []
        PowerFitAdc = []
        PowerFitMon = []

        i = 0
        for VOASet in VOASetList:
            VOADAC.aval = VOASet
            time.sleep(3)
            PowerPD = PDADC.dval
            TxPowerMon = self.CaliCondition.ReadTxPower()
            PowerADC.append(PowerPD)

            if Path != None:
                DataFile.write("{},{}\n".format(PowerPD, TxPowerMon))
                DataFile.flush()

            if TxPowerMon > -15:
                PowerFitAdc.append(PowerPD)
                PowerFitMon.append(TxPowerMon)

            i = i + 1

        apc.service = 1

        [k, b] = self.curvefit(PowerFitAdc, PowerFitMon, 1)
        VOAAttList = []
        PowerFitMax = 0.0
        for i in range(len(VOASetList)):
            PowerFit = k * PowerADC[i] + b
            if i == 0: #voa = 0v
                PowerFitMax = PowerFit
            VOAAttList.append(round(PowerFitMax - PowerFit, 3))

        if Path != None:
            DataFile.write("CaliData:,")
            DataFile.write("{},{}\n".format(k, b))
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()

        return [[k, b], VOAAttList]

    def Rx_PowerFit(self, Path):
        '''

        :param Path: path to save SweepData
        :return: [k, b] of RXpower:RX_MPD_ADC.dval
        '''
        print('PowerInputCali')
        PDADC = Ain(self.b, 'RX_MPD_ADC')
        self.CaliCondition.SetASEVOA(0)  ##close noise
        self.Common.ModuleRxPowerSet(1, 0.5)
        VOA_Init = self.CaliCondition.GetRxVOA()
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("PowerInputCali\n")
            DataFile.write("{},{}\n".format('PowerADC', 'PowerMon'))
            DataFile.flush()

        PowerMon = []
        PowerADC = []

        for i in range(5):
            VOA_set = VOA_Init + 6 * i
            self.CaliCondition.SetRxVOA(VOA_set)
            PowerADC.append(PDADC.dval)
            PowerMon.append(self.CaliCondition.ReadRxPower())
            if Path != None:
                DataFile.write("{},{}\n".format(PowerADC[i], PowerMon[i]))
                DataFile.flush()

        [k, b] = self.curvefit(PowerADC, PowerMon, 1)

        if Path != None:
            DataFile.write("CaliData:,")
            DataFile.write("{},{}\n".format(k, b))
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()

        return [k, b]

    def PowerSignalCali(self, Path=None, GcLimit=None):
        '''

        :param Path: path to save SweepData
        :param GcLimit: limit range of mean TIA.GA
        :return:[list(coeff), PIRecord], coeff
        '''
        if GcLimit is None:
            GcLimit = [0.4, 2.2]
        b = self.b

        GAList = [Ain(self.b, 'GA_XI'), Ain(self.b, 'GA_XQ'), Ain(self.b, 'GA_YI'), Ain(self.b, 'GA_YQ')]

        self.CaliCondition.SetASEVOA(0)  ##close noise
        print('PowerSignalCali')
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("PowerSignalCali\n")
            DataFile.write("{},{}\n".format('PowerADC', 'PowerMon'))

        self.Common.ModuleRxPowerSet(1, 0.5)
        VOAInit = self.CaliCondition.GetRxVOA()
        PowerMon = []
        PowerADC = []
        PIRecord = []
        for i in range(45):

            VOASet = VOAInit + i * 1
            self.CaliCondition.SetRxVOA(VOASet)
            time.sleep(0.5)
            RxPower = self.CaliCondition.ReadRxPower()
            Adc = 0
            for lane in range(4):
                Adc = Adc + GAList[lane].aval
            Adc = Adc / 4

            if Adc > GcLimit[1] or RxPower < -30:
                break

            if Adc > GcLimit[0] and Adc < GcLimit[1]:
                PowerADC.append(Adc)
                PowerMon.append(RxPower)
                print('%1.5f\t %2.5f' % (Adc, RxPower))
                if Path != None:
                    DataFile.write("{},{}\n".format(Adc, RxPower))
                    DataFile.flush()

            if i == 11:
                PIRecord = self.Rx_PIRecord(2)

        coeff = self.curvefit(PowerADC, PowerMon, 6)

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(coeff)):
                DataFile.write("{},".format(coeff[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()

        return [list(coeff), PIRecord]

    def Rx_VOAInit(self):
        '''
        :return: RxVoA voltage in [4.0,3.0] while Rxsignal Power is max(GA is min)
        '''
        print('RxVOAInit')
        VOADAC = Aout(self.b, 'RX_VOA_DAC')

        RxVOAVolList = np.arange(4.0, 3.0, -0.1)

        PowerMax = 2.5
        PowerMaxIndex = 0
        for i in range(len(RxVOAVolList)):
            VOADAC.aval = RxVOAVolList[i]
            time.sleep(2)
            RxSignalPwr = self.Common.GetGAAvg()
            print(round(RxVOAVolList[i], 3), round(RxSignalPwr, 3), sep='\t')
            if RxSignalPwr < PowerMax:
                PowerMax = RxSignalPwr
                PowerMaxIndex = i  # GA min point
        print('VOAMin', RxVOAVolList[PowerMaxIndex])
        VOADAC.aval = RxVOAVolList[PowerMaxIndex]
        return RxVOAVolList[PowerMaxIndex]

    def Rx_VOASweep(self, Path=None, SiopCoeff=None):
        '''
        get RXVOA Volt(max_volt) of max-signal-power, then CaliVolList is np.arange(max_volt, max_volt-2.4, -0.4),
        then calc related CaliAttList(VOA attenuation list)
        :param Path:  path to save SweepData
        :param SiopCoeff: siop coeff of TIA.GA
        :return: [CaliAttList, CaliVolList], np array(7), from max signal power
        '''
        print('RxVOALoopSweep')

        VOADAC = Aout(self.b, 'RX_VOA_DAC')

        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("RxVOALoopSweep\n")
            DataFile.write("{},{}\n".format('RxVOADac', 'SiopDDM'))

        self.CaliCondition.SetASEVOA(0)  ##close noise
        self.Common.ModuleRxPowerSet(-10, 0.5)

        PowerMax = -40
        PowerMaxIndex = 0
        RxVOAVolList = np.arange(4.0, 0.5, -0.1)
        SiopList = []

        CaliAttList = np.zeros(7)
        CaliVolList = np.zeros(7)

        VOADAC.aval = RxVOAVolList[0]
        time.sleep(2)
        RxSignalPwrInit = self.Common.GetSiopDDM(SiopCoeff)
        for i in range(len(RxVOAVolList)):
            VOADAC.aval = RxVOAVolList[i]
            time.sleep(2)
            RxSignalPwr = self.Common.GetSiopDDM(SiopCoeff)
            if RxSignalPwr < -40 or RxSignalPwr > 0:
                continue

            if RxSignalPwr > PowerMax:
                PowerMax = RxSignalPwr
                PowerMaxIndex = i

            if (RxSignalPwr - RxSignalPwrInit) < - 4 or (PowerMax - RxSignalPwr) > 18:
                break

            SiopList.append(RxSignalPwr)
            RxSignalPwrInit = RxSignalPwr
            print("%2.2f\t%.5f" % (RxVOAVolList[i], RxSignalPwr))
            if Path != None:
                DataFile.write("{},{}\n".format(RxVOAVolList[i], RxSignalPwr))

        VOADAC.aval = RxVOAVolList[PowerMaxIndex]

        Index = 0
        for i in range(7):
            Index = PowerMaxIndex + 4 * i
            if Index >= len(SiopList):
                Index = len(SiopList) - 1

            CaliAttList[6 - i] = PowerMax - SiopList[Index]
            CaliVolList[6 - i] = RxVOAVolList[Index]

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(CaliAttList)):
                DataFile.write("{},".format(CaliAttList[i]))
                DataFile.flush()
            DataFile.write("\n")

            for i in range(len(CaliAttList)):
                DataFile.write("{},".format(CaliVolList[i]))
                DataFile.flush()
            DataFile.write("\n")

            DataFile.flush()
            DataFile.close()
        return [CaliAttList, CaliVolList]

    def VGAInit(self):
        b = self.b
        apc = APC(b)
        VOADAC = Aout(b, 'TX_VOA_DAC')
        VGADAC = Aout(b, 'ABC_VGA_R')
        PDADC = Ain(b, 'MZ_MPD_DC_ADC')

        apc.service = 0
        time.sleep(1)
        VOADAC.aval = 0
        time.sleep(2)
        CDMPower = self.CaliCondition.ReadTxPower()
        CDMPowerADC = PDADC.aval
        PD_RES = CDMPowerADC / 20 / (10 ** (CDMPower / 10)) * 1e3
        VGASet = round(50 / PD_RES)
        # b.mdio_write(0xd44b, round(392.157 * VGASet))
        self.Common.SetVga(round(392.157 * VGASet))
        apc.service = 1
        print('VGAInit:', round(392.157 * VGASet))

    def VGA_GetParentDemod(self, Cycle):
        b = self.b
        abc = ABC(b)

        HeaterDac = [Aout(b, 'PH_XP_DAC'), Aout(b, 'PH_YP_DAC')]
        HeaterChan = [0, 3]

        DacInit = [HeaterDac[0].aval, HeaterDac[1].aval]

        DemodValList = []
        for lane in range(2):
            HeaterDac[lane].aval = DacInit[lane] + 0.05
            time.sleep(0.5)
            for i in range(Cycle):
                DemodValList.append(abs(abc.curr_demod(HeaterChan[lane])))
                time.sleep(0.2)
            HeaterDac[lane].aval = DacInit[lane] - 0.05
            time.sleep(0.5)
            for i in range(Cycle):
                DemodValList.append(abs(abc.curr_demod(HeaterChan[lane])))
                time.sleep(0.2)
            HeaterDac[lane].aval = DacInit[lane]

        return sum(DemodValList) / (Cycle * 4)

    def VGAOptimize(self, Path, DemodTar, DemodOffset):
        b = self.b
        abc = ABC(b)

        abc.enDacSet = 0
        VgaBase = 392.157
        StepLst = 6 * 392.157
        VgaValLst = self.Common.GetVga()
        DemodLst = self.VGA_GetParentDemod(4)
        CaliVGA = VgaValLst

        if VgaValLst >= 19000:
            StepLst = - StepLst

        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("VGAOptimize\n")

        print('VGASet:%d\t Demod:%f' % (VgaValLst, DemodLst))
        if abs(DemodTar - DemodLst) < DemodOffset:
            CaliVGA = VgaValLst
        else:
            for i in range(50):
                VgaValCur = round(VgaValLst + StepLst)

                self.Common.SetVga(VgaValCur)
                time.sleep(1)
                DemodCur = self.VGA_GetParentDemod(4)
                print('VGASet:%d\t Demod:%f' % (VgaValCur, DemodCur))

                if Path != None:
                    DataFile.write("{},{}\n".format(VgaValCur, DemodCur))
                    DataFile.flush()

                if (VgaValCur <= 0 and DemodCur > DemodTar) or (VgaValCur >= 19000 and DemodCur < DemodTar):
                    CaliVGA = VgaValCur
                    break
                if abs(DemodTar - DemodCur) < DemodOffset:
                    CaliVGA = VgaValCur
                    break
                else:
                    k = (DemodCur - DemodLst) / (VgaValCur - VgaValLst)
                    b = DemodCur - k * VgaValCur
                    try:
                        VgaValCalc = (DemodTar - b) / k
                        if (VgaValCalc - VgaValCur) < 393 and VgaValCalc > VgaValCur:
                            VgaValCalc = VgaValCur + 393
                        elif VgaValCur - VgaValCalc < 393 and VgaValCalc < VgaValCur:
                            VgaValCalc = VgaValCur - 393
                    except:
                        if VgaValCalc > VgaValCur:
                            VgaValCalc = VgaValCur + 393
                        else:
                            VgaValCalc = VgaValCur - 393

                    if VgaValCalc < 0:
                        VgaValCalc = 0

                    if VgaValCalc > 19000:
                        VgaValCalc = 19000

                    StepLst = VgaValCalc - VgaValCur
                    VgaValLst = VgaValCur

        abc.enDacSet = 1
        return CaliVGA

    def TX_HighSrPreEmphasis(self, PreEmp):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        print("Tx PreEmphasis")
        coeffs_temp = PreEmp[0:(len(PreEmp) - 1)] + PreEmp[::-1]
        coeff = [0] * (30 - len(PreEmp)) + coeffs_temp + [0] * (31 - len(PreEmp))
        coeffs = [x & 0xFF for x in coeff]
        print(coeffs)
        for i in range(4):
            ca.SetLineEgressHighSrPreEmphasis(lane=i, coefficients=coeffs, enable=1)

    def TX_LowSrFilterCoeff(self, coeffInit):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        print('TX LowSrFilterCoeff')
        coeff = [x & 0x1FF for x in coeffInit]
        ca.SetLineEgressLowSrFilterCoefficients(0, coeff)
        ca.SetLineEgressLowSrFilterCoefficients(1, coeff)
        ca.SetLineEgressLowSrFilterCoefficients(2, coeff)
        ca.SetLineEgressLowSrFilterCoefficients(3, coeff)
        return coeffInit

    def Tx_DriverPKDTarSet(self, Tar, DacSetInit, offset, StepInit):
        '''
        adjust gain of 4 lane till peak detector reach target
        :param Tar: Peak detector target
        :param DacSetInit: Gain init val
        :param offset: peak detector error
        :param StepInit: Gain adjust step
        :return:
        '''
        b = self.b
        DriverSpi = DriverSPI(b)
        print("Tx DriverPKD TargetSet")
        CaliData = []
        Sta = [0, 0, 0, 0]
        for lane in range(4):
            print('chan:', lane)
            pkd_0 = DriverSpi.peak_detector(lane)
            if abs(pkd_0 - Tar) <= offset:
                CaliData.append(DriverSpi.gain_get(lane))
                Sta[lane] = 1
                continue
            else:
                DacSet = DacSetInit
                DriverSpi.gain_set(lane, DacSet)
                time.sleep(1)
                pkd_0 = self.Tx_DriverPeakingRecord([lane])[0]
                print(DacSet, pkd_0)
                if pkd_0 > Tar:
                    Step = -StepInit
                else:
                    Step = StepInit
                i = 0
                while (i < 20):
                    i = i + 1
                    DacSet = DacSet + Step
                    if DacSet > 400:
                        Sta[lane] = 0
                        break
                    if DacSet < 15:
                        DacSet = 15
                        break

                    DriverSpi.gain_set(lane, DacSet)
                    time.sleep(1)
                    pkd_1 = self.Tx_DriverPeakingRecord([lane])[0]
                    print(DacSet, pkd_1)
                    if abs(pkd_1 - Tar) <= offset:
                        CaliData.append(DacSet)
                        Sta[lane] = 1
                        break
                    else:
                        k = (pkd_1 - pkd_0) / Step  # only 2 points fit may cause error
                        b = pkd_1 - k * DacSet
                        try:
                            DacCalc = (Tar - b) / k
                            Step = int(DacCalc - DacSet)
                        except:
                            Step = StepInit

                    pkd_0 = pkd_1
        return Sta

    def Tx_DriverBalance(self, Path=None, Step=4, TarOffset=0.2):
        '''
        adjust gain of other 3 lanes to reach the TXpower of only lane 0 working
        :param Path:
        :param Step:
        :param TarOffset:
        :return:
        '''
        cdm = DriverSPI(self.b)
        abc = ABC(self.b)
        apc = APC(self.b)
        VOADAC = Aout(self.b, 'TX_VOA_DAC')

        print("Tx Driver Balance Cali")
        print('Driver:', cdm.vendor)
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("DriverType:" + cdm.vendor + "\n")
            DataFile.write("Tx_DriverBalanceSweepData\n")
            DataFile.write("{},{},{},{}\n".format('PowerAdjust', 'lane', 'Gain', 'Power'))
            DataFile.flush()

            # apc.service = 0
        # abc.service = 0
        time.sleep(1)
        CaliData = []
        PowerChildInit = 0
        for lane in range(4):
            print("chan:", lane)
            MuteList = [1, 1, 1, 1]
            MuteList[lane] = 0
            self.Common.Tx_MuteApi(MuteList) #mute other 3 lanes

            # MuteList = [0xE, 0xD, 0xB, 0x7]            
            # self.b.mdio_write(0x901b, int(MuteList[lane]))
            time.sleep(2)

            if lane == 0:
                PowerChildInit = self.CaliCondition.ReadTxPower()
                CaliData.append(cdm.gain_get(lane))
                if Path != None:
                    DataFile.write("{},{},{},{}\n".format('PowerAdjust', lane, CaliData[0], PowerChildInit))
                    DataFile.flush()

            else:
                PowerChildLst = self.CaliCondition.ReadTxPower()
                # print(PowerChildLst)
                if abs(PowerChildLst - PowerChildInit) < TarOffset:
                    continue
                else:
                    if PowerChildLst > PowerChildInit:
                        DrvStep = -5
                    else:
                        DrvStep = 5

                    GainSet = cdm.gain_get(lane)
                    for i in range(30):
                        GainSet = GainSet + DrvStep
                        cdm.gain_set(lane, GainSet)
                        time.sleep(2)
                        PowerChildCur = self.CaliCondition.ReadTxPower()
                        # print(GainSet, PowerChildCur, PowerChildInit, sep = '\t')
                        if Path != None:
                            DataFile.write("{},{},{},{}\n".format('PowerAdjust', lane, GainSet, PowerChildCur))
                            DataFile.flush()
                        if abs(PowerChildCur - PowerChildInit) < TarOffset:
                            CaliData.append(GainSet)
                            break
                        else:
                            k = (PowerChildCur - PowerChildLst) / DrvStep # only 2 points fit may cause error
                            b = PowerChildCur - k * GainSet
                            try:
                                DacCalc = (PowerChildInit - b) / k
                            except:
                                DacCalc = Step
                            DrvStep = round(DacCalc - GainSet)
                            # print(k,b,DrvStep)
                        PowerChildLst = PowerChildCur

        self.Common.Tx_MuteApi([0, 0, 1, 1])
        time.sleep(2)
        PowerX = self.CaliCondition.ReadTxPower()
        self.Common.Tx_MuteApi([1, 1, 0, 0])
        time.sleep(2)
        PowerY = self.CaliCondition.ReadTxPower()
        self.Common.Tx_MuteApi([0, 0, 0, 0])
        time.sleep(5)
        print('PowerX:%1.3f\t PowerY:%1.3f' % (PowerX, PowerY))
        # apc.service = 1
        # abc.service = 63

    def Tx_DriverGainSweep(self, Path=None, scope=20, Step=4):
        b = self.b
        cdm = DriverSPI(b)
        TimeWait = 2

        print("Tx DriverGain Sweep")
        print('Driver:', cdm.vendor)
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("DriverType:" + cdm.vendor + "\n")
            DataFile.write("Tx_DriverGainSweepData\n")
            DataFile.flush()

        CaliData = []

        for lane in range(4):
            print("chan:", lane)
            skew_mid = cdm.gain_get(lane)

            if skew_mid - scope < 20:
                Daclist = np.arange(20, skew_mid + scope, Step)
            else:
                Daclist = np.arange(skew_mid - scope, skew_mid + scope, Step)

            cdm.gain_set(lane, Daclist[0])
            time.sleep(TimeWait * 2)
            if Path != None:
                DataFile.write(str(lane) + ",Ber\n")

            ber = np.zeros(len(Daclist))
            for i in range(len(Daclist)):
                cdm.gain_set(lane, Daclist[i])
                time.sleep(TimeWait)
                ber[i] = self.Common.GetFecBer()
                print("%3d\t%.5f" % (Daclist[i], ber[i]))

                if Path != None:
                    DataFile.write("{},{}\n".format(Daclist[i], ber[i]))
                    DataFile.flush()

            [BerNew, DaclistNew] = self.BerDeleteVal(ber, Daclist)

            coeff = self.curvefit(DaclistNew, np.log10(BerNew), 2)
            Dac_cali = round(-coeff[1] / 2 / coeff[0])
            Dac_cali = self.Threshold(Dac_cali, max(Daclist), min(Daclist))
            cdm.gain_set(lane, int(Dac_cali))
            CaliData.append(Dac_cali)

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        return CaliData

    def Tx_CdmPowerAdjust(self, Path, DrvGainStep, CdmPowerTar, IL_Deta):
        b = self.b
        cdm = DriverSPI(b)
        apc = APC(b)
        VOADAC = Aout(b, 'TX_VOA_DAC')
        SOADAC = Aout(b, 'SOA_DAC')

        # apc.service = 0        
        VOADAC.aval = 0

        print('Tx_CDMPowerAdjust')
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("{}".format('Tx_CDMPowerAdjust'))

        DrvGainInit = self.Tx_DriverGainRecord(1)
        SOASet = 0.25
        SOAStep = 0.025
        SOAFlag = 0
        TarPowerOffset = 0.25
        AdjustTarget = CdmPowerTar + IL_Deta

        for Cycle in range(30):
            TxPowerCur = self.CaliCondition.ReadTxPower()
            print(SOASet, TxPowerCur)
            if AdjustTarget < TxPowerCur < TarPowerOffset + AdjustTarget:
                SOAFlag = 0
                break
            else:
                if TxPowerCur > AdjustTarget:
                    SOAFlag = -1
                else:
                    SOAFlag = 1

            SOASet = SOASet + SOAStep * SOAFlag

            if SOASet <= 0.1:
                SOASet = 0.1
                SOADAC.aval = SOASet
                SOAFlag = 0

            if SOASet >= 0.5:
                SOASet = 0.5
                SOADAC.aval = SOASet
                DrvGainStepCur = DrvGainStep
                DrvGainIncreaseCnt = 0
                for i in range(int(50 / DrvGainStep)):
                    DrvGainIncreaseCnt = DrvGainIncreaseCnt + DrvGainStepCur
                    DrvGainSet = [int(x + DrvGainIncreaseCnt) for x in DrvGainInit]
                    self.Common.SetDrvGain(DrvGainSet)
                    time.sleep(2)
                    TxPowerCur = self.CaliCondition.ReadTxPower()
                    if i == 0:
                        TxPowerLst = TxPowerCur
                    else:
                        try:
                            DrvGainStepCur = int(
                                round((AdjustTarget - TxPowerCur) / (TxPowerCur - TxPowerLst) * DrvGainStep))
                            if DrvGainStepCur == 0:
                                DrvGainStepCur = 1
                        except:
                            DrvGainStepCur = DrvGainStep
                        TxPowerLst = TxPowerCur

                    if Path != None:
                        DataFile.write("{},{},{},{}\n".format(SOASet, i, DrvGainIncreaseCnt, TxPowerCur))
                    print('DrvGain adjust:(i,DrvGainIncreaseCnt,SOASet,Txpower)\t', i, DrvGainIncreaseCnt, SOASet,
                          TxPowerCur)
                    # print(CdmPowerTar,TarPowerOffset + CdmPowerTar)
                    if AdjustTarget < TxPowerCur < TarPowerOffset + AdjustTarget:
                        SOAFlag = 0
                        break
                    if i == (int(50 / DrvGainStep) - 1):
                        print('Tx Power Target Error, Please check!!!')
                        SOAFlag = 0
            else:
                SOADAC.aval = SOASet
            time.sleep(1)

            if SOAFlag == 0:
                break

        print('SOA Cali search...')
        VOADAC.aval = 1.25
        TarOffset = 0.1
        SOAStepInit = -0.05
        SOAStepCalc = SOAStepInit
        TxPowerInit = self.CaliCondition.ReadTxPower()
        TxPowerCur = TxPowerInit
        TxPowerlst = TxPowerCur

        for i in range(20):
            SOASet = SOASet + SOAStepCalc
            SOADAC.aval = SOASet
            time.sleep(1)
            TxPowerCur = self.CaliCondition.ReadTxPower()
            try:
                k = (TxPowerCur - TxPowerlst) / (SOAStepCalc)
                b = TxPowerCur - k * SOASet
                SOACalc = round((TxPowerInit - IL_Deta - TarOffset / 2 - b) / k, 3)
                if SOACalc > 0.5:
                    SOACalc = 0.5
                if SOACalc < 0.1:
                    SOACalc = 0.1
                SOAStepCalc = SOACalc - SOASet
            except:
                SOAStepCalc = SOAStepInit

            TxPowerlst = TxPowerCur

            print('SOA:%.3f\tTxPower:%2.3f' % (SOASet, TxPowerCur))
            if 0 < (TxPowerInit - IL_Deta - TxPowerCur) < TarOffset:
                break

        DriverGain = self.Tx_DriverGainRecord(1)
        DrvPkd = self.Tx_DriverPeakingRecord([0, 1, 2, 3])
        SOA = round(SOASet * 1000)
        # apc.service = 1
        if Path != None:
            DataFile.write(
                "{},{},{},{},{}\n".format('DriverGain', DriverGain[0], DriverGain[1], DriverGain[2], DriverGain[3]))
            DataFile.write("{},{},{},{},{}\n".format('DrvPkd', DrvPkd[0], DrvPkd[1], DrvPkd[2], DrvPkd[3]))
            DataFile.write("{},{}\n".format('SOA', SOA))
            DataFile.flush()
            DataFile.close()
        return [DriverGain, DrvPkd, SOA]

    def Tx_Max_Max_MAX(self, Path, min_min_quad, HeaterDacRecordList, SOASet, Child_Vpi, Parent_Vpi):
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("{}\n".format('Tx_Max_Max_MAX'))

        VGADefault = self.b.mdio_read(0xd44b)
        if VGADefault / 5 < 392:
            self.b.mdio_write(0xd44b, 400)
        else:
            self.b.mdio_write(0xd44b, int(VGADefault / 5))

        VOADAC = Aout(self.b, 'TX_VOA_DAC')
        SOADAC = Aout(self.b, 'SOA_DAC')

        ParentLaneList = [2, 5]
        ChildLaneList = [[0, 1], [3, 4]]
        CheckChildLaneList = [[1, 2], [4, 5], [1, 2, 4, 5]]  ##X, Y, XY
        MuteList = [[1, 1, 0, 0], [0, 0, 1, 1], [1, 1, 1, 1]]

        # self.apc.service = 0
        self.abc.service = 0b110110

        VOADAC.aval = 0
        SOADAC.aval = SOASet
        time.sleep(0.5)
        MinMinQuadTxPower = self.CaliCondition.ReadTxPower()
        MaxMaxMaxTxPowerList = [0, 0, 0]
        PolarizationNameList = ['max_X', 'max_Y', 'max_max_max']

        for Polarization in range(2, -1, -1):  ## the order: max_max_max: ALL, Y, X
            print('Find:', PolarizationNameList[Polarization])
            self.Common.Tx_MuteApi(MuteList[Polarization])

            for k in CheckChildLaneList[2]:
                if k in CheckChildLaneList[Polarization]:
                    self.abc.polarity_set(k, 0)
                else:
                    self.abc.polarity_set(k, 1)

            if HeaterDacRecordList[Polarization] == None:
                if Polarization == 2:
                    MaxMaxMaxGuess = self.Common.GetMaxMaxMaxPointFromMinMinQuad(min_min_quad, Child_Vpi)
                    self.Common.HeaterDacSet(MaxMaxMaxGuess)
                SweepFlag = 1
            else:
                SweepFlag = 0
                self.Common.HeaterDacSet(HeaterDacRecordList[Polarization])
            time.sleep(5)

            i = 0
            while (i < 60):
                print('check cycle:', i)
                if self.abc.stage_get_all() & 0b110110 == 0b110110:
                    HeaterDacRecord = self.Common.HeaterDacGet()
                    break
                else:
                    if Polarization == 0:
                        CheckFlagTarget = 0b11
                    elif Polarization == 1:
                        CheckFlagTarget = 0b11000
                    else:
                        CheckFlagTarget = 0b11011
                    i = i + 1
                    time.sleep(1)
                    if i == 60:
                        flag = 0
                        HeaterDacRecord = self.Common.HeaterDacGet()
                        for lane in ChildLaneList[Polarization]:
                            for n in range(-1, 2, 1):
                                if abs(HeaterDacRecord[lane] - min_min_quad[lane] - (2 * n + 1) * Child_Vpi) < 0.1:
                                    flag = flag + (1 << lane)
                                    break
                        if flag != CheckFlagTarget:
                            print('Search Max point fail...')
                            return 0

            if 0 != self.Common.HeaterDacCheck(HeaterDacRecord, Child_Vpi, Parent_Vpi, 'Child'):
                HeaterDacRecord = self.Common.HeaterDacGet()

            if Polarization == 2:
                for ParentLane in ParentLaneList:
                    if SweepFlag == 1:
                        ParentScope = Parent_Vpi
                        ParentDacInit = min_min_quad[ParentLane]
                    else:
                        ParentScope = 0.1
                        ParentDacInit = HeaterDacRecordList[2][ParentLane]

                    [DacSearch, MaxTxPower] = self.HeaterDacSweep(Path, ParentLane, ParentDacInit, ParentScope, 0.02,
                                                                  'max')

                MaxMaxMaxTxPowerList[2] = MaxTxPower
                HeaterDacRecordList[2] = self.Common.HeaterDacGet()
                if SweepFlag == 1:
                    HeaterDacRecordList[0] = HeaterDacRecordList[2][0:3] + min_min_quad[3:6]
                    HeaterDacRecordList[1] = min_min_quad[0:3] + HeaterDacRecordList[2][3:6]
            else:
                if SweepFlag == 1:
                    ParentScope = Parent_Vpi / 2
                else:
                    ParentScope = 0.1

                ParentLane = ParentLaneList[Polarization]
                [DacSearch, MaxTxPower] = self.HeaterDacSweep(Path, ParentLane, HeaterDacRecordList[2][ParentLane],
                                                              ParentScope, 0.02, 'max')
                MaxMaxMaxTxPowerList[Polarization] = MaxTxPower
                HeaterDacRecordList[Polarization] = self.Common.HeaterDacGet()

            if 0 != self.Common.HeaterDacCheck(HeaterDacRecord, Child_Vpi, Parent_Vpi, 'Child'):
                HeaterDacRecord = self.Common.HeaterDacGet()
                # print(HeaterDacRecordList)

        self.Common.Tx_MuteApi([0, 0, 0, 0])
        self.cdm.squelch_all = 0
        self.abc.service = 0
        self.b.mdio_write(0xd44b, VGADefault)
        self.abc.polarity_set(1, 1)
        self.abc.polarity_set(2, 1)
        self.abc.polarity_set(4, 1)
        self.abc.polarity_set(5, 1)
        self.Common.HeaterDacSet(min_min_quad)
        self.abc.service = 0b111111
        time.sleep(5)
        i = 0
        while (i < 60):
            print('check cycle:', i)
            if self.abc.stage_get_all() == 0x3f:
                # self.apc.service = 1
                break
            else:
                i = i + 1
                time.sleep(1)
                if i == 30:
                    print('ABC Lock fail...')
                    return 0

        if Path != None:
            LockPointName = ['max_X', 'max_Y', 'max_max_max']
            for i in range(3):
                DataFile.write("{}\n".format(LockPointName[i]))
                k = 0
                for lane in ['PH_XI_DAC', 'PH_XQ_DAC', 'PH_XP_DAC', 'PH_YI_DAC', 'PH_YQ_DAC', 'PH_YP_DAC']:
                    DataFile.write("{},{}\n".format(lane, HeaterDacRecordList[i][k]))
                    k = k + 1
                k = 0
            for i in ['max_X', 'max_Y', 'MAXMAXMAX']:
                DataFile.write("{},{},{}\n".format('MaxMaxMaxTxPower', i, MaxMaxMaxTxPowerList[k]))
                k = k + 1
            DataFile.write("{},{}\n".format('MinMinQuadTxPower', MinMinQuadTxPower))
        return [MaxMaxMaxTxPowerList, MinMinQuadTxPower, HeaterDacRecordList]

    def HeaterDacSweep(self, Path, lane, DacInit, Scope, Step, SearchIndex):
        print('Tx_HeaterDacSweep')
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("{},{}\n".format('Tx_HeaterDacSweep', lane))

        b = self.b
        HeaterDacList = [Aout(b, 'PH_XI_DAC'), Aout(b, 'PH_XQ_DAC'), Aout(b, 'PH_XP_DAC'),
                         Aout(b, 'PH_YI_DAC'), Aout(b, 'PH_YQ_DAC'), Aout(b, 'PH_YP_DAC')]

        TxPowerList = []
        DacSearchCount = 0
        DacSearch = None

        DacRangeList = np.arange(DacInit - Scope, DacInit + Scope + Step, Step)
        HeaterDacList[lane].aval = DacRangeList[0]
        time.sleep(3)
        TxPower = self.CaliCondition.ReadTxPower()
        TxPowerSearch = [TxPower, TxPower]

        i = 0
        for DacSet in DacRangeList:
            HeaterDacList[lane].aval = DacSet
            time.sleep(2)
            TxPower = self.CaliCondition.ReadTxPower()
            print(round(DacSet, 3), round(TxPower, 3), sep='\t')
            if Path != None:
                DataFile.write("{},{}\n".format(DacSet, TxPower))

            TxPowerList.append(TxPower)

            if SearchIndex == 'max':
                if TxPower > TxPowerSearch[1]:  # max
                    i = i + 1
                    TxPowerSearch[1] = TxPower
                    DacSearch = DacSet
                    DacSearchCount = 0
                else:
                    DacSearchCount = DacSearchCount + 1
            elif SearchIndex == 'min':
                if TxPower < TxPowerSearch[0]:  # min
                    i = i + 1
                    TxPowerSearch[0] = TxPower
                    DacSearch = DacSet
                    DacSearchCount = 0
                else:
                    DacSearchCount = DacSearchCount + 1
            if DacSearchCount >= 2 and i >= 2:
                break

        [x, y] = self.Polynomial_2ord_DataProcessing(DacRangeList, TxPowerList, DacSearch, 2)
        coeff = np.polyfit(x, y, 2)
        DacSearch = round(-coeff[1] / 2 / coeff[0], 3)
        MaxTxPower = coeff[0] * DacSearch ** 2 + coeff[1] * DacSearch + coeff[2]
        HeaterDacList[lane].aval = DacSearch

        if Path != None:
            DataFile.write("{},{}\n".format('SweepResult', MaxTxPower))
            DataFile.flush()
            DataFile.close()
        return [DacSearch, MaxTxPower]

    def Tx_HeaterDacRecord(self, Path, HeaterList):
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("HeaterDacRecord:,", Index)
            for i in range(len(HeaterList)):
                DataFile.write("{},".format(HeaterList[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        return HeaterList

    def Tx_DriverPeakingRecord(self, LaneList):
        '''
        :param LaneList: CDM lane
        :return: CDM PeakingList related to LaneList(mean val without min/max)
        '''
        b = self.b
        cdm = DriverSPI(b)

        PeakingList = []
        for lane in LaneList:
            Peaking = []
            for i in range(5):
                Peaking.append(cdm.peak_detector(lane))
                time.sleep(0.5)
            MaxVal = max(Peaking)
            MinVal = min(Peaking)
            Peaking.remove(MaxVal)
            Peaking.remove(MinVal)
            PeakingList.append(int(round(sum(Peaking) / 3)))
        return PeakingList

    def Tx_DriverGainRecord(self, cycle=1):
        '''
        :param cycle: average cycle
        :return: CDM GainList[4]
        '''
        b = self.b
        cdm = DriverSPI(b)

        GainList = []
        for lane in range(4):
            gain = 0
            for i in range(cycle):
                gain = gain + cdm.gain_get(lane)
            gain = int(round(gain / cycle))
            GainList.append(gain)
        return GainList

    def Rx_PIRecord(self, cycle=1):
        '''
        :param cycle: average cycle
        :return: TIA PeakingList[4] of [PI_XI,PI_XQ,PI_YI,PI_YQ].aval
        '''
        b = self.b

        PIAdcList = [Ain(b, 'PI_XI'), Ain(b, 'PI_XQ'), Ain(b, 'PI_YI'), Ain(b, 'PI_YQ')]

        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + PIAdcList[lane].aval
            Peaking = round(Peaking / cycle, 4)
            PeakingList.append(Peaking)
        return PeakingList

    def OSNRMonSweep(self, Path, OSNRInit, BerTH, RxPower, SiopCoeff):
        b = self.b
        ddm = DDM(b)

        RxPowerOffset = 0.1
        SweepPoint = 12

        print("OSNR Sweep")
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("OSNR Sweep Data\n")

            # [OSNRInit, BerTH] = self.TestCase.OSNRToleranceTest(OSNRInit, BerTH, RxPower)

        for i in range(10):
            self.Common.ModuleOSNRSet(OSNRInit + i * 0.5, 0.1)
            self.Common.ModuleRxPowerSet(RxPower, RxPowerOffset)
            if self.Common.GetMSEAvg(1) != 0:
                break

        ASEVOAInit = self.CaliCondition.GetASEVOA()
        VOAStep = round((30 - OSNRInit) / SweepPoint, 1)
        if VOAStep < 1:
            VOAStep = 1

        MSEList = []
        OSNRMonList = []
        SiopList = []

        for i in range(SweepPoint + 1):
            if i != 0:
                ASEVOASet = ASEVOAInit - i * VOAStep
                self.CaliCondition.SetASEVOA(ASEVOASet)
            self.Common.ModuleRxPowerSet(RxPower, RxPowerOffset)
            time.sleep(1)
            OSNRMon = self.CaliCondition.ReadOSNR()

            if OSNRMon > 35:
                break

            # MSE = self.Common.GetMSEAvg(1)
            MSE = self.Common.GetMSEAvg_RegValue(2)
            Siop = self.Common.GetSiopDDM(SiopCoeff)
            print('Siop:%2.8f\tMSE:%2.8f\tOSNR:%2.8f' % (Siop, MSE, OSNRMon))
            if Path != None:
                DataFile.write("{},{},{}\n".format(Siop, MSE, OSNRMon))
                DataFile.flush()

            MSEList.append(MSE)
            OSNRMonList.append(OSNRMon)
            SiopList.append(Siop)

        if Path != None:
            DataFile.flush()
            DataFile.close()
        SiopAvg = sum(SiopList) / len(SiopList)
        coeff = self.curvefit(MSEList, OSNRMonList, 4)

        return [SiopAvg] + list(coeff)

    def Tx_SkewSet(self, SkewInit=None, XY_Offset=0):
        '''
        set current LineEgressSkew[] via dsp.api
        '''
        if SkewInit is None:
            SkewInit = [0, 0, 0, 0]
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)

        TransceiverModeRegVal = self.b.mdio_read(0x900b)
        if (TransceiverModeRegVal >> 10) & 3 == 1:
            ca.SetLineEgressHighSrLaneSkew(0, SkewInit[0])
            ca.SetLineEgressHighSrLaneSkew(1, SkewInit[1])
            ca.SetLineEgressHighSrLaneSkew(2, SkewInit[2] + int(XY_Offset * 192))
            ca.SetLineEgressHighSrLaneSkew(3, SkewInit[3] + int(XY_Offset * 192))
        else:
            ca.SetLineEgressLowSrLaneSkew(0, SkewInit[0], 0)
            ca.SetLineEgressLowSrLaneSkew(1, SkewInit[1], 0)
            ca.SetLineEgressLowSrLaneSkew(2, SkewInit[2] + int(XY_Offset * 512), 0)
            ca.SetLineEgressLowSrLaneSkew(3, SkewInit[3] + int(XY_Offset * 512), 0)

    def Tx_SkewGet(self):
        '''
        :return current LineEgressSkew[] via dsp.api
        '''
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)

        Skew = []
        TransceiverModeRegVal = self.b.mdio_read(0x900b)
        if (TransceiverModeRegVal >> 10) & 3 == 1:
            for i in range(4):
                Skew.append(ctypes.c_int16(ca.GetLineEgressHighSrLaneSkew(i)['skew']).value)
        else:
            for i in range(4):
                Skew.append(ctypes.c_int16(ca.GetLineEgressLowSrLaneSkew(i)['skew']).value)
        return Skew

    def Tx_SkewSweepTmp(self, SkewInit=None, scope=0.1, step=0.02):

        if SkewInit is None:
            SkewInit = [0, 0, 0, 0]
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)

        TransceiverModeRegVal = self.b.mdio_read(0x900b)
        if (TransceiverModeRegVal >> 10) & 3 == 1:
            ApiSetName = ca.SetLineEgressHighSrLaneSkew
            Index = 192
        else:
            ApiSetName = ca.SetLineEgressLowSrLaneSkew
            Index = 512

        skewlist = np.arange(- 0, scope + step, step)
        if Index == 192:
            ApiSetName(2, SkewInit[2] + int(skewlist[0] * Index))
            ApiSetName(3, SkewInit[3] + int(skewlist[0] * Index))
        else:
            ApiSetName(2, SkewInit[2] + int(skewlist[0] * Index), 0)
            ApiSetName(3, SkewInit[3] + int(skewlist[0] * Index), 0)
        time.sleep(5)

        ber = np.zeros(len(skewlist))
        for i in range(len(skewlist)):
            if Index == 192:
                ApiSetName(2, SkewInit[2] + int(skewlist[i] * Index))
                ApiSetName(3, SkewInit[3] + int(skewlist[i] * Index))
            else:
                ApiSetName(2, SkewInit[2] + int(skewlist[i] * Index), 0)
                ApiSetName(3, SkewInit[3] + int(skewlist[i] * Index), 0)
            time.sleep(2)
            ber[i] = self.Common.GetFecBer()
            print("%.2f\t%.5f" % (skewlist[i], ber[i]))

        [ber, skewlist] = self.BerDeleteVal(ber, skewlist)

        coeff = self.curvefit(skewlist, np.log10(ber), 2)

        skew_cali = round(-coeff[1] / 2 / coeff[0], 3)
        skew_cali = self.Threshold(skew_cali, max(skewlist), min(skewlist))

        print(int(skew_cali * Index))

    def Tx_SkewSweep(self, Path=None, SkewInit=None, scope=0.1, step=0.02):
        '''
        find LineEgress SkewInit[,1,3] with min-ber,then set via dsp.api, return SkewInit[4](0,2 use oldval)
        :param Path: SweepData.csv
        :param SkewInit: default SkewInit list of 4 lane
        :param scope: value range around old val in SkewInit[](from demo cfg)
        :param step: value step around old val in SkewInit[](from demo cfg)
        :return: skew_cali(min ber) in [skew_oldval - scope, skew_oldval + scope]
        '''
        if SkewInit is None:
            SkewInit = [0, 0, 0, 0] # default val in demo cfg
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)

        print("Tx Skew Sweep")
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("Tx_SkewSweepData\n")

        SkewCaliData = SkewInit
        Index = 0

        TransceiverModeRegVal = self.b.mdio_read(0x900b)

        if (TransceiverModeRegVal >> 10) & 3 == 1:
            ApiSetName = ca.SetLineEgressHighSrLaneSkew
            Index = 192
        else:
            ApiSetName = ca.SetLineEgressLowSrLaneSkew
            Index = 512

        for lane in [1, 3]: #only modify skew[1,3], skew[0,2] keep old val in demo_cfg.xlsx
            print("lane:", lane)
            skew_mid = SkewInit[lane] / Index
            skewlist = np.arange(skew_mid - scope, skew_mid + scope + step, step) # find new skew around old val in demo cfg
            if Index == 192:
                ApiSetName(lane, int(skewlist[0] * Index))
            else:
                ApiSetName(lane, int(skewlist[0] * Index), 0)
            time.sleep(5)

            if Path != None:
                DataFile.write(str(lane) + "_skew,Ber\n")
                DataFile.flush()

            ber = np.zeros(len(skewlist))
            for i in range(len(skewlist)):
                if Index == 192:
                    ApiSetName(lane, int(skewlist[i] * Index))
                else:
                    ApiSetName(lane, int(skewlist[i] * Index), 0)
                time.sleep(2)
                ber[i] = self.Common.GetFecBer()
                print("%.4f\t%.5f" % (skewlist[i], ber[i]))

                if Path != None:
                    DataFile.write("{},{}\n".format(skewlist[i], ber[i]))
                    DataFile.flush()

            [ber, skewlist] = self.BerDeleteVal(ber, skewlist) #remove ber==1
            [x, y] = self.Polynomial_2ord_DataProcessing(skewlist, ber, skewlist[list(ber).index(min(ber))], 2) #search points around min_ber
            # print(x,y)
            coeff = self.curvefit(x, np.log10(y), 2) #log10(y) = ax^2 + bx+ c (y:ber, x:skew)

            skew_cali = round(-coeff[1] / 2 / coeff[0], 3)  # skew:x= -b/(2a), ymin(ber min)
            skew_cali = self.Threshold(skew_cali, max(skewlist), min(skewlist)) #limit skew_cali(min ber) in skewlist
            SkewCaliData[lane] = int(round(skew_cali * Index))
            if Index == 192:
                ApiSetName(lane, SkewCaliData[lane])
            else:
                ApiSetName(lane, SkewCaliData[lane], 0)

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(SkewCaliData)):
                DataFile.write("{},".format(int(SkewCaliData[i])))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        return SkewCaliData

    def Rx_SkewSweep(self, Path=None, SkewInit=None, scope=8):
        '''
        find LineIngress SkewInit[2] with min-ber,then set via dsp.api, return SkewInit[2]
        :param Path: SweepData.csv
        :param SkewInit: default SkewInit list of 2 lane
        :param scope: value range around old val in SkewInit[](from demo cfg)
        :return: skew_cali(min ber) in [skew_oldval - scope, skew_oldval + scope]
        '''
        if SkewInit is None:
            SkewInit = [0, 0]
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        print("Rx Skew Sweep")
        CaliData = []
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("Rx_SkewSweepData\n")
            DataFile.flush()

        for lane in range(2):
            print("lane:", lane)
            skew_mid = SkewInit[lane]
            skewlist = np.arange(skew_mid - scope, skew_mid + scope + 1, 1) # find new skew around old val in demo cfg
            ca.SetLineIngressSkew(lane, skewlist[0])
            time.sleep(5)
            if Path != None:
                DataFile.write(str(lane) + "_skew,Ber\n")
            ber = np.zeros(len(skewlist))
            for i in range(len(skewlist)):
                ca.SetLineIngressSkew(lane, skewlist[i])
                time.sleep(2)
                ber[i] = self.Common.GetFecBer()
                print("%d\t%.5f" % (skewlist[i], ber[i]))
                if Path != None:
                    DataFile.write("{},{}\n".format(skewlist[i], ber[i]))
                    DataFile.flush()

            [ber, skewlist] = self.BerDeleteVal(ber, skewlist)
            [x, y] = self.Polynomial_2ord_DataProcessing(skewlist, ber, skewlist[list(ber).index(min(ber))], 2)
            coeff = self.curvefit(x, np.log10(y), 2) # y' = ax2+bx+c, y:ber, x:skew
            skew_cali = round(-coeff[1] / 2 / coeff[0]) # -b/2a, skew point when ber is min
            skew_cali = self.Threshold(skew_cali, max(skewlist), min(skewlist)) #limit skew point in skewlist
            ca.SetLineIngressSkew(lane, int(skew_cali))
            CaliData.append(skew_cali)

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        return CaliData

    def Rx_SkewSet(self, RxSkewList):
        '''
        Set 2lane LineIngressSkew via dsp api
        '''
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        for lane in range(2):
            ca.SetLineIngressSkew(lane, RxSkewList[lane])

    def RX_AgcConfig(self, ref, Enable):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        gain = 256
        s_max = 511
        s_min = 0

        if Enable == 0:
            ref = ca.GetLineIngressAgcConfig(0)['signal_reference']

        ca.SetLineIngressAgcConfig(0, ref, gain, s_max, s_min, Enable)
        ca.SetLineIngressAgcConfig(1, ref, gain, s_max, s_min, Enable)
        ca.SetLineIngressAgcConfig(2, ref, gain, s_max, s_min, Enable)
        ca.SetLineIngressAgcConfig(3, ref, gain, s_max, s_min, Enable)

    def Rx_TIAOAInit(self, AgcRef=28, DspAmpTar=None):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        print("Rx TIAOA Sweep")
        CaliData = []
        Dac_cali = 0.0
        OADacList = [Aout(b, 'OA_XI'), Aout(b, 'OA_XQ'), Aout(b, 'OA_YI'), Aout(b, 'OA_YQ')]
        DspAmpList = ['amplitude_vq', 'amplitude_vi', 'amplitude_hq', 'amplitude_hi']

        if DspAmpTar != None:
            self.RX_AgcConfig(AgcRef, 0)
            time.sleep(2)
            for lane in range(4):
                print("lane:", lane)
                OADacInit = OADacList[lane].aval
                DspAmpInit = ca.GetLineIngressAgcStatus()[DspAmpList[lane]] / 2 ** 15

                if abs(DspAmpTar - DspAmpInit) < 0.004:
                    Dac_cali = OADacInit
                else:
                    if DspAmpInit > DspAmpTar:
                        Step = -0.05
                    else:
                        Step = 0.05
                    i = 0
                    while (i < 20):
                        OADacSet = OADacInit + Step
                        OADacList[lane].aval = OADacSet
                        time.sleep(2)
                        DspAmpRead = ca.GetLineIngressAgcStatus()[DspAmpList[lane]] / 2 ** 15
                        print(OADacSet, DspAmpRead)
                        if abs(DspAmpTar - DspAmpRead) < 0.004:
                            Dac_cali = OADacSet
                            break
                        else:
                            i = i + 1
                            k = (DspAmpRead - DspAmpInit) / (OADacSet - OADacInit)
                            b = DspAmpRead - k * OADacSet
                            DacCalc = (DspAmpTar - b) / k
                            Step = DacCalc - OADacSet
                            if abs(Step) > 0.2:
                                Step = np.sign(Step) * 0.2
                        DspAmpInit = DspAmpRead
                        OADacInit = OADacSet
                CaliData.append(Dac_cali)

        self.RX_AgcConfig(AgcRef, 1)
        return CaliData

    def Rx_TIAOASweep(self, Path=None, Mid=0.75, scope=0.1, Step=0.02):
        b = self.b
        print("Rx TIAOA Sweep")
        CaliData = []
        OADacList = [Aout(b, 'OA_XI'), Aout(b, 'OA_XQ'), Aout(b, 'OA_YI'), Aout(b, 'OA_YQ')]
        GAList = [Ain(self.b, 'GA_XI'), Ain(self.b, 'GA_XQ'), Ain(self.b, 'GA_YI'), Ain(self.b, 'GA_YQ')]
        DataFile = None
        if Path != None:
            DataFile = open(Path + "SweepData.csv", 'a')
            DataFile.write("Rx_TIAOASweepData\n")
            DataFile.flush()

        for lane in range(4):
            print("lane:", lane)
            if Mid == None:
                skew_mid = OADacList[lane].aval
            else:
                skew_mid = Mid

            Daclist = np.arange(skew_mid - scope, skew_mid + scope + Step, Step)
            OADacList[lane].aval = Daclist[0]
            time.sleep(5)

            DacSetList = []
            ber = []
            for i in range(len(Daclist)):
                OADacList[lane].aval = Daclist[i]
                time.sleep(2)
                BerTmp = self.Common.GetFecBer()
                if GAList[lane].aval < 0.1 or GAList[lane].aval > 2.2 or BerTmp == 1.0:
                    continue
                DacSetList.append(Daclist[i])
                BerTmp = self.Common.GetFecBer()
                ber.append(BerTmp)

                print("%1.3f\t%.8f" % (Daclist[i], BerTmp))

                if Path != None:
                    DataFile.write("{},{},{}\n".format(lane, Daclist[i], BerTmp))
                    DataFile.flush()

            [ber, DacSetList] = self.BerDeleteVal(ber, DacSetList)
            [x, y] = self.Polynomial_2ord_DataProcessing(DacSetList, ber, DacSetList[list(ber).index(min(ber))], 2)
            # print([ber, DacSetList]) 
            coeff = self.curvefit(x, np.log10(y), 2)
            Dac_cali = round(-coeff[1] / 2 / coeff[0], 4)
            Dac_cali = self.Threshold(Dac_cali, max(DacSetList), min(DacSetList))
            OADacList[lane].aval = Dac_cali
            CaliData.append(round(Dac_cali, 3))

        if Path != None:
            DataFile.write("CaliData:,")
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        return CaliData


