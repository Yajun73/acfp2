import sys
import time
import struct
import os

from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from .flash import Flash
from .version import Version
from .common import dumpHex
from .imc import IMC

class Upgrade:
    UPGRADE_BLOCK_SIZE = 128
       
    UPGRADE_COMMAND_STATUS_IDLE = 0
    UPGRADE_COMMAND_STATUS_COMPLETED = 1
    UPGRADE_COMMAND_STATUS_IN_PROGRESS = 2
    UPGRADE_COMMAND_STATUS_FAILED = 3
          
    UPGRADE_FAILURE_REASON_NO_ERROR = 0
    UPGRADE_FAILURE_REASON_CRC_IMAGE_ERROR = 1
    UPGRADE_FAILURE_REASON_LENGTH_IMAGE_ERROR = 2
    UPGRADE_FAILURE_REASON_FLASH_WRITE_ERROR = 3
    UPGRADE_FAILURE_REASON_BAD_IMAGE_ERROR = 4
    UPGRADE_FAILURE_REASON_OTHER_ERROR = 5
            
    FW_BIN_TAIL_LEN = 0x10        
    
    COMMAND_TIMEOUT = 120
    COMMAND_STATUS_TIMEOUT = 0xDEAD

    def __init__(self, broker):
        self._b = broker
        self._b.mdio_write_set_ready()
        
    def get_max_upgrade_data_block_size(self):
        # return self.UPGRADE_BLOCK_SIZE 
        return self._b.mdio_read(0xb04c) & 0x7fff   # 128 * uint16_t = 256 bytes

    def get_upgrade_command_status(self):
        # print('get b051')
        status = self._b.mdio_read(0xB051) >> 14
        # print('b051=', status)
        return status        
                
    def wait_command_complete(self, time_out = 600):
        returnStatus = 'In_progress'    
        timeStartTick = time.time()
        status = self.get_upgrade_command_status()
        while(1):
            if status == self.UPGRADE_COMMAND_STATUS_COMPLETED:
                returnStatus = 'Complete'            
                break
            elif status == self.UPGRADE_COMMAND_STATUS_FAILED:
                returnStatus = 'Failed'           
                break
            elif status == self.UPGRADE_COMMAND_STATUS_IDLE:
                returnStatus = 'Idle'
                break
            else: # in progress
                # print(status)            
                if (time.time() - timeStartTick) > time_out:
                    returnStatus = status
                    print('wait_command_complete time out, status=', status)
                    break
                
            status = self.get_upgrade_command_status()  
        print(returnStatus)          
        return  returnStatus

    def wait_cmd_complete(self):
        epoch = time.time()
        while True:
            status = self._b.mdio_read(0xb051) >> 14
            if status == 0b01: # success
                return True
            elif status == 0b11: 
                print('exec start failed, status=', status)
                return status
            if (time.time() - epoch) > self.COMMAND_TIMEOUT:
                print('exec start timeout')
                return self.COMMAND_STATUS_TIMEOUT

    def start(self):
        print('download start..')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 1 << 12)  
        return self.wait_cmd_complete()      

    def wait_upgrade_data_block_is_ready(self):
        epoch = time.time()
        epoch1 = time.time()
        while(self._b.mdio_read(0xb04c) >> 15): # Check Upgrade Data Block Ready          
            if (time.time() - epoch) > 1:
                print('Upgrade data block ready waiting ...')                
                epoch = time.time()                
            if time.time() - epoch1 > 3600: #hehbtest
                print('wait b04c.bit15, timeout...')
                sys.exit(0)

    def get_npsbf_header(self, filepath):
        with open(filepath, 'rb') as f:     
            bin0 = f.read()   
            npsbf_header = {}
            npsbf_header['identifier'] = struct.unpack('<I', bin0[0:4])[0]          
            if npsbf_header['identifier'] == 0x20200505:
                npsbf_header['is_new_format'] = 1
                npsbf_header['valid_bits'] = struct.unpack('<H', bin0[6:8])[0]
                npsbf_header['main_revision'] = struct.unpack('<I', bin0[0x21c:0x220])[0] # main version
                # npsbf_header['main_revision'] = struct.unpack('<I', bin0[8:12])[0]
                npsbf_header['main_length'] = struct.unpack('<I', bin0[12:16])[0]
                npsbf_header['main_crc'] = struct.unpack('<I', bin0[16:20])[0]
                print('valid_bits:', hex(npsbf_header['valid_bits']))
                print('main_revision:', hex(npsbf_header['main_revision']))
                print('main_length:', hex(npsbf_header['main_length']))
                print('main_crc:', hex(npsbf_header['main_crc']))
            else:
                print('old merge file')
                npsbf_header['is_new_format'] = 0
                npsbf_header['main_revision'] = struct.unpack('<I', bin0[0x11c:0x120])[0]
                npsbf_header['main_crc'] = struct.unpack('<I', bin0[Flash.MAX_MAIN_CODE_SIZE - 4 : Flash.MAX_MAIN_CODE_SIZE])[0] 
                print('main_revision:', hex(npsbf_header['main_revision']))
                print('main_crc:', hex(npsbf_header['main_crc']))
                 
            f.close()
            return npsbf_header
                            
    def download(self, filepath):
        print("Download file ",filepath)
        if not filepath:
            return "No download file!"
            # raise ValueError("No download file!")
        
        # npsbf_header = self.get_npsbf_header(filepath)        
        arr = filepath.split('.')
        if arr[len(arr)-1] != 'bin':
            return "Download file type error!"

        ver = Version(self._b)
        # print('current running FW version:', hex(ver.val['A_image']))
        
        timeStartTick = time.time()
        with open(filepath, 'rb') as f:
            bin0 = f.read()
            len0 = len(bin0)
            print(len0)
            sendindex = 0
            retry_count = 0

            while sendindex < len0:
                blockSize = self.get_max_upgrade_data_block_size() * 2  # 128 registers = 256 bytes
                if  (sendindex + blockSize) > len0:
                    blockSize = len0 - sendindex
                print(hex(sendindex), hex(blockSize))                
                data = bin0[sendindex:(sendindex + blockSize)]                
                
                self.wait_upgrade_data_block_is_ready()
                
                sendlen = int(blockSize / 2)

                if ver.val['A_image'] < 0x20c00: # slow speed
                    for i in range(0, sendlen):  
                        if (ver.val['A_image'] < 0x20700): # old little order 
                            self._b.mdio_write_nowait(0xbc01 + i, data[2*i] | (data[2*i + 1] << 8))    
                        else:  # big order, MSA standard
                            self._b.mdio_write_nowait(0xbc01 + i, (data[2*i] << 8) | data[2*i + 1]) 
                else: # high speed
                    if (ver.val['A_image'] < 0x20700): # old little order 
                        self._b.mdio_sw(0xbc01, self._b.b2le(data))
                    else:  # big order, MSA standard                                
                        self._b.mdio_sw(0xbc01, data)

                stream = []
                if (ver.val['A_image'] < 0x207ff):
                    stream = struct.pack('>H', sendlen) + data
                    crc32 = CRC32_old(DEFAULT_CRC32_INIT_VALUE_OLD, stream, len(stream))    
                else:    
                    stream = data
                    crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))    
                self._b.mdio_write_nowait(0xbc01+sendlen, crc32 >> 16)                    
                self._b.mdio_write_nowait(0xbc01+sendlen+1, crc32 & 0xffff)                    
                # dumpHex('stream:', stream)
                print('crc', hex(crc32))      
                
                self._b.mdio_write(0xbc00, sendlen) #length

                self._b.mdio_write(0xb04c, self._b.mdio_read(0xb04c) | (1 << 15)) # trigger moudle to read                 
                
                self.wait_upgrade_data_block_is_ready()
                
                # Check CRC
                if self.get_upgrade_command_status() == self.UPGRADE_COMMAND_STATUS_FAILED:   
                    if (self._b.mdio_read(0xb051) & 0x7f) == self.UPGRADE_FAILURE_REASON_CRC_IMAGE_ERROR:                        
                        print('CRC error, retry...')
                        retry_count += 1
                        if retry_count > 3:
                            print('Abort for CRC error!')
                            self.abort()
                            return "Abort for CRC error!"
                        time.sleep(0.01)
                        continue
                    if (self._b.mdio_read(0xb051) & 0x7f) == self.UPGRADE_FAILURE_REASON_BAD_IMAGE_ERROR:                        
                        print('bad image error!')
                        return "Bad image erro error!"
                retry_count = 0
                                    
                sendindex += blockSize

            print("Download done, time:", time.time() - timeStartTick,"s")
            return "Success!"
                                      
    def complete(self):
        print('download complete')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 2 << 12)        
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"

    def running_image_is_A(self):
        running = self._b.mdio_read(0xb051) & (1 << 12)
        return running == 0
    
    def ReadCurrentImage(self):
        if self.running_image_is_A():
            image = 'A'
        else:
            image = 'B'            
        return image    
    
    def run(self): # try run another image
        if self.running_image_is_A():
            return self.run_image('B')
        else:        
            return self.run_image('A')            

    def run_image(self, image):
        print('try run:', image)
        images = {'A':3, 'B':4}        
        # print(image, images[image])
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, images[image] << 12)
        time.sleep(10)    
        # double check 0xb051 and 0xb050 to conclude whether try run is successful 
        status = self.wait_command_complete()        
        if status != 'Complete' and status != 'Idle':
            return "Failed!"
        if (self._b.mdio_read(0xb050) >> 15 & 1) != 1:
            return "Failed for b050.15"
        return "Success!" 
    
    def commit(self, image):
        print('commit:', image)
        images = {'A':8, 'B':9}
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, images[image] << 12)
        # if self.wait_command_complete() == 'Complete':
        #     return "Success!"
        # else:
        #     return "Failed!"

        if self._b.mdio_write_wait_ready(300) == False:
            print('commit timeout!')
            return "Failed!"

        if self.get_upgrade_command_status() == self.UPGRADE_COMMAND_STATUS_COMPLETED: 
            return "Success!"
        else:
            print('status=', self.get_upgrade_command_status())
            return "Failed!"         
    
    def abort(self):
        print('download abort')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 5 << 12)
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"
            
    def get_file_crc_info(self, merged_file):        
        npsbf_header = self.get_npsbf_header(merged_file)
        rsp = {}
        rsp['version'] = npsbf_header['main_revision']
        rsp['crc32'] = npsbf_header['main_crc']
        rsp['is_new_format'] = npsbf_header['is_new_format']
        return rsp

    def status(self):
        command_status = {0:'00:Idle',1:'01:Command completed successfully',2:'10:Command in progress',3:'11:Command failed'}
        isServiceAffect = {0:'0:Service not Affect',1:'1:Service Affect'}
        CurrentRunImages = {0:'0:ImageA',1:'1:ImageB'}
        image_status = {0:'00:No Image',1:'01:Valid Image',2:'10:Bad Image',3:'11:Reserved'}
        CommittedImage = {0:'0:ImageA',1:'1:ImageB'}
        FailureReason = {0:'0:No Error',1:'1:CRC Image Error',2:'2:Length Image Error',3:'3:Flash Write Error',4:'4:Bad Image Error',5:'5~127: Reserved'}
        val = self._b.mdio_read(0xB051)        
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
        # print(status_dict)
        return status_dict

    def copy(self):        
        if (self.running_image_is_A()):
            print('running is A, copy to B')
            self._b.mdio_write_bits(0xb04d, 0b1111 << 12, 6 << 12)   # copy A -> B           
        else:
            print('running is B, copy to A')
            self._b.mdio_write_bits(0xb04d, 0b1111 << 12, 7 << 12)   # copy B -> A
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"        
            
    def copyx(self):
        print(hex(self._b.mdio_read(0xb051)))
        flash = Flash(self._b)        
        imc = IMC(self._b)                
        flash.mem_copy()
        imc.mem_copy()
        k1b1, = struct.unpack('<I', flash.mem_read(0x3dfe0, 2))
        flash.mem_erase(0x3dfe0)
        flash.mem_write(0x3dfe0, struct.pack('<I', k1b1) + b'\x00'*4)

        k1b1, = struct.unpack('<I', imc.mem_read(0x3dfe0, 2))
        imc.mem_erase(0x3dfe0)
        imc.mem_write(0x3dfe0, struct.pack('<I', k1b1) + b'\x00'*4)
        #hex(broker.mdio_read(0xb051))
        print("copy image from active image to another image OK")
               
    def activate(self):
        running_image = self.ReadCurrentImage()
        print('running is {}, before'.format(running_image))
        if (running_image == 'A'):
            target_image = 'B'
        else:
            target_image = 'A'        
        self.run() # run another image
        time.sleep(10)
        self.commit(target_image)        
        time.sleep(1)        
        running_image = self.ReadCurrentImage()
        print('running is {}, after'.format(running_image))

    def activatex(self):    
        flash = Flash(self._b)        
        imc = IMC(self._b)
        print(hex(self._b.mdio_read(0xb051)))
        running_image = self.ReadCurrentImage()
        print('running is {}, before'.format(running_image))
        
        k1b1, = struct.unpack('<I', flash.mem_read(0x1dfe0,2))
        flash.mem_erase(0x3dfe0)
        flash.mem_write(0x3dfe0, struct.pack('<I', k1b1 + 1) + b'\x00'*12)

        k1b1, = struct.unpack('<I', imc.mem_read(0x1dfe0,2))
        imc.mem_erase(0x3dfe0)
        imc.mem_write(0x3dfe0, struct.pack('<I', k1b1 + 1) + b'\x00'*12)
        print("Force to activate OK, Please restart module!")

