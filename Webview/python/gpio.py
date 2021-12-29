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
        # 'EN_3V3_TEC',
        # 'EN_3V3_DRV',
        # 'EN_3V3_ICR',
        # 'ITLA_OIF_RST_N',
        # 'PRG_CNTL1',
        # 'PRG_CNTL3',
        # 'INNER_RST2',

        # 'PRG_ALRM1',
        # 'PRG_ALRM2',
        # 'PRG_ALRM3',

        # 'MCU2_SPI0_CS',
        # 'DSP_RST_N',
        # 'ITLA_DIS',
        # 'ITLA_OIF_MODSEL',
        # 'AD5272_RST_N',
        # 'ITLA_OIF_SRQ_N',
        # 'EN_TEC',
        # 'EN_SOA_PW',
        # 'TRACE_BER_SEL',
        # 'LOW_PWR_SLAVE',
        # 'MCU_INT2_SLAVE',
        # 'AD5274_RST_N',
        # 'MCU2_SPI2_CS',
        # 'MCU_INT_SLAVE',
        # 'EN_DSP_VDD18',
        # 'EN_N4V',
        # 'UMOD_SPI_RST',
        # 'EN_DSP_VDDA',
        # 'EN_5V_RX',
        # 'EN_5V_TX',
        # 'EN_15V',
        # 'EN_DSP_VDDA12',
        # 'ICR_SD_N',
        # 'MC_AGC_SEL',
        # 'EN_DSP_VDDM',
        # 'EN_DSP_VDD',
        # 'EN_4V_DRV '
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
        'EN_3V3_TEC',
        'EN_3V3_DRV',
        'EN_3V3_ICR',
        'ITLA_OIF_RST_N',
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
        'EN_TEC',
        'EN_SOA_PW',
        'TRACE_BER_SEL',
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
        'EN_4V_DRV',          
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
