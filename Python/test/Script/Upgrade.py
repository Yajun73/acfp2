import sys
import time
from broker import Broker

DEFAULT_CRC32_INIT_VALUE = 0xffffffff
CRC32_POLYNOMIAL = 0xEDB88320


def CRC32(crc_accum, crcDataBuf, crcCount):
    crc_accum = (~crc_accum) & 0xffffffff
    i = 0
    while i < crcCount:
        crc_accum ^= (crcDataBuf[i] << 24)
        for j in range(8):
            if crc_accum & (1 << 31):
                crc_accum = (crc_accum << 1) ^ CRC32_POLYNOMIAL
            else:
                crc_accum = crc_accum << 1
        i += 1
    return (~crc_accum) & 0xffffffff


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

    def __init__(self, broker):
        self._b = broker

    def get_max_upgrade_data_block_size(self):
        return self._b.mdio_read(0xb04c) & 0x7fff  # 128 * uint16_t = 256 bytes

    def get_upgrade_command_status(self):
        status = self._b.mdio_read(0xB051) >> 14
        return status

    def get_upgrade_error_code(self):
        err_code = self._b.mdio_read(0xb051) & 0x7f
        return err_code

    def wait_upgrade_data_block_is_ready(self):
        epoch1 = time.time()
        while self._b.mdio_read(0xb04c) >> 15:  # Check Upgrade Data Block Ready
            if time.time() - epoch1 > 3600:  # timeout
                print('wait b04c.bit15, timeout...')
                sys.exit(0)

    def wait_command_complete(self, time_out=600):
        returnStatus = 'In_progress'
        timeStartTick = time.time()
        status = self.get_upgrade_command_status()
        while (1):
            if status == self.UPGRADE_COMMAND_STATUS_COMPLETED:
                returnStatus = 'Complete'
                break
            elif status == self.UPGRADE_COMMAND_STATUS_FAILED:
                returnStatus = 'Failed'
                break
            elif status == self.UPGRADE_COMMAND_STATUS_IDLE:
                returnStatus = 'Idle'
                break
            else:  # in progress
                if (time.time() - timeStartTick) > time_out:
                    returnStatus = status
                    print('wait_command_complete time out, status=', status)
                    break

            status = self.get_upgrade_command_status()
        print(returnStatus)
        return returnStatus

    def running_image_is_A(self):
        running = self._b.mdio_read(0xb051) & (1 << 12)
        return running == 0

    def ReadCurrentImage(self):
        if self.running_image_is_A():
            image = 'A'
        else:
            image = 'B'
        return image

    def start(self):
        print('download start..')
        self._b.mdio_write_bits(0xB04D, 0b1111 << 12, 1 << 12)
        if not self._b.mdio_write_wait_ready(10):
            print('start timeout!')
            return "Failed!"
        if self.wait_command_complete() == 'Complete':
            return "Success!"
        else:
            return "Failed!"

    def download(self, filepath):
        print("Download file ", filepath)
        if not filepath:
            return "No download file!"
            # raise ValueError("No download file!")

        arr = filepath.split('.')
        if arr[len(arr) - 1] != 'bin':
            return "Download file type error!"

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
                print("\rsendindex:{:#x}, blockSize:{:#x},({}/{})\t".format(sendindex, blockSize,
                                                                            (int)(sendindex / blockSize) + 1,
                                                                            len0 // blockSize), end='')
                data = bin0[sendindex:(sendindex + blockSize)]

                self.wait_upgrade_data_block_is_ready()

                sendlen = int(blockSize / 2)

                # one block write
                for i in range(0, sendlen):
                    # big order, MSA standard
                    self._b.mdio_write_nowait(0xbc01 + i, (data[2 * i] << 8) | data[2 * i + 1])

                stream = []
                stream = data
                crc32 = CRC32(DEFAULT_CRC32_INIT_VALUE, stream, len(stream))
                self._b.mdio_write_nowait(0xbc01 + sendlen, crc32 >> 16)  # big-endian
                self._b.mdio_write_nowait(0xbc01 + sendlen + 1, crc32 & 0xffff)  # big-endian
                print('crc: {:#x}\t'.format(crc32), end='')

                self._b.mdio_write_nowait(0xbc00, sendlen)  # length, little-endian

                self._b.mdio_write(0xb04c, self._b.mdio_read(0xb04c) | (1 << 15))  # trigger module to read

                self.wait_upgrade_data_block_is_ready()  # check one block download is completed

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

    def run(self):  # try run another image
        if self.running_image_is_A():
            return self.run_image('B')
        else:
            return self.run_image('A')

    def run_image(self, image):
        print('try run:', image)
        images = {'A': 3, 'B': 4}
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
