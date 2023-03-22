from .broker import Broker

class UART:
    def __init__(self, broker):
        self._b = broker

    # uart.tx([0x1, 0x02]) # char per register
    def tx(self, data): # max char len of data: 32
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        for i in range(len(data)):
            self._b.mdio_write(0x9c03 + i, data[i])
        self._b.mdio_write(0x9c01, len(data) + 1)
        self._b.mdio_write(0x9c00, 0x0e08)
        while self._b.ddb_cip():
            pass

    def rx(self, len): # char count
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, len)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0e08)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            val = self._b.mdio_read(0x9c02 + i)
            data.append(val)
            print(val)
        return data

    # dumpHex(uart.trx([0x81, 0x32, 0x00, 0x08], 4))
    # rsp = uart.trx([0x71, 0x99, 0xC3, 0xB2], 4)
    def trx(self, data, recv_len): # first send data and then recv recv_len data
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03) # cmd 
        self._b.mdio_write(0x9c03, recv_len)
        for i in range(len(data)):
            self._b.mdio_write(0x9c04 + i, data[i])
        self._b.mdio_write(0x9c01, len(data) + 2)
        self._b.mdio_write(0x9c00, 0x0e08)
        while self._b.ddb_cip():
            pass

        data = bytearray()
        bytes_len = self._b.mdio_read(0x9c01)
        for i in range(bytes_len):
            data.append(self._b.mdio_read(0x9c02 + i))
        return data