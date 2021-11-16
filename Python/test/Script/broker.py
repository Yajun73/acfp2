import serial
import time
import sys



class Broker(serial.Serial):
    LITTLE_ENDIAN = 0
    BIG_ENDIAN = 1

    # TOBE overwritten
    def __init__(self):
        super(Broker, self).__init__()
        self.baudrate = 115200
        self.port = 'COM3'

    # TOBE overwritten, return 16-bits value of register
    def mdio_read(self, addr):
        self.open()
        tx = ("*MDIO -g %s\r\n" % hex(addr)).encode()
        self.write(tx)
        self.readline()
        rx = self.readline()
        self.close()
        return int(str(rx).split('>')[1].split('\\')[0], 16)

    # TOBE overwritten
    def mdio_write_nowait(self, addr, val):
        self.open()
        tx = ("*MDIO -s %s %s\r\n" % (hex(addr), hex(val))).encode()
        self.write(tx)
        self.readline()
        self.readline()
        self.close()

    def mdio_write_is_ready(self):
        return (self.mdio_read(0xb050) & (1 << 15)) != 0

    def mdio_write(self, addr, val, timeout=120):
        epoch = time.time()
        epoch1 = time.time()
        while not self.mdio_write_is_ready():
            if time.time() - epoch > 3:
                print('mdio_write({}, {}), waiting...'.format(hex(addr), hex(val)))
                epoch = time.time()
            if time.time() - epoch1 > timeout:
                print('mdio_write({}, {}), timeout...'.format(hex(addr), hex(val)))
                sys.exit(0)
            pass
        self.mdio_write_nowait(addr, val)

    def mdio_write_bits(self, addr, bits, val):
        self.mdio_write(addr, ((self.mdio_read(addr) & ~bits) | val))

    def mdio_write_wait_ready(self, timeout):
        epoch = time.time()
        while not self.mdio_write_is_ready():
            time.sleep(1)
            print('mdio_write_wait_ready...')
            if time.time() - epoch > timeout:
                print('timeout=', timeout)
                return False
        return True

    def mdio_read_uint64(self, start_addr, endian, step=1):
        if endian == self.LITTLE_ENDIAN:
            return self.mdio_read(start_addr + step * 3) << 48 | self.mdio_read(
                start_addr + step * 2) << 32 | self.mdio_read(start_addr + step * 1) << 16 | self.mdio_read(start_addr)
        else:
            return self.mdio_read(start_addr) << 48 | self.mdio_read(start_addr + step * 1) << 32 | self.mdio_read(
                start_addr + step * 2) << 16 | self.mdio_read(start_addr + step * 3)