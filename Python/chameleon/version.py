from .broker import Broker


class Version:
    def __init__(self, broker):
        self._b = broker
        self._valid = False
        # self.refresh()

    def refresh(self): #via ddb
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
        if 0 == release or 0xffffffff == release:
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

    def refresh_via_regs(self):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        self._a_fw_image = (self._b.mdio_read(0xd804) << 16) | self._b.mdio_read(0xd805)
        self._b_fw_image = (self._b.mdio_read(0xd806) << 16) | self._b.mdio_read(0xd807)
        running_is_B = (self._b.mdio_read(0xB051) >> 12 & 1) == 1
        if running_is_B:
            self._active_fw_image = self._b_fw_image
            self._inactive_fw_image = self._a_fw_image
        else:
            self._active_fw_image = self._a_fw_image
            self._inactive_fw_image = self._b_fw_image

        self._a_dsp_image = (self._b.mdio_read(0x9027) << 16) | self._b.mdio_read(0x9028)
        self._b_dsp_image = (self._b.mdio_read(0x9029) << 16) | self._b.mdio_read(0x902A)
        dsp_running_is_B = (self._b.mdio_read(0x902b) & 1) == 1
        if dsp_running_is_B:
            self._active_dsp_image = self._b_dsp_image
            self._inactive_dsp_image = self._a_dsp_image
        else:
            self._active_dsp_image = self._a_dsp_image
            self._inactive_dsp_image = self._b_dsp_image

    def active_fw_version(self):
        self.refresh_via_regs()
        return self._active_fw_image

    def get_dsp_release_str(self, release):
        if 0 == release or 0xffffffff == release:
            return 'INVALID'
        major = (release >> 24) & 0xff
        minor = (release >> 16) & 0xff
        build = (release >> 8) & 0xff
        little = (release >> 0) & 0xff
        release_str = "{}.{}.{}.{}".format(major, minor, build, little)
        return release_str

    def all_info(self):
        self.refresh_via_regs()
        results = {}
        running_is_B = (self._b.mdio_read(0xB051) >> 12 & 1) == 1
        results['FW_image_A_main'] = {'ver': self._a_fw_image if self._a_fw_image!=0xffffffff else "INVALID",
                    'ver_hex':"{:#010x}".format(self._a_fw_image) if self._a_fw_image!=0xffffffff else "INVALID",
                    'release': self.get_release_str(self._a_fw_image),
                    'active': not running_is_B}
        results['FW_image_B_main'] = {'ver': self._b_fw_image if self._b_fw_image!=0xffffffff else "INVALID",
                    'ver_hex': "{:#010x}".format(self._b_fw_image) if self._b_fw_image != 0xffffffff else "INVALID",
                    'release': self.get_release_str(self._b_fw_image),
                    'active': running_is_B}

        from .imc import IMC
        self._imc = IMC(self._b)
        results_slave = self._imc.ver_info()
        results['FW_image_A_slave'] = results_slave['image_A']
        results['FW_image_B_slave'] = results_slave['image_B']
        dsp_running_is_B = (self._b.mdio_read(0x902b) & 1) == 1
        dsp_a_is_encrypt = (self._b.mdio_read(0xd817) & 1) == 1
        dsp_b_is_encrypt = (self._b.mdio_read(0xd817) >>8) == 1
        results['DSP_image_A'] = {'ver': self._a_dsp_image if self._a_dsp_image!=0xffffffff else "INVALID",
                 'ver_hex': "{:#010x}".format(self._a_dsp_image) if self._a_dsp_image != 0xffffffff else "INVALID",
                 'release': self.get_dsp_release_str(self._a_dsp_image),
                 'encrypt':dsp_a_is_encrypt,
                 'active': not dsp_running_is_B}
        results['DSP_image_B'] = {'ver': self._b_dsp_image if self._b_dsp_image!=0xffffffff else "INVALID",
                 'ver_hex': "{:#010x}".format(self._b_dsp_image) if self._b_dsp_image != 0xffffffff else "INVALID",
                 'release': self.get_dsp_release_str(self._b_dsp_image),
                 'encrypt': dsp_b_is_encrypt,
                 'active': dsp_running_is_B}
        HW_VER_STR = ['Alpha','Beta001', 'Beta002', 'Beta003']
        DSP_ENCRYPT_STR=['No Encrypt', 'Encrypt']
        hw_ver_id = self._b.mdio_read(0xd811)
        hw_dsp_encryption_type = self._b.mdio_read(0xd815)
        hw_ver_info = HW_VER_STR[hw_ver_id] if hw_ver_id < len(HW_VER_STR) else "unkown"
        dsp_encrpt_type_info = DSP_ENCRYPT_STR[hw_dsp_encryption_type] if hw_dsp_encryption_type < len(DSP_ENCRYPT_STR) else "unkown"
        results['HW_info'] = {  'HW_VER':hw_ver_info,
                                'HW_VER_ID':hw_ver_id,
                                'DSP':dsp_encrpt_type_info,
                                "DSP_ENCRYPT_TYPE": hw_dsp_encryption_type }
        for key in results.keys():
            print(key, results[key])
        return results
