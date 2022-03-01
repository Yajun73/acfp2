from .broker import Broker


def Linear_5s_11s(val):
    y = val & 0x7ff
    if y > 0x3ff:
        y = y - 0x800
    n = (val >> 11) & 0x1f
    if n > 0xf:
        n = n - 0x20
    print("{}exp({})".format(y, n))
    return y * (2 ** n)


# def Linear_5s_11s2(val):
#     y = val & 0x7ff
#     if y & (1<<10):
#         y = 0x400 - (y & 0x3ff)
#         y = (-1)*y
#
#     n = (val >> 11) & 0x1f
#     if n & (1<<4):
#         n = 0x10 - (n & 0xf)
#         n = (-1)*n
#     print("{}exp({})".format(y,n))
#     return y * (2 ** n)

class LTC:
    def __init__(self, broker):
        self._b = broker

    def read_byte(self, regAddr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

        return self._b.mdio_read(0x9c02)

    def read_word(self, regAddr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

        return self._b.mdio_read(0x9c02)

    def write_byte(self, regAddr, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0b)

    def write_word(self, regAddr, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c03, regAddr)
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0b)
        
    def vout_set(self, val):
        val_set = int((val / 1.0) * 4096)
        self.write_word(0x21, val_set)        

    def initialize(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

    def reset_pcal(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

    def reset_ad5272(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x07)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

    def reset_ltc3884(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

    def read_pcal_pin(self, pin_id):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c03, pin_id)
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def set_pcal_pin(self, pin_id,state):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c04, state)
        self._b.mdio_write(0x9c03, pin_id)
        self._b.mdio_write(0x9c02, 0x0a)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass


    def reset_mdio(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0b)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0b)
        while self._b.ddb_cip():
            pass

    def temperature2(self):
        raw = self.read_word(0x8e)
        return Linear_5s_11s(raw)

