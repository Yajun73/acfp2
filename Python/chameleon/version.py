from .broker import Broker


class Version:
    def __init__(self, broker):
        self._b = broker
        self._valid = False
        # self.refresh()

    def refresh(self):
        # print('refresh')
        while not self._b.ddb_idle():
            pass
        #self._b.mdio_write(0x9c00, 0x0f01)
        self._b.mdio_write_nowait(0x9c00, 0x0f01)
        while True:
            val = self._b.mdio_read(0x9c00)
            if (val & 0xff00 == 0x0100):
                break
        if 6 == self._b.mdio_read(0x9c01):
            self._valid = True
            results = {}
            if (1 == self._b.mdio_read(0x9c02)):
                self._a_image = hex((self._b.mdio_read(0x9c04) << 16) | self._b.mdio_read(0x9c05))
            else:
                self._a_image = 'INVALID'
            if (1 == self._b.mdio_read(0x9c03)):
                self._b_image = hex((self._b.mdio_read(0x9c06) << 16) | self._b.mdio_read(0x9c07))
            else:
                self._b_image = 'INVALID'
        else:
            self._valid = False

    def __str__(self):
        self.refresh()
        if self._valid:
            results = {}
            results['A_image'] = self._a_image
            results['B_image'] = self._b_image
            return results.__str__()
        else:
            return 'ACCESS ERROR'

    def info(self):
        self.refresh()
        if self._valid:
            results = {}
            running_is_B = self._b.mdio_read(0xB051) >> 12 & 1
            if running_is_B:
                results['image_B'] = {'ver': self._a_image, 'active': True}
                results['image_A'] = {'ver': self._b_image, 'active': False}
            else:
                results['image_A'] = {'ver': self._a_image, 'active': True}
                results['image_B'] = {'ver': self._b_image, 'active': False}
            return results
        else:
            return 'ACCESS ERROR'

    @property
    def val(self):
        if not self._valid:
            self.refresh()
        if self._valid:
            if self._a_image == 'INVALID':
                a_image = 0x0
            else:
                a_image = int(self._a_image, 16)

            if self._b_image == 'INVALID':
                b_image = 0x0
            else:
                b_image = int(self._b_image, 16)

            return {'A_image': a_image, 'B_image': b_image,'active':a_image,'inactive':b_image}
        else:
            return 'ACCESS ERROR'

    @property
    def valid(self):
        return self._valid