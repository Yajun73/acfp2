import sys
sys.path.append('..')

import ctypes
import math
import os
import struct
import time
import openpyxl

class CONFIGTAB:
    def CaliNameList(self):
        CaliItemName = '''
                        0Default_DSP_WorkMode
                        1DSPType
                        2TxPowerFit
                        3RxPowerFit                        
                        4TxVOASweep
                        5VB
                        6TempProtect                        
                        7DspAmp
                        8TxSkew
                        9RxSkew
                        10DrvGain
                        11DrvPeaking
                        12DrvPkCtrl
                        13VGA
                        14TxPowerDefault
                        15HeaterDac                        
                        16TIAOA
                        17TIAPeaking
                        18SiopFit
                        19RxVOA
                        20OSNR
                        21SOACurrent
                        22SetTransceiverMode                     
                        '''.split()
        return CaliItemName        

    def CaliDataDemoGet(self, FileName):
        ModeList = '''
                    Common
                    C_200G_QPSK_HP
                    C_200G_16QAM_PS
                    C_400G_16QAM_SDFEC
                    C_400G_16QAMps_67G
                    C_400G_16QAMps_69G
                    C_400G_16QAM_ZR_400GE
                    C_400G_16QAM_ZR_4x100GE
                    '''.split()
        
        # FileName = "aCFP2_Demo_ConfigTab.xlsx"
        Wb = openpyxl.load_workbook(FileName)

        CaliItemName = self.CaliNameList()
        CaliDataDict = {}
        DatasheetName = 0
        for DatasheetName in ModeList:
            CaliDataDict[DatasheetName] = {}
            Ws = Wb[DatasheetName]
            if 'Common' == DatasheetName:
                CaliDataDict[DatasheetName][CaliItemName[0]] = Ws.cell(3, 4).value
                CaliDataDict[DatasheetName][CaliItemName[1]] = Ws.cell(4, 4).value
                CaliDataDict[DatasheetName][CaliItemName[2]] = [Ws.cell(6, 4).value,
                                                             Ws.cell(7, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[3]] = [Ws.cell(8, 4).value,
                                                             Ws.cell(9, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[4]] = [[Ws.cell(23, 4).value,
                                                              Ws.cell(24, 4).value,
                                                              Ws.cell(25, 4).value,
                                                              Ws.cell(26, 4).value,
                                                              Ws.cell(27, 4).value,
                                                              Ws.cell(28, 4).value,
                                                              Ws.cell(29, 4).value],
                                                             [Ws.cell(30, 4).value,
                                                              Ws.cell(31, 4).value,
                                                              Ws.cell(32, 4).value,
                                                              Ws.cell(33, 4).value,
                                                              Ws.cell(34, 4).value,
                                                              Ws.cell(35, 4).value,
                                                              Ws.cell(36, 4).value]]
                CaliDataDict[DatasheetName][CaliItemName[5]] = [Ws.cell(37, 4).value,
                                                             Ws.cell(38, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[6]] = [Ws.cell(39, 4).value,
                                                             Ws.cell(40, 4).value,
                                                             Ws.cell(41, 4).value,
                                                             Ws.cell(42, 4).value]
            else:
                CaliDataDict[DatasheetName][CaliItemName[22]] = [[Ws.cell(19, 4).value,
                                                                Ws.cell(20, 4).value,
                                                                Ws.cell(21, 4).value,
                                                                Ws.cell(22, 4).value],
                                                                [Ws.cell(23, 4).value,
                                                                Ws.cell(24, 4).value,
                                                                Ws.cell(25, 4).value,
                                                                Ws.cell(26, 4).value]]                
                CaliDataDict[DatasheetName][CaliItemName[7]] = Ws.cell(37, 4).value
                CaliDataDict[DatasheetName][CaliItemName[8]] = [Ws.cell(38, 4).value,
                                                             Ws.cell(39, 4).value,
                                                             Ws.cell(40, 4).value,
                                                             Ws.cell(41, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[9]] = [Ws.cell(49, 4).value,
                                                             Ws.cell(50, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[10]] = [Ws.cell(52, 4).value,
                                                             Ws.cell(53, 4).value,
                                                             Ws.cell(54, 4).value,
                                                             Ws.cell(55, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[11]] = [Ws.cell(56, 4).value,
                                                             Ws.cell(57, 4).value,
                                                             Ws.cell(58, 4).value,
                                                             Ws.cell(59, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[12]] = Ws.cell(60, 4).value
                CaliDataDict[DatasheetName][CaliItemName[13]] = Ws.cell(63, 4).value
                CaliDataDict[DatasheetName][CaliItemName[14]] = Ws.cell(64, 4).value
                CaliDataDict[DatasheetName][CaliItemName[15]] = [Ws.cell(65, 4).value,
                                                              Ws.cell(66, 4).value,
                                                              Ws.cell(67, 4).value,
                                                              Ws.cell(68, 4).value,
                                                              Ws.cell(69, 4).value,
                                                              Ws.cell(70, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[16]] = [Ws.cell(71, 4).value,
                                                              Ws.cell(72, 4).value,
                                                              Ws.cell(73, 4).value,
                                                              Ws.cell(74, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[17]] = [Ws.cell(75, 4).value,
                                                              Ws.cell(76, 4).value,
                                                              Ws.cell(77, 4).value,
                                                              Ws.cell(78, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[18]] = [Ws.cell(80, 4).value,
                                                              Ws.cell(81, 4).value,
                                                              Ws.cell(82, 4).value,
                                                              Ws.cell(83, 4).value,
                                                              Ws.cell(84, 4).value,
                                                              Ws.cell(85, 4).value,
                                                              Ws.cell(86, 4).value]
                CaliDataDict[DatasheetName][CaliItemName[19]] = [[Ws.cell(87, 4).value,
                                                              Ws.cell(88, 4).value,
                                                              Ws.cell(89, 4).value,
                                                              Ws.cell(90, 4).value,
                                                              Ws.cell(91, 4).value,
                                                              Ws.cell(92, 4).value,
                                                              Ws.cell(93, 4).value],
                                                             [Ws.cell(94, 4).value,
                                                              Ws.cell(95, 4).value,
                                                              Ws.cell(96, 4).value,
                                                              Ws.cell(97, 4).value,
                                                              Ws.cell(98, 4).value,
                                                              Ws.cell(99, 4).value,
                                                              Ws.cell(100, 4).value]]
                CaliDataDict[DatasheetName][CaliItemName[20]] = [[Ws.cell(115, 4).value],
                                                              [Ws.cell(116, 4).value,
                                                              Ws.cell(117, 4).value,
                                                              Ws.cell(118, 4).value,
                                                              Ws.cell(119, 4).value,
                                                              Ws.cell(120, 4).value,
                                                              Ws.cell(121, 4).value],
                                                              [Ws.cell(122, 4).value,
                                                              Ws.cell(123, 4).value,
                                                              Ws.cell(124, 4).value,
                                                              Ws.cell(125, 4).value,
                                                              Ws.cell(126, 4).value,
                                                              Ws.cell(127, 4).value],
                                                              [Ws.cell(128, 4).value,
                                                              Ws.cell(129, 4).value,
                                                              Ws.cell(130, 4).value,
                                                              Ws.cell(131, 4).value,
                                                              Ws.cell(132, 4).value,
                                                              Ws.cell(133, 4).value],
                                                              [Ws.cell(134, 4).value,
                                                              Ws.cell(135, 4).value,
                                                              Ws.cell(136, 4).value,
                                                              Ws.cell(137, 4).value,
                                                              Ws.cell(138, 4).value,
                                                              Ws.cell(139, 4).value]]
                CaliDataDict[DatasheetName][CaliItemName[21]] = Ws.cell(140, 4).value

                
        return [ModeList,CaliDataDict,CaliItemName]

    def CaliDataInit(self, ConfPath, ModeList, DrvVendor):
        if DrvVendor == 'MACOM':
            FileName = 'aCFP2_Demo_ConfigTab_Macom.xlsx'
        elif DrvVendor == 'Inphi':
            FileName = 'aCFP2_Demo_ConfigTab_Inphi.xlsx'
        else:
            FileName = 'aCFP2_Demo_ConfigTab.xlsx'

        DemoWb = openpyxl.load_workbook(FileName)
        ConfWb = openpyxl.load_workbook(ConfPath + '.xlsx')
        
        for Mode in ModeList:
            DemoWs = DemoWb[Mode]
            ConfWs = ConfWb[Mode]            
            for i in range(ConfWs.max_row):
                ConfWs.cell(i + 1,4,DemoWs.cell(i + 1,4).value)
                
        ConfWb.save(ConfPath + '.xlsx')        
        self.RefreshExcel(ConfPath + '.xlsx')
    

    def CaliDataSave(self,Path,DatasheetName,Data):
        [ModeList,CaliDataDict,CaliItemName] = Data
        FileName = Path + ".xlsx"        
        
        if not os.path.exists(FileName):
            Wb = openpyxl.Workbook()
        else:
            Wb = openpyxl.load_workbook(FileName)
            
        Ws = Wb[DatasheetName]

        if 'Common' == DatasheetName:
            Ws.cell(3, 4, CaliDataDict[DatasheetName][CaliItemName[0]])
            Ws.cell(4, 4, CaliDataDict[DatasheetName][CaliItemName[1]])
            Ws.cell(6, 4, CaliDataDict[DatasheetName][CaliItemName[2]][0])
            Ws.cell(7, 4, CaliDataDict[DatasheetName][CaliItemName[2]][1])
            Ws.cell(8, 4, CaliDataDict[DatasheetName][CaliItemName[3]][0])
            Ws.cell(9, 4, CaliDataDict[DatasheetName][CaliItemName[3]][1])
            Ws.cell(23, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][0])
            Ws.cell(24, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][1])
            Ws.cell(25, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][2])
            Ws.cell(26, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][3])
            Ws.cell(27, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][4])
            Ws.cell(28, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][5])
            Ws.cell(29, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][6])
            Ws.cell(30, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][0])
            Ws.cell(31, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][1])
            Ws.cell(32, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][2])
            Ws.cell(33, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][3])
            Ws.cell(34, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][4])
            Ws.cell(35, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][5])
            Ws.cell(36, 4, CaliDataDict[DatasheetName][CaliItemName[4]][0][6])
            Ws.cell(37, 4, CaliDataDict[DatasheetName][CaliItemName[5]][0])
            Ws.cell(38, 4, CaliDataDict[DatasheetName][CaliItemName[5]][1])
            Ws.cell(39, 4, CaliDataDict[DatasheetName][CaliItemName[6]][0])
            Ws.cell(40, 4, CaliDataDict[DatasheetName][CaliItemName[6]][1])
            Ws.cell(41, 4, CaliDataDict[DatasheetName][CaliItemName[6]][2])
            Ws.cell(42, 4, CaliDataDict[DatasheetName][CaliItemName[6]][3])
        else:
            Ws.cell(19, 4, CaliDataDict[DatasheetName][CaliItemName[22]][0][0])
            Ws.cell(20, 4, CaliDataDict[DatasheetName][CaliItemName[22]][0][1])
            Ws.cell(21, 4, CaliDataDict[DatasheetName][CaliItemName[22]][0][2])
            Ws.cell(22, 4, CaliDataDict[DatasheetName][CaliItemName[22]][0][3])
            Ws.cell(23, 4, CaliDataDict[DatasheetName][CaliItemName[22]][1][0])
            Ws.cell(24, 4, CaliDataDict[DatasheetName][CaliItemName[22]][1][1])
            Ws.cell(25, 4, CaliDataDict[DatasheetName][CaliItemName[22]][1][2])
            Ws.cell(26, 4, CaliDataDict[DatasheetName][CaliItemName[22]][1][3])
            Ws.cell(37, 4, CaliDataDict[DatasheetName][CaliItemName[7]])
            Ws.cell(38, 4, CaliDataDict[DatasheetName][CaliItemName[8]][0])
            Ws.cell(39, 4, CaliDataDict[DatasheetName][CaliItemName[8]][1])
            Ws.cell(40, 4, CaliDataDict[DatasheetName][CaliItemName[8]][2])
            Ws.cell(41, 4, CaliDataDict[DatasheetName][CaliItemName[8]][3])
            Ws.cell(49, 4, CaliDataDict[DatasheetName][CaliItemName[9]][0])
            Ws.cell(50, 4, CaliDataDict[DatasheetName][CaliItemName[9]][1])
            Ws.cell(52, 4, CaliDataDict[DatasheetName][CaliItemName[10]][0])
            Ws.cell(53, 4, CaliDataDict[DatasheetName][CaliItemName[10]][1])
            Ws.cell(54, 4, CaliDataDict[DatasheetName][CaliItemName[10]][2])
            Ws.cell(55, 4, CaliDataDict[DatasheetName][CaliItemName[10]][3])
            Ws.cell(56, 4, CaliDataDict[DatasheetName][CaliItemName[11]][0])
            Ws.cell(57, 4, CaliDataDict[DatasheetName][CaliItemName[11]][1])
            Ws.cell(58, 4, CaliDataDict[DatasheetName][CaliItemName[11]][2])
            Ws.cell(59, 4, CaliDataDict[DatasheetName][CaliItemName[11]][3])
            Ws.cell(60, 4, CaliDataDict[DatasheetName][CaliItemName[12]])
            Ws.cell(63, 4, CaliDataDict[DatasheetName][CaliItemName[13]])
            Ws.cell(64, 4, CaliDataDict[DatasheetName][CaliItemName[14]])
            Ws.cell(65, 4, CaliDataDict[DatasheetName][CaliItemName[15]][0])
            Ws.cell(66, 4, CaliDataDict[DatasheetName][CaliItemName[15]][1])
            Ws.cell(67, 4, CaliDataDict[DatasheetName][CaliItemName[15]][2])
            Ws.cell(68, 4, CaliDataDict[DatasheetName][CaliItemName[15]][3])
            Ws.cell(69, 4, CaliDataDict[DatasheetName][CaliItemName[15]][4])
            Ws.cell(70, 4, CaliDataDict[DatasheetName][CaliItemName[15]][5])
            Ws.cell(71, 4, CaliDataDict[DatasheetName][CaliItemName[16]][0])
            Ws.cell(72, 4, CaliDataDict[DatasheetName][CaliItemName[16]][1])
            Ws.cell(73, 4, CaliDataDict[DatasheetName][CaliItemName[16]][2])
            Ws.cell(74, 4, CaliDataDict[DatasheetName][CaliItemName[16]][3])
            Ws.cell(75, 4, CaliDataDict[DatasheetName][CaliItemName[17]][0])
            Ws.cell(76, 4, CaliDataDict[DatasheetName][CaliItemName[17]][1])
            Ws.cell(77, 4, CaliDataDict[DatasheetName][CaliItemName[17]][2])
            Ws.cell(78, 4, CaliDataDict[DatasheetName][CaliItemName[17]][3])
            Ws.cell(80, 4, CaliDataDict[DatasheetName][CaliItemName[18]][0])
            Ws.cell(81, 4, CaliDataDict[DatasheetName][CaliItemName[18]][1])
            Ws.cell(82, 4, CaliDataDict[DatasheetName][CaliItemName[18]][2])
            Ws.cell(83, 4, CaliDataDict[DatasheetName][CaliItemName[18]][3])
            Ws.cell(84, 4, CaliDataDict[DatasheetName][CaliItemName[18]][4])
            Ws.cell(85, 4, CaliDataDict[DatasheetName][CaliItemName[18]][5])
            Ws.cell(86, 4, CaliDataDict[DatasheetName][CaliItemName[18]][6])
            Ws.cell(87, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][0])
            Ws.cell(88, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][1])
            Ws.cell(89, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][2])
            Ws.cell(90, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][3])
            Ws.cell(91, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][4])
            Ws.cell(92, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][5])
            Ws.cell(93, 4, CaliDataDict[DatasheetName][CaliItemName[19]][0][6])
            Ws.cell(94, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][0])
            Ws.cell(95, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][1])
            Ws.cell(96, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][2])
            Ws.cell(97, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][3])
            Ws.cell(98, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][4])
            Ws.cell(99, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][5])
            Ws.cell(100, 4, CaliDataDict[DatasheetName][CaliItemName[19]][1][6])
            Ws.cell(115, 4, CaliDataDict[DatasheetName][CaliItemName[20]][0][0])
            Ws.cell(116, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][0])
            Ws.cell(117, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][1])
            Ws.cell(118, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][2])
            Ws.cell(119, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][3])
            Ws.cell(120, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][4])
            Ws.cell(121, 4, CaliDataDict[DatasheetName][CaliItemName[20]][1][5])
            Ws.cell(122, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][0])
            Ws.cell(123, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][1])
            Ws.cell(124, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][2])
            Ws.cell(125, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][3])
            Ws.cell(126, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][4])
            Ws.cell(127, 4, CaliDataDict[DatasheetName][CaliItemName[20]][2][5])
            Ws.cell(128, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][0])
            Ws.cell(129, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][1])
            Ws.cell(130, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][2])
            Ws.cell(131, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][3])
            Ws.cell(132, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][4])
            Ws.cell(133, 4, CaliDataDict[DatasheetName][CaliItemName[20]][3][5])
            Ws.cell(134, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][0])
            Ws.cell(135, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][1])
            Ws.cell(136, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][2])
            Ws.cell(137, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][3])
            Ws.cell(138, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][4])
            Ws.cell(139, 4, CaliDataDict[DatasheetName][CaliItemName[20]][4][5])
            Ws.cell(140, 4, CaliDataDict[DatasheetName][CaliItemName[21]])

        Wb.save(FileName)
        self.RefreshExcel(FileName)

    def RefreshExcel(self,FileName):
        import win32com.client
        import pythoncom
        pythoncom.CoInitialize()
        xlApp = win32com.client.Dispatch('Excel.Application')
        xlBook = xlApp.Workbooks.Open(os.path.abspath(FileName), ReadOnly = False)
        xlBook.Save()
        xlApp.quit() 
                                                              
                
                


        
                
                
            
        

 
