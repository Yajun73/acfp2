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
        # self._b.mdio_write(0x9c00, 0x0f01)
        self._b.mdio_write_nowait(0x9c00, 0x0f01)
        while True:
            val = self._b.mdio_read(0x9c00)
            if (val & 0xff00 == 0x0100):
                break
        if 6 == self._b.mdio_read(0x9c01):
            self._valid = True
            results = {}
            if (1 == self._b.mdio_read(0x9c02)):
                self._active_image = hex((self._b.mdio_read(0x9c04) << 16) | self._b.mdio_read(0x9c05))
            else:
                self._active_image = 'INVALID'
            if (1 == self._b.mdio_read(0x9c03)):
                self._inactive_image = hex((self._b.mdio_read(0x9c06) << 16) | self._b.mdio_read(0x9c07))
            else:
                self._inactive_image = 'INVALID'
        else:
            self._valid = False

    def __str__(self):
        self.refresh()
        if self._valid:
            results = {}
            results['Active_image'] = self._active_image
            results['Inactive_image'] = self._inactive_image
            return results.__str__()
        else:
            return 'ACCESS ERROR'

    def get_release_str(self, release):
        if 0 == release:
            return 'INVALID'
        customer = (release >> 28) & 0xf
        major = (release >> 24) & 0xf
        minor = (release >> 16) & 0xff
        build = (release >> 8) & 0xff
        little = (release >> 0) & 0xff
        release_str = "{}.{}.{}.{}.{}".format(customer, major, minor, build, little)
        return release_str

    def info(self):
        self.refresh()
        image_a = self.val['A_image']
        image_b = self.val['B_image']
        if self._valid:
            results = {}
            running_is_B = self._b.mdio_read(0xB051) >> 12 & 1
            if running_is_B:
                results['image_B'] = {'ver': self._active_image, 'release': self.get_release_str(image_b),
                                      'active': True}
                results['image_A'] = {'ver': self._inactive_image, 'release': self.get_release_str(image_a),
                                      'active': False}
            else:
                results['image_A'] = {'ver': self._active_image, 'release': self.get_release_str(image_a),
                                      'active': True}
                results['image_B'] = {'ver': self._inactive_image, 'release': self.get_release_str(image_b),
                                      'active': False}
            return results
        else:
            return 'ACCESS ERROR'

    @property
    def val(self):
        if not self._valid:
            self.refresh()
        if self._valid:
            if self._active_image == 'INVALID':
                active_image = 0x0
            else:
                active_image = int(self._active_image, 16)

            if self._inactive_image == 'INVALID':
                inactive_image = 0x0
            else:
                inactive_image = int(self._inactive_image, 16)
            running_is_B = self._b.mdio_read(0xB051) >> 12 & 1
            if running_is_B:
                a_image = inactive_image
                b_image = active_image
            else:
                a_image = active_image
                b_image = inactive_image
            return {'A_image': a_image, 'B_image': b_image, 'active': active_image, 'inactive': inactive_image}
        else:
            return 'ACCESS ERROR'

    @property
    def valid(self):
        return self._valid
