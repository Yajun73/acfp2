import sys
import time
import struct
import os

from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_new,CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from .flash import Flash
from .version import Version
from .common import dumpHex
from .imc import IMC
from .flash import Flash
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
    USTATE_LIST = ["INIT","SA1","SA2","SA3","SA4","SA5","SB1","SB2","SB3","SB4","SB5",]
    Upgrade_Command_Status_LIST = ["Idle","Command completed successfully", "Command in progress","Command failed"]
    Affecting_Status_LIST = ["Not Service Affecting", "Service Affecting"]
    Image_Running_LIST = ["Image A", "Image B"]
    IMAGE_A_STATUS_LIST = ["No Image", "Valid Image Present", "Image Present is Bad","Reserved"]
    IMAGE_B_STATUS_LIST = ["No Image", "Valid Image Present", "Image Present is Bad", "Reserved"]
    IMAGE_COMMITTED_LIST = ["Image A","Image B"]
    UPGRADE_FAILURE_REASON_LIST =["No Error","CRC Image Error","Length Image Error","Flash Write Error","Bad Image Error","Other Error"]

    def __init__(self, broker):
        self._b = broker
        self._flash = Flash(broker)
        self._imc = IMC(broker)
        self._b.mdio_write_set_ready()

    def get_b051_status(self):
        v_b051 = self._b.mdio_read(0xb051)
        cmd_status = (v_b051 >> 14)&0b11
        affecting_status = (v_b051 >> 13)&0b1
        img_running = (v_b051 >> 12)&0b1
        img_A_status = (v_b051 >> 10)&0b11
        img_B_status = (v_b051 >> 8) & 0b11
        img_commited = (v_b051 >> 7) & 0b1
        failure_reason = (v_b051 >> 0) & 0b1111111
        print(" cmd_status:{}\n affecting_status:{}\n img_running:{}\n img_A_status:{}\n img_B_status:{}\n img_commited:{}\n failure_Reason:{}".format(
            Upgrade.Upgrade_Command_Status_LIST[cmd_status],
            Upgrade.Affecting_Status_LIST[affecting_status],
            Upgrade.Image_Running_LIST[img_running],
            Upgrade.IMAGE_A_STATUS_LIST[img_A_status],
            Upgrade.IMAGE_B_STATUS_LIST[img_B_status],
            Upgrade.IMAGE_COMMITTED_LIST[img_commited],
            Upgrade.UPGRADE_FAILURE_REASON_LIST[failure_reason],
        ))

    def get_max_upgrade_data_block_size(self):
        # return self.UPGRADE_BLOCK_SIZE 
        return self._b.mdio_read(0xb04c) & 0x7fff  # 128 * uint16_t = 256 bytes

    def get_upgrade_command_status(self):
        status = self._b.mdio_read(0xB051) >> 14
        # print('get_upgrade_command_status: b051={:#x}'.format(self._b.mdio_read(0xB051)))
        return status

    def get_upgrade_error_code(self):
        err_code = self._b.mdio_read(0xb051) & 0x7f
        return err_code

    def get_curr_running_info(self):
        feecon1, = struct.unpack('<Q', self._flash.mem_read(Flash.FEECON1_ADDR, 4))
        k1b0_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K1B0_ADDR, 4))
        k2b0_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K2B0_ADDR, 4))
        k1b1_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K1B1_ADDR, 4))
        k2b1_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K2B1_ADDR, 4))
        kernel_dld_b0_m, = struct.unpack('<Q', self._flash.mem_read(Flash.B0_KERNEL_DLD_TIMEOUT_ADDR, 4))
        kernel_dld_b1_m, = struct.unpack('<Q', self._flash.mem_read(Flash.B1_KERNEL_DLD_TIMEOUT_ADDR, 4))
        active_image = 'Image_B' if feecon1&(1<<3) else 'Image_A'
        inactive_image = 'Image_A' if feecon1 & (1 << 3) else 'Image_B'
        # return {'FEECON1':hex(feecon1),
        #         "Active": "{},k1b0_m={} k2b0_m={}".format(image,k1b0_m,k2b0_m),
        #         "inActive": "{},k1b0_m={} k2b0_m={}".format(image,k1b0_m,k2b0_m)}
        print("FEECON1: {:#x}\n"
              "Active: \t{},\tk1b0_m={:#010x} \tk2b0_m={:#010x}\tkernel_dld_b0_m={}\n"
              "inActive: \t{},\tk1b1_m={:#010x} \tk2b1_m={:#010x}\tkernel_dld_b1_m={}".format(feecon1,
                                                        active_image,k1b0_m,k2b0_m,kernel_dld_b0_m,
                                                        inactive_image,k1b1_m,k2b1_m,kernel_dld_b1_m)
              )

    def get_ustate_inmcuflash(self):
        image_state, = struct.unpack('<Q', self._flash.mem_read(Flash.USTATE_ADDR, 4))
        return self.USTATE_LIST[int(image_state)]

    def get_ustate_flag_inmcuflash(self):
        image_state, = struct.unpack('<Q', self._flash.mem_read(Flash.USTATE_ADDR, 4))
        active_running, = struct.unpack('<Q', self._flash.mem_read(Flash.ACTIVE_RUN_FLAG_ADDR, 4))
        active_committed, = struct.unpack('<Q', self._flash.mem_read(Flash.ACTIVE_COMMIT_FLAG_ADDR, 4))
        active_valid, = struct.unpack('<Q', self._flash.mem_read(Flash.ACTIVE_VALID_FLAG_ADDR, 4))
        inactive_running, = struct.unpack('<Q', self._flash.mem_read(Flash.INACTIVE_RUN_FLAG_ADDR, 4))
        inactive_committed, = struct.unpack('<Q', self._flash.mem_read(Flash.INACTIVE_COMMIT_FLAG_ADDR, 4))
        inactive_valid, = struct.unpack('<Q', self._flash.mem_read(Flash.INACTIVE_VALID_FLAG_ADDR, 4))
        results = {}
        results["upgrade_state:"] = self.USTATE_LIST[int(image_state)]
        results["active_running"] = active_running == Flash.RUNNING_VALUE
        results["active_committed"] = active_committed == Flash.COMMITED_VALUE
        results["active_valid"] = active_valid == Flash.STA_VALID_VALUE
        results["inactive_running"] = inactive_running == Flash.RUNNING_VALUE
        results["inactive_committed"] = inactive_committed == Flash.COMMITED_VALUE
        results["inactive_valid"] = inactive_valid == Flash.STA_VALID_VALUE
        return results

    def get_keys_info(self):
        k1b0_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K1B0_ADDR, 4))
        k2b0_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K2B0_ADDR, 4))
        k1b1_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K1B1_ADDR, 4))
        k2b1_m, = struct.unpack('<Q', self._flash.mem_read(Flash.K2B1_ADDR, 4))

        k1b0_s, = struct.unpack('<Q', self._imc.mem_read(Flash.K1B0_ADDR, 4))
        k2b0_s, = struct.unpack('<Q', self._imc.mem_read(Flash.K2B0_ADDR, 4))
        k1b1_s, = struct.unpack('<Q', self._imc.mem_read(Flash.K1B1_ADDR, 4))
        k2b1_s, = struct.unpack('<Q', self._imc.mem_read(Flash.K2B1_ADDR, 4))
        results = {}
        results["k1b0_m"] = k1b0_m
        results["k2b0_m"] = k2b0_m
        results["k1b1_m"] = k1b1_m
        results["k2b1_m"] = k2b1_m
        results["k1b0_s"] = k1b0_s
        results["k2b0_s"] = k2b0_s
        results["k1b1_s"] = k1b1_s
        results["k2b1_s"] = k2b1_s

        return results


    def wait_command_complete(self, time_out=600):
        returnStatus = 'In_progress'
        timeStartTick = time.time()
        # self._b.mdio_write_wait_ready(100)
        status = self.get_upgrade_command_status()
        while (1):
            if status == self.UPGRADE_COMMAND_STATUS_COMPLETED:
                print("upgrade_state:{}".format(self.get_ustate_inmcuflash()))
                returnStatus = 'Complete'
                break
            elif status == self.UPGRADE_COMMAND_STATUS_FAILED:
                returnStatus = 'Failed'
                break
            elif status == self.UPGRADE_COMMAND_STATUS_IDLE:
                returnStatus = 'Idle'
                break
            else:  # in progress
                # print(status)            
                if (time.time() - timeStartTick) > time_out:
                    returnStatus = status
                    print('wait_command_complete time out, status=', status)
                    break

            status = self.get_upgrade_command_status()
        print(returnStatus)
        return returnStatus

    def wait_cmd_complete(self):
        epoch = time.time()
        while True:
            status = self._b.mdio_read(0xb051) >> 14
            if status == 0b01:  # success
                print("upgrade_state:{}".format(self.get_ustate_inmcuflash()))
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
        if self._b.mdio_write_wait_ready(10) == False:
            print('start timeout!')
            return "Failed!"
        # return self.wait_cmd_complete()
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"


    def wait_upgrade_data_block_is_ready(self):
        epoch = time.time()
        epoch1 = time.time()
        # print("wait_upgrade_data_block_is_ready: 0xb04c:{:#x}".format(self._b.mdio_read(0xb04c)))
        while (self._b.mdio_read(0xb04c) >> 15):  # Check Upgrade Data Block Ready
            if (time.time() - epoch) > 1:
                # print('\r\t\t\t\t\tUpgrade data block ready waiting ...',end='')
                epoch = time.time()
            if time.time() - epoch1 > 3600:  # hehbtest
                print('wait b04c.bit15, timeout...')
                sys.exit(0)
        # print('Upgrade data block is ready')

    def get_npsbf_header(self, filepath):
        with open(filepath, 'rb') as f:
            bin0 = f.read()
            npsbf_header = {}
            npsbf_header['identifier'] = struct.unpack('<I', bin0[0:4])[0]
            if npsbf_header['identifier'] == Flash.NPSBF_MAGIC_WORD:
                npsbf_header['is_new_format'] = 1
                npsbf_header['valid_bits'] = struct.unpack('<H', bin0[6:8])[0]
                # npsbf_header['main_revision'] = struct.unpack('<I', bin0[Flash.VERSION_BASE_ADDR+0x100:Flash.VERSION_BASE_ADDR+0x100+4])[0] # main version
                npsbf_header['main_revision'] = struct.unpack('<I', bin0[8:12])[0]
                npsbf_header['main_length'] = struct.unpack('<I', bin0[12:16])[0]
                npsbf_header['main_crc'] = struct.unpack('<I', bin0[16:20])[0]
                print('valid_bits:', hex(npsbf_header['valid_bits']))
                print('main_revision:', hex(npsbf_header['main_revision']))
                print('main_length:', hex(npsbf_header['main_length']))
                print('main_crc:', hex(npsbf_header['main_crc']))
            else:
                print('error merge file')
                # npsbf_header['is_new_format'] = 0
                # npsbf_header['main_revision'] = struct.unpack('<I', bin0[0x11c:0x120])[0]
                # npsbf_header['main_crc'] = struct.unpack('<I', bin0[Flash.MAX_MAIN_CODE_SIZE - 4 : Flash.MAX_MAIN_CODE_SIZE])[0]
                # print('main_revision:', hex(npsbf_header['main_revision']))
                # print('main_crc:', hex(npsbf_header['main_crc']))
                #
            f.close()
            return npsbf_header

    def download(self, filepath):
        print("Download file ", filepath)
        if not filepath:
            return "No download file!"
            # raise ValueError("No download file!")

        # npsbf_header = self.get_npsbf_header(filepath)        
        arr = filepath.split('.')
        if arr[len(arr) - 1] != 'bin':
            return "Download file type error!"

        ver = Version(self._b)
        # print('current running FW version:', hex(ver.val['A_image']))

        timeStartTick = time.time()
        with open(filepath, 'rb') as f:
            bin0 = f.read()
            len0 = len(bin0)
            print("bin_len:{:#x}".format(len0))
            sendindex = 0
            retry_count = 0

            while sendindex < len0:
                blockSize = self.get_max_upgrade_data_block_size() * 2  # 128 registers = 256 bytes
                if (sendindex + blockSize) > len0:
                    blockSize = len0 - sendindex
                print("\rsendindex:{:#x}, blockSize:{:#x}, ({:05d}/{:05d}) ".format(sendindex,
                                                                                   blockSize,
                                                                                   (int)(sendindex/blockSize) +1,
                                                                                   len0//blockSize),
                      end='',flush=True)
                data = bin0[sendindex:(sendindex + blockSize)]

                self.wait_upgrade_data_block_is_ready()

                sendlen = int(blockSize / 2)
                # High speed
                self._b.mdio_sw(0xbc01, data)
                # slow speed
                # print()
                # for i in range(0, sendlen):
                #     # big order, MSA standard
                #     self._b.mdio_write_nowait(0xbc01 + i, (data[2 * i] << 8) | data[2 * i + 1])
                #     print("\rblock idx:{}".format(i), end= '',flush=True)
                stream = []
                stream = data
                crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))
                # crc32_new = CRC32_new(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))
                self._b.mdio_write_nowait(0xbc01 + sendlen, crc32 >> 16)            # big-endian
                self._b.mdio_write_nowait(0xbc01 + sendlen + 1, crc32 & 0xffff)     # big-endian
                print(' crc: {:#x}'.format(crc32), end='',flush=True)
                # print('crc: {:#x}, crc_new: {:#x}\t'.format(crc32, crc32_new), end='')
                self._b.mdio_write_nowait(0xbc00, sendlen)  # length, little-endian

                self._b.mdio_write(0xb04c, self._b.mdio_read(0xb04c) | (1 << 15))  # trigger moudle to read

                self.wait_upgrade_data_block_is_ready()  # check block_done() is completed

                # Check CRC
                if self.get_upgrade_command_status() == self.UPGRADE_COMMAND_STATUS_FAILED:
                    if self.get_upgrade_error_code() == self.UPGRADE_FAILURE_REASON_CRC_IMAGE_ERROR:
                        print('\r CRC error, retry...', end='')
                        retry_count += 1
                        if retry_count > 3:
                            print('Abort for CRC error!')
                            self.abort()
                            return "Abort for CRC error!"
                        time.sleep(0.01)
                        continue
                    if self.get_upgrade_error_code() == self.UPGRADE_FAILURE_REASON_BAD_IMAGE_ERROR:
                        print(' bad image error!')
                        return "Bad image erro error!"
                    if self.get_upgrade_error_code() == self.UPGRADE_FAILURE_REASON_OTHER_ERROR:
                        print(' other error!')
                        return "download error!"
                retry_count = 0

                sendindex += blockSize

            print("Download done, time:", time.time() - timeStartTick, "s")
            print("upgrade_state:{}".format(self.get_ustate_inmcuflash()))
            return "Success!"

    def complete(self):
        print('download complete')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 2 << 12)
        if self._b.mdio_write_wait_ready(20) == False:
            print('complete timeout!')
            return "Failed!"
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

    def run(self):  # try run another image
        if self.running_image_is_A():
            return self.run_image('B')
        else:
            return self.run_image('A')

    def run_image(self, image):
        print('try run:', image)
        images = {'A': 3, 'B': 4}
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
        images = {'A': 8, 'B': 9}
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, images[image] << 12)
        if self._b.mdio_write_wait_ready(10) == False:
            print('commit timeout!')
            return "Failed!"
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"

        # if self._b.mdio_write_wait_ready(300) == False:
        #     print('commit timeout!')
        #     return "Failed!"
        #
        # if self.get_upgrade_command_status() == self.UPGRADE_COMMAND_STATUS_COMPLETED:
        #     return "Success!"
        # else:
        #     print('status=', self.get_upgrade_command_status())
        #     return "Failed!"

    def abort(self):
        print('download abort')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 5 << 12)
        if self._b.mdio_write_wait_ready(10) == False:
            print('abort timeout!')
            return "Failed!"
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
        command_status = {0: '00:Idle', 1: '01:Command completed successfully', 2: '10:Command in progress',
                          3: '11:Command failed'}
        isServiceAffect = {0: '0:Service not Affect', 1: '1:Service Affect'}
        CurrentRunImages = {0: '0:ImageA', 1: '1:ImageB'}
        image_status = {0: '00:No Image', 1: '01:Valid Image', 2: '10:Bad Image', 3: '11:Reserved'}
        CommittedImage = {0: '0:ImageA', 1: '1:ImageB'}
        FailureReason = {0: '0:No Error', 1: '1:CRC Image Error', 2: '2:Length Image Error', 3: '3:Flash Write Error',
                         4: '4:Bad Image Error', 5: '5~127: Reserved'}
        val = self._b.mdio_read(0xB051)
        status_dict = {}
        status_dict.update({'Upgrade Status Register(0xB051)': hex(val)})
        tempval = (val & 0xC000) >> 14
        status_dict.update({'Upgrade Command Status(bit[15:14])': command_status[tempval]})
        tempval = (val & 0x2000) >> 13
        status_dict.update({'Download Image Service Affecting Status(bit[13:13])': isServiceAffect[tempval]})
        tempval = (val & 0x1000) >> 12
        status_dict.update({'Image Running(bit[12:12])': CurrentRunImages[tempval]})
        tempval = (val & 0x0C00) >> 10
        status_dict.update({'Image A Status(bit[11:10])': image_status[tempval]})
        tempval = (val & 0x0300) >> 8
        status_dict.update({'Image B Status(bit[9:8])': image_status[tempval]})
        tempval = (val & 0x0080) >> 7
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
            self._b.mdio_write_bits(0xb04d, 0b1111 << 12, 6 << 12)  # copy A -> B
        else:
            print('running is B, copy to A')
            self._b.mdio_write_bits(0xb04d, 0b1111 << 12, 7 << 12)  # copy B -> A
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
        # k1b1, = struct.unpack('<I', flash.mem_read(0x3dfe0, 2))
        # flash.mem_erase(0x3dfe0)
        # flash.mem_write(0x3dfe0, struct.pack('<I', k1b1) + b'\x00' * 4)
        #
        # k1b1, = struct.unpack('<I', imc.mem_read(0x3dfe0, 2))
        # imc.mem_erase(0x3dfe0)
        # imc.mem_write(0x3dfe0, struct.pack('<I', k1b1) + b'\x00' * 4)
        # hex(broker.mdio_read(0xb051))
        print("copy image from active image to another image OK")

    def activate(self):
        running_image = self.ReadCurrentImage()
        print('running is {}, before'.format(running_image))
        if (running_image == 'A'):
            target_image = 'B'
        else:
            target_image = 'A'
        self.run()  # run another image
        time.sleep(10)
        self.commit(target_image)
        time.sleep(1)
        running_image = self.ReadCurrentImage()
        print('running is {}, after'.format(running_image))

    def activatex(self):
        flash = Flash(self._b)
        imc = IMC(self._b)
        # print(hex(self._b.mdio_read(0xb051)))
        running_image = self.ReadCurrentImage()
        print('running is {}, before'.format(running_image))

        k1b0_m, = struct.unpack('<Q', flash.mem_read(Flash.K1B0_ADDR, 4))
        flash.mem_erase(Flash.INACTIVE_LAST_1st_PAGE_ADDRESS)
        flash.mem_write(Flash.K1B1_ADDR, struct.pack('<Q', k1b0_m + 1))
        flash.mem_write(Flash.K2B1_ADDR, struct.pack('<Q', 0))
        flash.mem_write(Flash.B0_KERNEL_DLD_TIMEOUT_ADDR, struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))
        # flash.mem_write(Flash.K1B1_ADDR, struct.pack('<Q', k1b0_m + 1) + K2B0_COMMIT + b'\xff' * 8+ MAIN_KERNEL_TIMEOUT)
        flash.mem_erase(Flash.INACTIVE_LAST_2nd_PAGE_ADDRESS)
        flash.mem_write(Flash.INACTIVE_COMMIT_FLAG_ADDR, struct.pack('<Q', Flash.COMMITED_VALUE))
        flash.mem_write(Flash.INACTIVE_VALID_FLAG_ADDR, struct.pack('<Q', Flash.STA_VALID_VALUE))

        k1b0_s, = struct.unpack('<Q', imc.mem_read(Flash.K1B0_ADDR, 4))
        imc.mem_erase(Flash.INACTIVE_LAST_1st_PAGE_ADDRESS)
        imc.mem_write(Flash.K1B1_ADDR, struct.pack('<Q', k1b0_s + 1))
        imc.mem_write(Flash.K2B1_ADDR, struct.pack('<Q', 0))
        imc.mem_write(Flash.B0_KERNEL_DLD_TIMEOUT_ADDR, struct.pack('<Q', Flash.KERNEL_DLD_TIMEOUT))
        # imc.mem_write(Flash.K1B1_ADDR, struct.pack('<I', k1b0_s + 1) + b'\x00' * 4 + K2B0_COMMIT + b'\xff' * 8+ MAIN_KERNEL_TIMEOUT)
        imc.mem_erase(Flash.INACTIVE_LAST_2nd_PAGE_ADDRESS)
        imc.mem_write(Flash.INACTIVE_COMMIT_FLAG_ADDR, struct.pack('<Q', Flash.COMMITED_VALUE))
        imc.mem_write(Flash.INACTIVE_VALID_FLAG_ADDR, struct.pack('<Q', Flash.STA_VALID_VALUE))
        # print("Force to activate OK, Please restart module!")
        self.image_ustate = 'SB3' if running_image == 'A' else 'SA3'
        flash.mem_reset()
        print("Force to activate OK")

    @property
    def image_ustate(self):
        image_state, = struct.unpack('<I', self._flash.mem_read(Flash.USTATE_ADDR, 2))
        return self.USTATE_LIST[int(image_state)]

    @image_ustate.setter
    def image_ustate(self,val):
        if val in self.USTATE_LIST:
            ustate_idx = self.USTATE_LIST.index(val)
            flash = Flash(self._b)
            flash.write_flash_page_item(Flash.ACTIVE_LAST_3rd_PAGE_ADDRESS, Flash.PAGE_L3rd_ID_IMAGE_USTATE, ustate_idx,
                                   Flash.PAGE_L3rd_ID_ID_MAX)
            flash.write_flash_page_item(Flash.INACTIVE_LAST_3rd_PAGE_ADDRESS, Flash.PAGE_L3rd_ID_IMAGE_USTATE, ustate_idx,
                                        Flash.PAGE_L3rd_ID_ID_MAX)
