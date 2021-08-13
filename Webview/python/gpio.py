import sys
sys.path.append(r'..\..')
import serial
import configparser
# from Python.cfp2dco.broker import Broker
# from Python.cfp2dco.dpin import DPin

from Python.chameleon.broker import Broker
from Python.chameleon.dpin import DPin

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT


# def check_com_port():
#     try:
#         serial.Serial(SER_PORT, 115200, timeout=1)
#     except Exception as e:
#         print('MYMSG-->>>' + str(e))
#         return("connect_error")

def get_gpio_main():
	gpio_main = [
            # 'RX_SFF_0',
            # 'PRG_CNTL1',
            # 'PRG_CNTL3',
            # 'RX_LOS',
            # 'CT_LAS_OFF_0',
            # 'PRG_CNTL2',
            # 'LOW_PWR',
            # 'TX_DIS',
            # 'GLB_ALRM_N',
            # 'DSP_RST_N',
            # 'PS_EN',
            # 'IO_EXP_RST',
            # 'MCU1_OUT_RST_N',
            # 'MCU1_SPI0_CS2',
            # 'MCU1_SPI1_CS',
            # 'MCU1_SPI0_CS1'

            # 'RX_SFF_0',
            # 'RX_SFF_1',
            # 'RX_SFF_2',
            # 'CLK_SEC',
            # 'PRG_CNTL2',
            # 'LINE_LOS',
            # 'LOW_PWR',
            # 'TX_DIS',
            # 'RX_SFF_3',
            # 'RX_LOS',
            # 'MCU1_SPI1_CS',
            # 'PRG_CNTL1',
            # 'PS_EN',
            # 'IO_EXP_RST',
            # 'MCU1_OUT_RST_N',
            # 'PRG_CNTL3',
            # 'GLB_ALRM_N',
            # 'MCU1_SPI_CS_EN0',
            # 'MCU1_SPI_CS_EN1'

        'DSP_CS',
        'RX_SSF_0_1',
        'RX_SSF_2_3',
        'CLK_SEC',
        'DSP_GPIO0',
        'DSP_GPIO1',
        'LINE_LOS',
        'MCU_INT_MAIN',
        'MCU_INT2_MAIN',
        'PRG_CNTL2',
        'MCU1_SPI2_CS2',
        'LOW_PWR_MAIN',
        'RX_LOS',
        'MCU1_SPI2_CS1',
        'GLB_ALRM_N',
        'BER_THD_ALRM',
        'INNER_RST1',
        'MCU1_SPI2_CS3',
        'EN_PS',
        'TX_DIS',
        'EN_3V3_TEC',
        'EN_3V3_DRV',
        'EN_3V3_ICR',
        'ITLA_OIF_RST_N'
	]
	gpio_main_dict = {}
	for item in gpio_main:
		dio = DPin(b, item)
		gpio_main_dict.update({item: dio.state})

	print(str(gpio_main_dict))
	return(gpio_main_dict)


def set_gpio_main( idx, val ):
	item = DPin(b, idx)
	item.state = int(val)
	return "set_gpio_abc ok"


def get_gpio_abc():
	gpio_abc = [
            # 'EN_4V_DRV',
            # 'POT_RST_N',
            # 'EN_12V_Y',
            # 'EN_3V3_ICR',
            # 'ICR_SD_N',
            # 'EN_5V_TX',
            # 'EN_12V_X',
            # 'EN_3V3_DRV',
            # 'PWR_GOOD',
            # 'MGC_AGC_SEL',
            # 'EN_5V_RX',
            # 'UMOD_SPI_RST',
            # 'N5V2_EN',
            # 'MCU_INT'

            # 'MCU2_SPI0_CS',
            # 'EN_DSP_VDD18',
            # 'EN_DSP_VDD',
            # 'EN_4V_DRV',
            # 'POT1_RST_N',
            # 'EN_DSP_VDDA',
            # 'MCU2_SPI1_CS',
            # 'EN_3V3_ICR',
            # 'UMOD_SPI_RST',
            # 'EN_5V_TX',
            # 'EN_15V',
            # 'EN_3V3_DRV',
            # 'EN_DSP_VDDA12',
            # 'LOW_PWR_ABC',
            # 'EN_5V_RX',
            # 'EN_DSP_VDDM',
            # 'EN_N4V',
            # 'ICR_SD_N',
            # 'MGC_AGC_SEL',
            # 'MCU_INT'

            'PRG_CNTL1',
            'PRG_CNTL3',
            'INNER_RST2',
            'PRG_ALRM1',
            'PRG_ALRM2',
            'PRG_ALRM3',
            'MCU2_SPI0_CS',
            'DSP_RST_N',
            'ITLA_DIS',
            'ITLA_OIF_MODSEL',
            'AD5272_RST_N',
            'ITLA_OIF_SRQ_N',
            'EN_TEC'        
	]
	gpio_abc_dict = {}
	for item in gpio_abc:
		dio = DPin(b, item)
		gpio_abc_dict.update({item: dio.state})

	print(str(gpio_abc_dict))
	return(gpio_abc_dict)


def set_gpio_abc( idx, val ):
	item = DPin(b, idx)
	item.state = int(val)
	return "set_gpio_abc ok"


def get_gpio_ioexpander():
	gpio_ioexpander = [
            # 'PRG_ALRM1',
            # 'PRG_ALRM2',
            # 'PRG_ALRM3',
            # 'DUMMY1',
            # 'DSP_VDDA17_EN',
            # 'ITLA_OIF_DIS_N',
            # 'ITLA_OIF_SRQ_N',
            # 'DUMMY2',
            # 'ITLA_OIF_RST_N',
            # 'DSP_VDDIO18_EN',
            # 'DSP_VDD_EN',
            # 'DUMMY3',
            # 'DSP_VDDA_EN',
            # 'UMODTEC_EN',
            # 'DSP_VDDM_EN',
            # 'DUMMY4'
            
            # 'PRG_ALRM1',
            # 'PRG_ALRM2',
            # 'PRG_ALRM3',
            # 'DSP_RST_N',
            # 'DUMMY1',
            # 'ITLA_OIF_DIS_N',
            # 'ITLA_OIF_SRQ_N',
            # 'ITLA_OIF_MODSEL',
            # 'ITLA_OIF_RST_N',
            # 'UMODTEC_EN',
            # 'POT2_RST_N',
            # 'DUMMY2',
            # 'DUMMY3',
            # 'DUMMY4',
            # 'DUMMY5',
            # 'DUMMY6'

            'LOW_PWR_SLAVE',
            'MCU_INT2_SLAVE',
            'AD5274_RST_N',
            'MCU2_SPI2_CS',
            'MCU_INT_SLAVE',
            'EN_DSP_VDD18',
            'EN_N4V',
            'UMOD_SPI_RST',
            'EN_DSP_VDDA',
            'EN_5V_RX',
            'EN_5V_TX',
            'EN_15V',
            'EN_DSP_VDDA12',
            'ICR_SD_N',
            'MC_AGC_SEL',
            'EN_DSP_VDDM',
            'EN_DSP_VDD',
            'EN_4V_DRV'            
	]
	gpio_ioexpander_dict = {}
	for item in gpio_ioexpander:
		dio = DPin(b, item)
		gpio_ioexpander_dict.update({item: dio.state})

	print(str(gpio_ioexpander_dict))
	return(gpio_ioexpander_dict)


def set_gpio_ioexpander(idx, val):
	item = DPin(b, idx)
	item.state = int(val)
	return "set_gpio_ioexpander ok"
