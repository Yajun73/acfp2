import sys
sys.path.append(r'..\..')
import time
import serial
import configparser
#from Python.cfp2dco.broker import Broker
from Python.chameleon.broker import Broker


cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")


def check_connect_status():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error")

      ser.close()
      return 'OK'

####power####
def btn_get_cfpv( cfpv_get_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPV "+ cfpv_get_p1 + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      #return cfpv_get_p1+ ',' +str(int(buffer_string, 16)) + ' mV'
      return cfpv_get_p1+ ',' +str(round(float(buffer_string), 2)) + ' V'
      #return "btn_get_cfpv ok:" + str(cfpv_get_p1)

def btn_set_cfpv( cfpv_set_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPV "+ "-s " + str(cfpv_set_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"


def btn_get_cfpi( cfpi_get_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPI "+ cfpi_get_p1 + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      #return str(int(buffer_string, 16)) + ' mA'
      return str(round(float(buffer_string), 2)) + ' A'



def btn_get_cfpwr( cfpwr_get_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")
      #get module power 

      tx1 = ("*CFPPWR "+ cfpwr_get_p1 + "\r\n").encode()
      ser.write(tx1)            

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      #return str(int(buffer_string, 16)) + ' mW'
      return str(round(float(buffer_string), 2)) + ' W'

def btn_get_cfpip():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPIP "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      #return str(int(buffer_string, 16)) + ' mA'
      return str(round(float(buffer_string), 2)) + ' A'


def btn_set_cfpip( cfpip_set_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPIP "+ "-s " + str(cfpip_set_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"


def btn_get_cfpwroff():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPWROFF "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      if 0 == int(buffer_string):
            status = 'ON'
      else:
            status = 'OFF'
      return status

def btn_set_cfpwroff( cfpwroff_set_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*CFPWROFF "+ "-s " + str(cfpwroff_set_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"      


####mdio####
def btn_get_mdd():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDD "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      return str(int(buffer_string))
      #return "btn_get_mdd ok:" + str(mdd_p1)

def btn_set_mdd( mdd_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDD "+ "-s " + str(mdd_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"           
      #return "btn_set_mdd ok:" + str(mdd_p1)



def btn_get_mdda( mdda_p1 ):
      return "btn_get_mdda ok:" + str(mdda_p1)

def btn_set_mdda( mdda_p1 ):
      return "btn_set_mdda ok:" + str(mdda_p1)


def btn_get_mdio( mdio_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDIO "+ "-g " + mdio_p1 + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      return buffer_string
      #return str(int(buffer_string, 16))     
      #return "btn_get_mdio ok:" + str(mdio_p1)

def btn_set_mdio( mdio_p1, mdio_p2 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDIO "+ "-s " + str(mdio_p1) + " " + str(mdio_p2) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"
      #return "btn_set_mdio ok:" + str(mdio_p1) + ":" + str(mdio_p2)




def btn_set_mda( mda_p1 ):
      return "btn_set_mda ok:" + str(mda_p1)


def btn_get_mds():
      speed_list = ['1.125 MHz', '2.25 MHz', '4.5 MHz', '0.56 MHz', '0.28 MHz', '9 MHz', '18 MHz', '36 MHz']
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDS "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]

      if int(buffer_string) >=0 and int(buffer_string) <=7:
            return speed_list[int(buffer_string)]
      else:
            return '---'
      #return "btn_get_mds ok"

def btn_set_mds( mds_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*MDS "+ "-s " + str(mds_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"

####msa pin####
def get_msapin():
      #return "get_msapin ok"
      msa_pin_cmd = [
            'MRST',
            'TXD',
            'LPW',
            'PCNTL1',
            'PCNTL2',
            'PCNTL3',
            'RXLOS',
            'MABS',
            'GALRM',
            'PALRM1',
            'PALRM2',
            'PALRM3'
      ]
      msa_pin_dict = {}
      for item in msa_pin_cmd:
            try:
                  ser = serial.Serial(SER_PORT, 115200, timeout=1)
            except Exception as e:
                  print ('MYMSG-->>>' + str(e))
                  return("connect_error1")

            tx1 = ("*"+ item + " -g" + "\r\n").encode()
            ser.write(tx1)

            time.sleep(0.1)
            buffer_string = ''
            while True:
                  buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
                  if str(ser.read(ser.inWaiting())) == 'b\'\'':
                          break

            ser.close()
            s1 = str(buffer_string)
            s2 = s1.split(">")
            s3 = s2[1].split('\\')
            buffer_string = s3[0]
            val = int(buffer_string, 16)
            msa_pin_dict.update({item:val})

      print(str(msa_pin_dict))
      return(msa_pin_dict)

def set_msapin(idx, val):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*"+ str(idx) + " -s " + str(val) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"
      #return "set_msapin ok:" + str(idx) + "=" + str(val) 

####other####
def btn_get_pcbatemp( pcbatemp_get_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*PCBATEMP "+ pcbatemp_get_p1 + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      #return str(int(buffer_string, 16)) + ' C'        
      return pcbatemp_get_p1 + ',' +str(buffer_string) + ' C'



def btn_get_jlink():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*JLINK "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      if 1 == int(buffer_string):
            val = 'MCU1'
      elif 2 == int(buffer_string):
            val = 'MCU2'       
      else:
            val = '---'  
      return val      

def btn_set_jlink( jlink_set_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*JLINK "+ "-s " + str(jlink_set_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"       
      #return "btn_set_jlink ok:" + str(jlink_set_p1)


def btn_get_bmset(bmset_get_p1):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*BMSET "+ "-g " + bmset_get_p1 + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      if 0 == int(buffer_string):
            status = 'LOW'
      else:
            status = 'HIGHT'
      return '-mcu'+bmset_get_p1 + ',' + status
      #return status
      #return "btn_get_bmset ok"


def btn_set_bmset( bmset_set_p1, bmset_set_p2 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*BMSET "+ "-s " + str(bmset_set_p1) + " " + str(bmset_set_p2) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"           
      #return "btn_set_bmset ok:" + str(bmset_set_p1) + ":" + str(bmset_set_p2)



def btn_get_fan_rate():
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*FAN "+ "-g" + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      print(buffer_string)
      return buffer_string



def write_password( ):
      b = Broker()
      b.port = SER_PORT
      b.mdio_write(0xb000, int('0x8765', 16))
      b.mdio_write(0xb001, int('0x4321', 16))
      return "write_password ok"


def btn_set_fan_rate( fan_rate_p1 ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*FAN "+ "-s " + str(fan_rate_p1) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "OK"           



def curr_state_txt_get():
      b = Broker()
      b.port = SER_PORT
      value = b.mdio_read(0xB016)
      print('value %d' % value)
      
      if 0x100 == value :
            return('High Power Down')
      elif 0x80 == value:
            return('Tx Turn Off')
      elif 0x40 == value:
            return('Fault')
      elif 0x20 == value:
            return('Ready')
      elif 0x10 == value:
            return('Tx Turn On')
      elif 0x08 == value:
            return('Tx Off')
      elif 0x04 == value:
            return('High Power Up')
      elif 0x02 == value:
            return('Low Power')
      elif 0x01 == value:
            return('Initialize')
      elif 0xffff == value:
            return('Reset')
      else:
            return('NA')    
      


def get_gpio_by_pin_name(item):
      gpio_all = [
            'GLB_ALARM',
            'RX_LOS',
            'MOD_ABS',
            'PRG_ALRM1',
            'PRG_ALRM2',
            'PRG_ALRM3',
            'IN_DESERVED1',
            'IN_DESERVED2',
            'MCU_PRG_CNTL1',
            'MCU_PRG_CNTL2',
            'MCU_PRG_CNTL3',
            'MCU_PRTADR0',
            'MCU_PRTADR1',
            'MCU_PRTADR2',
            'IO_ENABLE',
            'MCU_TX_DIS',
            'MCU_MOD_LOPWR',
            'SPI_CS',
            'MCU_MOD_RSTN',
            'SWD_OE',
            'SWD_SELECT',
            'MCU_BM_MAIN',
            'CFP_PWROFF_MCU',
            'MCU_BM_ABC',
            'USB_DIS',
            'P3V3_HOST_LED',
            'SPI_CS1_FLASH',
            'OUT_DESERVED2',
            'USB_PG',
            'RX_TRACE_AMP_ADC',
            'P3V3_CFP',
            'P3V3_HOST',
            'P1V2_MDIO',
            'P5V5',
            'MODULE_CASE_TEMP1',
            'MODULE_CASE_TEMP2',
            'MODULE_CASE_TEMP3',
            'MOD_P3V3_IMON',
            'PCBA_TEMP',
      ]
      
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      tx1 = ("*GPIO "+ "-g " + str(gpio_all.index(item)) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.15)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      s1 = str(buffer_string)
      s2 = s1.split(">")
      s3 = s2[1].split('\\')
      buffer_string = s3[0]
      # gpio1_dict.update({item: int(buffer_string)})
      return(int(buffer_string))



##################################################
gpio1 = [
'GLB_ALARM' ,
'RX_LOS'    ,
'MOD_ABS'   ,
'PRG_ALRM1' ,
'PRG_ALRM2' ,
'PRG_ALRM3',
'IN_DESERVED1' ,
'IN_DESERVED2' 
]
def get_gpio1():
      gpio1_dict = {}
      for item in gpio1:
            # dio = DPin(b, item)
            # gpio1_dict.update({item: dio.state})
            try:
                  ser = serial.Serial(SER_PORT, 115200, timeout=1)
            except Exception as e:
                  print ('MYMSG-->>>' + str(e))
                  return("connect_error1")

            tx1 = ("*GPIO "+ "-g " + str(gpio1.index(item)) + "\r\n").encode()
            ser.write(tx1)

            time.sleep(0.15)
            buffer_string = ''
            while True:
                  buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
                  if str(ser.read(ser.inWaiting())) == 'b\'\'':
                          break

            ser.close()
            s1 = str(buffer_string)
            s2 = s1.split(">")
            s3 = s2[1].split('\\')
            buffer_string = s3[0]
            gpio1_dict.update({item: int(buffer_string)})


      print(str(gpio1_dict))
      return(gpio1_dict)


gpio2 = [
'MCU_PRG_CNTL1' , 
'MCU_PRG_CNTL2' ,
'MCU_PRG_CNTL3' ,
'MCU_PRTADR0' ,  
'MCU_PRTADR1' ,
'MCU_PRTADR2' ,
'IO_ENABLE' ,
'MCU_TX_DIS' ,
'MCU_MOD_LOPWR' ,
'SPI_CS' ,
'MCU_MOD_RSTN' ,
'SWD_OE' ,
'SWD_SELECT' ,
'MCU_BM_MAIN' ,
'CFP_PWROFF_MCU' ,
'MCU_BM_ABC' ,
'USB_DIS' ,
'P3V3_HOST_LED' ,
'SPI_CS1_FLASH',
'OUT_DESERVED2'
]
def get_gpio2():
      gpio2_dict = {}
      for item in gpio2:
            # dio = DPin(b, item)
            # gpio2_dict.update({item: dio.state})
            try:
                  ser = serial.Serial(SER_PORT, 115200, timeout=1)
            except Exception as e:
                  print ('MYMSG-->>>' + str(e))
                  return("connect_error1")

            tx1 = ("*GPIO "+ "-g " + str(gpio2.index(item) + 8) + "\r\n").encode()
            ser.write(tx1)

            time.sleep(0.18)
            buffer_string = ''
            while True:
                  buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
                  if str(ser.read(ser.inWaiting())) == 'b\'\'':
                          break

            ser.close()
            s1 = str(buffer_string)
            s2 = s1.split(">")
            s3 = s2[1].split('\\')
            buffer_string = s3[0]
            gpio2_dict.update({item: int(buffer_string)})


      print(str(gpio2_dict))
      return(gpio2_dict)


def set_gpio2( idx, val ):
      try:
            ser = serial.Serial(SER_PORT, 115200, timeout=1)
      except Exception as e:
            print ('MYMSG-->>>' + str(e))
            return("connect_error1")

      # print('+++++++++++++++++++++++++++++++++')
      # print('set_gpio2')
      # print(idx)
      # print(val)
      # print('+++++++++++++++++++++++++++++++++')

      tx1 = ("*GPIO "+ "-s " + str(gpio2.index(idx) + 8) + " " +  str(val) + "\r\n").encode()
      ser.write(tx1)

      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                    break

      ser.close()
      return "set_gpio2 OK"       


gpio3 = [
'USB_PG',    
'RX_TRACE_AMP_ADC',
'P3V3_CFP',
'P3V3_HOST',
'P1V2_MDIO',
'P5V5',
'MODULE_CASE_TEMP1',
'MODULE_CASE_TEMP2',
'MODULE_CASE_TEMP3',
'MOD_P3V3_IMON',
'PCBA_TEMP'
]
def get_gpio3():
      gpio3_dict = {}
      for item in gpio3:
            # dio = DPin(b, item)
            # gpio3_dict.update({item: dio.state})
            try:
                  ser = serial.Serial(SER_PORT, 115200, timeout=1)
            except Exception as e:
                  print ('MYMSG-->>>' + str(e))
                  return("connect_error1")

            tx1 = ("*GPIO "+ "-g " + str(gpio3.index(item) + 28) + "\r\n").encode()
            ser.write(tx1)

            time.sleep(0.15)
            buffer_string = ''
            while True:
                  buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
                  if str(ser.read(ser.inWaiting())) == 'b\'\'':
                          break

            ser.close()
            s1 = str(buffer_string)
            s2 = s1.split(">")
            s3 = s2[1].split('\\')
            buffer_string = s3[0]
            gpio3_dict.update({item: str(buffer_string)})


      print(str(gpio3_dict))
      return(gpio3_dict)