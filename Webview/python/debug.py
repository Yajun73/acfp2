import serial
import time
import configparser
import os
import serial.tools.list_ports

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT 	 = cf.get("device", "port")
SER_BAUDRATE = cf.getint("device", "baudrate")

def set_debug_cmdstr(cmd_str):
	try:
		ser = serial.Serial(SER_PORT, 115200, timeout=None)
	except Exception as e:
		print('MYMSG-->>>' + str(e))
		return("connect_error")

	tx1 = (cmd_str  + "\r\n").encode()
	ser.write(tx1)

	time.sleep(1)
	buffer_string = ''
	# while True:
	# 	buffer_string = buffer_string + str(ser.read(ser.inWaiting()))
	# 	if str(ser.read(ser.inWaiting())) == 'b\'\'':
	# 		break
	n = ser.inWaiting()
	if n:
		buffer_string = buffer_string + str(ser.read(n))

	###print(buffer_string)
	ser.close()
	return (buffer_string.encode()).decode()

