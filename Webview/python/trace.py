import sys
sys.path.append(r'..\..')
import time
import serial
import configparser

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")


# char *temp1 = "trace tone handle \r\n";
# char *temp2 =  "*TRACE -h/s/g/t/sf/gf [No], [No] = 0, 1,2,3 and 4 for -g\r\n";
# char *temp3 = "-g , 200 hex data string return (each data 16bit, 4 bytes\r\n";
# char *temp4 = "-t , get 1000 samples ADC time , uint is us\r\n";
# char *temp5 = "-sf/gf , set/get trace tone PMW frequency , uint is kHz\r\n";

def check_connect_status():
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        return("connect_error")

    ser.close()
    return 'OK'


def btn_get_freq():
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        return("connect_error1")

    tx1 = ("*TRACE -gf" + "\r\n").encode()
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
    s3 = s2[1].split('k')
    s4 = s3[0]
    return str(s4)


def btn_set_freq(freq_set_p1):
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        return("connect_error1")

    tx1 = ("*TRACE " + "-sf " + str(freq_set_p1) + "\r\n").encode()
    ser.write(tx1)

    time.sleep(0.1)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
        if str(ser.read(ser.inWaiting())) == 'b\'\'':
            break

    ser.close()
    return "OK"


def btn_get_charts():
    try:
        ser = serial.Serial(SER_PORT, 115200, timeout=1)
    except Exception as e:
        print('MYMSG-->>>' + str(e))
        return("connect_error1")

    # sart
    tx1 = ("*TRACE " + "-s" + "\r\n").encode()
    ser.write(tx1)

    time.sleep(0.1)
    buffer_string = ''
    while True:
        buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
        if str(ser.read(ser.inWaiting())) == 'b\'\'':
            break

    # get data
    buffer = ''
    for i in [0,1,2,3]:
      time.sleep(0.1)
      tx1 = ("*TRACE " + "-g " + str(i) + "\r\n").encode()
      ser.write(tx1)
      time.sleep(0.1)
      buffer_string = ''
      while True:
            buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
            if str(ser.read(ser.inWaiting())) == 'b\'\'':
                  break

      s01 = str(buffer_string)
      s02 = s01.split(">")
      s03 = s02[1].split('\\')
      buffer += str(s03[0])

      # list1 = []
      # list2 = []
      list3 = []
      # for i in range(int(len(buffer)/4)):
      for i in range(0,200):
            # list1.append(i)
            # list2.append(int('0x'+buffer[ i*4 : i*4 + 4], 16))
            list3.append([i, int('0x'+buffer[ i*4 : i*4 + 4], 16)])

    ser.close()

    return str(list3)
