
import sys
sys.path.append(r'..\..')
import argparse
import math
import os
import struct
import time
import configparser
from Python.chameleon.crc import Crc32
from Python.chameleon.broker import Broker


cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

b = Broker()
b.port = SER_PORT



def wait_command_complete(time_out = 30):

    returnStatus = 'In_progress'
    
    timeStartTick = time.time()
    status = b.mdio_read(0xB051)
    status = (status & 0xC000)>>14

    while(1):
        if status == 1:
            returnStatus = 'Complete'
            
            break;
        elif status == 3:
            returnStatus = 'Failed'
           
            break;
        elif status == 0:
            returnStatus = 'Idle'
            break
        else:
            if (time.time()-timeStartTick) > time_out:
                returnStatus = status
                print('time out')
                break;
            status = b.mdio_read(0xB051)
            status = (status & 0xC000)>>14
    #returnStatus = 'Idle'
    print(returnStatus)
    return  returnStatus


def download_start():
    print('download start..')
    val = b.mdio_read(0xB04D)
    val &= 0x0FFF#clear bit12-15
    val |= 1 << 12
    b.mdio_write(0xB04D, val)
    #return "Success!"
    if wait_command_complete() == 'Complete':
       return "Success!"
    else:
       return "Failed!"
    

def download_complete():
    print('download complete')
    val = b.mdio_read(0xB04D)
    val &= 0x0FFF#clear bit12-15
    val |= 2 << 12
    b.mdio_write(0xB04D, val)
    #return "Success!"
    if wait_command_complete() == 'Complete':
       time.sleep(5)
       return "Success!"
    else:
       return "Failed!"
def upgrade_run(image):
    print('run '+image)
    images = {'ImageA':3,'ImageB':4}

    val = b.mdio_read(0xB04D)
    val &= 0x0FFF#clear bit12-15
    val |= images[image] << 12
    b.mdio_write(0xB04D, val)

    #return "Success!"
    time.sleep(10)
    status = wait_command_complete()
    if (status == 'Complete') or (status == 'Idle'):
       return "Success!"
    else:
       return "Failed!"

def upgrade_commit(image):
    print('commit '+image)
    images = {'ImageA':8,'ImageB':9}

    val = b.mdio_read(0xB04D)
    val &= 0x0FFF#clear bit12-15
    val |= images[image] << 12
    b.mdio_write(0xB04D, val)

    #return "Success!"
    if wait_command_complete() == 'Complete':
       return "Success!"
    else:
       return "Failed!"

def ReadCurrentImage():
    val = b.mdio_read(0xB051)

    if (val & 0x1000):
        image = 'ImageB'
    else:
        image = 'ImageA'

    print("current running image is ", image)
    return image
    

def upgrade_status():
    command_status = {0:'00:Idle',1:'01:Command completed successfully',2:'10:Command in progress',3:'11:Command failed'}
    isServiceAffect = {0:'0:Service not Affect',1:'1:Service Affect'}
    CurrentRunImages = {0:'0:ImageA',1:'1:ImageB'}
    image_status = {0:'00:No Image',1:'01:Valid Image',2:'10:Bad Image',3:'11:Reserved'}
    CommittedImage = {0:'0:ImageA',1:'1:ImageB'}
    FailureReason = {0:'0:No Error',1:'1:CRC Image Error',2:'2:Length Image Error',3:'3:Flash Write Error',4:'4:Bad Image Error',5:'5~127: Reserved'}

    val = b.mdio_read(0xB051)
    
    status_dict = {}
    status_dict.update({'Upgrade Status Register(0xB051)': hex(val)})

    tempval = (val & 0xC000)>>14
    status_dict.update({'Upgrade Command Status(bit[15:14])': command_status[tempval]})
    tempval = (val & 0x2000)>>13
    status_dict.update({'Download Image Service Affecting Status(bit[13:13])': isServiceAffect[tempval]})
    tempval = (val & 0x1000)>>12
    status_dict.update({'Image Running(bit[12:12])': CurrentRunImages[tempval]})
    tempval = (val & 0x0C00)>>10
    status_dict.update({'Image A Status(bit[11:10])': image_status[tempval]})
    tempval = (val & 0x0300)>>8
    status_dict.update({'Image B Status(bit[9:8])': image_status[tempval]})

    tempval = (val & 0x0080)>>7
    status_dict.update({'Image Committed(bit[7:7])': CommittedImage[tempval]})

    tempval = (val & 0x007F)
    if tempval > 5:
        tempval = 5
    status_dict.update({'Upgrade Command Failure Reason(bit[6:0])': FailureReason[tempval]})
    print(status_dict)
    return status_dict

def package(mainfilepath,abcfilepath):
    print(mainfilepath)
    print(abcfilepath)

    a = mainfilepath.split('.')
    b = abcfilepath.split('.')
    if (a[len(a)-1] != 'bin') or (b[len(b)-1] != 'bin'):
        return " Input File type error!"
    
    
    data = bytearray()
    with open(mainfilepath, 'rb') as f1:
        packageLength = 0x1CC00
        bin1 = f1.read()   
        len1 = len(bin1)
        print(bin1)
        print(len1)

        
        if len1 > (packageLength-4):
            len1 = packageLength-4
        
        bytes1 = bin1[0 : len1]        
        data1 = bytearray(bytes1)
        
        print(data)
        while len1 < (packageLength-4):
            data1.append(0)
            len1 = len1 + 1
        print(hex(len1))
        crcAccum1 = 0xFFFFFFFF
        crcAccum1 = Crc32(crcAccum1, data1, len1)
        print(hex(crcAccum1))
       
        data1.append(crcAccum1 & 0xFF)
        data1.append((crcAccum1 >> 8) & 0xFF)
        data1.append((crcAccum1 >> 16) & 0xFF)
        data1.append((crcAccum1 >> 24) & 0xFF)

        data.extend(data1)

    with open(abcfilepath, 'rb') as f2:
        #packageLength = 0x1CC00
        bin2 = f2.read()   
        len2 = len(bin2)
        print(bin2)
        print(len2)
        
        bytes2 = bin2[0 : len2]
        data2 = bytearray(bytes2)       
        


        if ((len2+4) % 8):
            add_0_count = 8- ((len2+4) % 8)
            for i in range(0,add_0_count):
                data2.append(0) 
            len2 = len2 + add_0_count

        crcAccum = 0xFFFFFFFF
        crcAccum = Crc32(crcAccum, data2, len2)
        print(hex(len2))
        print(hex(crcAccum))

        
        data2.append(crcAccum & 0xFF)
        data2.append((crcAccum >> 8) & 0xFF)
        data2.append((crcAccum >> 16) & 0xFF)
        data2.append((crcAccum >> 24) & 0xFF)

        data.extend(data2)

    filename = 'CFP2-DCO-fw'  + '.bin'
    packagedpath = "../php/" + filename
    with open(packagedpath, 'wb') as f0:
        f0.write(data)
    #print(data)
    return filename + "&nbsp;&nbsp;&nbsp;&nbsp;<a href='" + filename + "'>Get it!</a>"
    #return 'Package complete!'
    


def upgrade_download(filepath):
    print("Download file ",filepath)
    if filepath:
        a = filepath.split('.')
        if a[len(a)-1] != 'bin':
            return "Download file type error!"
        # b.open()
        # print("Open COM!")
        timeStartTick = time.time()
        with open(filepath, 'rb') as f:
            bin0 = f.read()
            len0 = len(bin0)
            print(len0)
            sendindex = 0

            while sendindex < len0:
                blockSize = 256

                if  (sendindex + blockSize) > len0:
                    blockSize = len0 - sendindex

                data = bin0[sendindex:(sendindex+blockSize)]
                
                timeStartTick0 = time.time()
                temp = b.mdio_read(0xb04c)
                while(temp >> 15):#check buf idle                   
                    if (time.time()-timeStartTick0) > 1:
                        # b.close()
                        # print("Close COM!")
                        return "Failed!"
                    temp = b.mdio_read(0xb04c)


                sendlen = int(blockSize/2)
                for i in range(0,sendlen):
                    b.mdio_write(0xbc01+i, data[2*i] | (data[2*i+1] << 8))
                
                b.mdio_write(0xbc00, sendlen)#length
                b.mdio_write(0xb04c, 1 << 15)#set buf ready flag
               

                print(hex(sendindex), hex(blockSize))
                sendindex += blockSize

        print("Dwonload Take time:",time.time()-timeStartTick,"s")
        # b.close()
        # print("Close COM!")
        return "Success!"
    return "No download file!"

# def upgrade(upgrade_steps,downloadfile = ".bin",run_image = "ImageA"):
#     a = downloadfile.split('.')
#     if a[len(a)-1] != 'bin':
#         return "Download file type error!"
#     for i in range(30):
#         # info = open('../php/up_info.txt', 'w')
#         # info.write("next step: start, line#" + str(i))
#         # info.close()
#         time.sleep(2)

#     return 'success'

        
# def upgrade(upgrade_steps,downloadfile = ".bin",run_image = "ImageA"):
#     a = downloadfile.split('.')
#     info = open('../php/up_info.txt', 'w')
#     if a[len(a)-1] != 'bin':
#         return "Download file type error!"
      
#     if upgrade_steps == 'upgrade':
#         upgrade_next_step = 'start'
#         #upgrade_next_step = 'run'
#         #run_image = 'ImageB'
#     else:
#         upgrade_next_step = upgrade_steps

#     status = 'Success'

#     if upgrade_next_step == 'start':
#         download_start()
#         if upgrade_steps == 'upgrade':
#             if wait_command_complete() == 'Complete':
#                 upgrade_next_step = 'download'
#                 print("next step:",upgrade_next_step)
#                 info.write("next step:"+upgrade_next_step)
#             else:
#                 status = 'Download Start Failed!'
#                 info.write("next step:"+upgrade_next_step)

    
#     if upgrade_next_step == 'download':
#         if upgrade_download(downloadfile) == "Download Complete!":
#             if upgrade_steps == 'upgrade':
#                 upgrade_next_step = 'dl_complete'
#                 print("next step:",upgrade_next_step)   
#                 info.write("next step:"+upgrade_next_step)  
#         else:
#             status = 'Download Failed!'

#     if upgrade_next_step == 'dl_complete':
#         download_complete()
#         if upgrade_steps == 'upgrade':
#             if wait_command_complete() == 'Complete':
#                 current_image = ReadCurrentImage()
#                 if current_image == 'ImageA':
#                     run_image = 'ImageB'
#                 else:
#                     run_image = 'ImageA'
#                 upgrade_next_step = 'run'
                
#                 print("next step:",upgrade_next_step)
#                 time.sleep(3)
#             else:
#                 status = 'Download complete Failed!'
        
#     if upgrade_next_step == 'run':
#         upgrade_run(run_image)
#         if upgrade_steps == 'upgrade':
#             time.sleep(10) 
#             mstatus = wait_command_complete()
#             if (mstatus == 'Complete') or (mstatus == 'Idle'):                   

#                 upgrade_next_step = 'commit'
#                 print("next step:",upgrade_next_step)
#                 info.write("next step:"+upgrade_next_step)
            
#             else:
#                 status = 'Upgrade run Failed!'               

#     if upgrade_next_step == 'commit':

#         upgrade_commit(run_image)
#         if upgrade_steps == 'upgrade':      
#             if wait_command_complete() == 'Complete':    
#                 status = 'Upgrade Success!'
#             else:
#                 status = 'Upgrade commit Failed!'       
    
#     print(status)
#     info.write(status)
#     info.close()
#     return status
def upgrade(upgrade_steps,downloadfile = ".bin",run_image = "ImageA"):
    a = downloadfile.split('.')

    if a[len(a)-1] != 'bin':
        return "Download file type error!"
      
    if upgrade_steps == 'upgrade':
        upgrade_next_step = 'start'
        #upgrade_next_step = 'run'
        #run_image = 'ImageB'
    else:
        upgrade_next_step = upgrade_steps

    status = 'Success'

    if upgrade_next_step == 'start':
        status = download_start()

        if upgrade_steps == 'upgrade':
            if status == 'Success!':
                upgrade_next_step = 'download'
                print("next step:",upgrade_next_step) 
    
    if upgrade_next_step == 'download':
        status = upgrade_download(downloadfile)
        if upgrade_steps == 'upgrade':
            if status == 'Download Complete!':
                upgrade_next_step = 'dl_complete'
                print("next step:",upgrade_next_step)


    if upgrade_next_step == 'dl_complete':
        status = download_complete()
        if upgrade_steps == 'upgrade':
            if status == 'Success!':
                upgrade_next_step = 'run'
                current_image = ReadCurrentImage()
                if current_image == 'ImageA':
                    run_image = 'ImageB'
                else:
                    run_image = 'ImageA'
                upgrade_next_step = 'run'
                print("next step:",upgrade_next_step)
        
        
    if upgrade_next_step == 'run':
        status = upgrade_run(run_image)
        if upgrade_steps == 'upgrade':
            if status == 'Success!':
                upgrade_next_step = 'commit'
                print("next step:",upgrade_next_step)
                      

    if upgrade_next_step == 'commit':
        status = upgrade_commit(run_image)
              
    
    print(status)

    return status
     

if __name__ == '__main__':
    
    #upgrade('start')
    #upgrade('download','D:/08-GUI/CFP2-DCO-fw.bin')
    #upgrade('dl_complete')
    #upgrade('run','.bin','ImageA')
    #upgrade('commit','.bin' ,'ImageB')

    upgrade('upgrade','D:/08-GUI/CFP2-DCO-fw.bin')


