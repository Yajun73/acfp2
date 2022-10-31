from .broker import Broker
from chameleon.canopus_enum import *
from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
import ctypes
import time


class OHA:

    def __init__(self, broker):
        self._b = broker

    def oha_is_ready(self):
        return (self._b.mdio_read(0x902e) >> 4) & 0b1

    def oha_action_status_idle(self, addr):
        return (self._b.mdio_read(addr) & 0b11) == 0

    def oha_action_status_success(self, addr):
        return (self._b.mdio_read(addr) & 0b11) == 1

    def oha_action_status_cip(self, addr):
        return (self._b.mdio_read(addr) & 0b11) == 2

    def oha_action_status_fail(self, addr):
        return (self._b.mdio_read(addr) & 0b11) == 3

    def cb_action_t1(self, addr, action, config_val):

        while 2 == self._b.mdio_read_bitx(addr, 1, 0):
            time.sleep(1)
        self._b.mdio_write(addr, (action << 2) | config_val)
        while 2 == self._b.mdio_read_bitx(addr, 1, 0):
            time.sleep(1)
        status = self._b.mdio_read_bitx(addr, 1, 0)

        if 0 == status:
            return "Idle"
        elif 1 == status:
            return "Success"
        elif 3 == status:
            return "Fail"
        else:
            return "Other fault,code = {}".format(status)

    def power(self, on=1): # 1:on, 0:off, just for test ,only OTN mode
        if 0x20 != self._b.mdio_read(0xb016):
            print("module not in Ready State")
            return
        add_drop_byte_select = []

        for i in range(1, 65):
            add_drop_byte_select.append(i)
        add_drop_byte_select[0] = 11
        add_drop_byte_select[1] = 12
        add_drop_byte_select[2] = 49
        add_drop_byte_select[3] = 50
        add_drop_byte_select[4] = 51
        add_drop_byte_select[5] = 52
        add_drop_byte_select[10] = 1
        add_drop_byte_select[11] = 2
        add_drop_byte_select[48] = 3
        add_drop_byte_select[49] = 4
        add_drop_byte_select[50] = 5
        add_drop_byte_select[51] = 6

        add_byte_mask = []
        for i in range(64):
            add_byte_mask.append(0)
        add_byte_mask[10] = 0xff
        add_byte_mask[11] = 0xff
        add_byte_mask[48] = 0xff
        add_byte_mask[49] = 0xff
        add_byte_mask[50] = 0xff
        add_byte_mask[51] = 0xff

        if on:
            print("power on")
            self.cb902E_LoadOhaFirmware(force=True)
            self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                           tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
            self.cb9037_SetOtnOhaConfig(channel=0, map_level=1, sgmii_channel=0, add_byte_select=add_drop_byte_select,
                                   add_byte_mask=add_byte_mask, add_mfas_align=0, drop_byte_select=add_drop_byte_select,
                                   drop_ohbu_length=16, port_enable=1)
        else:
            print("power off")
            self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=0, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                           tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
    #         self.cb9037_SetOtnOhaConfig(channel=0, map_level=1, sgmii_channel=0, add_byte_select=add_drop_byte_select,
    #                                add_byte_mask=add_byte_mask, add_mfas_align=0, drop_byte_select=add_drop_byte_select,
    #                                drop_ohbu_length=16, port_enable=0)
    #

    def restart(self):
        # Disable SGMII interface by calling “SetOhaGlobalConfig” API.
        self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=0, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                       tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
        # Restart OHA using “RestartOha” API.
        self._dsp = Canopus(self._b)
        self._ca = CanopusApi(self._dsp)
        self._ca.RestartOha()
        # Re-enable SGMII interface with “SetOhaGlobalConfig” API.
        self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                       tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
    def reboot_oha_interface(self):
        # a) Turn down SGMII traffic by setting “sgmii_rate” of SetOhaGlobalConfig API to “OFF”.
        self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=0, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                       tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
        # b)Power down FPGA
        # c) Power up FPGA but don’t configure/bring-up FPGA (PCS/MAC) and DSP OHA SGMII yet
        # d) Download OHA FW
        self.cb902E_LoadOhaFirmware(force=True)
        # e) Setup Canopus OHA configuration with “sgmii_rate” of SetOhaGlobalConfig API to HALF or FULL SPEED.
        self.cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=0, rx_discard_on_address_mismatch=0,
                                       tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
        # f) Configure/bring-up FPGA (PCS/MAC) and Canopus OHA SGMII

    def get_all_debug_registers(self):
        self._dsp = Canopus(self._b)
        self._ca = CanopusApi(self._dsp)
        reg_list = [0x87001068,0x8700106C,0x87001070,0x87001074,0x87001088,0x87000154,0x848024b0,0x850024b0,0x858024b0,0x860024b0]
        for reg in reg_list:
            print("{:#x} = {}".format(reg, self._ca.ReadRegister(reg)['value']))
            time.sleep(0.1)

    def cb902E_LoadOhaFirmware(self,force=False):
        if not force:
            is_fw_ready = self.oha_is_ready()
            if is_fw_ready:
                print("OHA firmware is already ready")
                return
        if "Success" == self.cb_action_t1(0x902E, 1, 0):
            is_fw_ready = self.oha_is_ready()
            if is_fw_ready:
                print("load oha firmware successfully")
                return
        print("failed to load OHA firmware")
        return

    # cb902E_SetOhaGlobalConfig(0,1,0,0,0xFFFFFFFFFFFFFFFF,0xFFFFFFFFFFFFFFFF)
    '''
cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=0, rx_discard_on_address_mismatch=0, tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=1, rx_discard_on_address_mismatch=0, tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
cb902E_SetOhaGlobalConfig(sgmii_channel=0, sgmii_rate=1, lpbk_mode=2, rx_discard_on_address_mismatch=0, tx_mac_src_address=0xFFFFFFFFFFFFFFFF, tx_mac_dst_address=0xFFFFFFFFFFFFFFFF)
    
    Oha_Loopback_Mode.OHA_LPBK_RXMAC_TO_TXMAC
    Oha_Loopback_Mode.OHA_LPBK_TXPCS_TO_RXPCS

    '''
    def cb902E_SetOhaGlobalConfig(self, sgmii_channel, sgmii_rate, lpbk_mode, rx_discard_on_address_mismatch,
                                   tx_mac_src_address, tx_mac_dst_address):
        is_fw_ready = self.oha_is_ready()
        if not is_fw_ready:
            print("OHA firmware not ready yet, exit")
            return
        self._b.mdio_write_uint64(0x902f, tx_mac_src_address, 1)
        self._b.mdio_write_uint64(0x9033, tx_mac_dst_address, 1)
        set_val = (rx_discard_on_address_mismatch << 10)|(sgmii_channel << 9) | (sgmii_rate << 7) | (lpbk_mode << 5)
        if 'Success' == self.cb_action_t1(0x902E, 2, set_val):
            print("SetOhaGlobalConfig successfully")
            return
        print("failed to SetOhaGlobalConfig")
        return

    # cb902E_GetOhaGlobalConfig(0), sgmii_channel = 0,1
    def cb902E_GetOhaGlobalConfig(self, sgmii_channel):
        is_fw_ready = self.oha_is_ready()
        if not is_fw_ready:
            print("OHA firmware not ready yet, exit")
            return
        status = self.cb_action_t1(0x902E, 3, sgmii_channel << 9)
        if status == "Success":
            print("GetOhaGlobalConfig successfully")
            ret = {}
            val_reg= self._b.mdio_read(0x902e)
            ret["sgmii_rate"] = (val_reg >> 7) & 0b11
            ret["lpbk_mode"] = (val_reg >> 5) & 0b11
            ret["rx_discard_on_address_mismatch"] = (val_reg >> 10) &0b1
            ret["tx_mac_src_address"] = self._b.mdio_read_uint64(0x902f, 1)
            ret["tx_mac_dst_address"] = self._b.mdio_read_uint64(0x9033, 1)
            return ret
        else:
            print("failed to GetOhaGlobalConfig")
            return status
    '''
channel = 0
map_level = 1
port_enable = 1
sgmii_channel = 0
add_mfas_align = 0
drop_ohbu_length = 16
add_byte_select = [12, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 13, 14, 15, 16,
                       17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
                       33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
                       49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64]
add_byte_mask = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0,
                     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
drop_byte_select = [12, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 13, 14, 15, 16,
                        17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
                        33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
                        49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64]

oha.cb9037_SetOtnOhaConfig(channel, map_level, 0, add_byte_select, add_byte_mask, add_mfas_align, drop_byte_select, drop_ohbu_length, port_enable)
def gen_list():
    add_drop_byte_select=[]
    
    for i in range(1,65):
        add_drop_byte_select.append(i)
    add_drop_byte_select[0] = 11
    add_drop_byte_select[1] = 12
    add_drop_byte_select[2] = 49
    add_drop_byte_select[3] = 50
    add_drop_byte_select[4] = 51
    add_drop_byte_select[5] = 52
    add_drop_byte_select[10] = 1
    add_drop_byte_select[11] = 2
    add_drop_byte_select[48] = 3
    add_drop_byte_select[49] = 4
    add_drop_byte_select[50] = 5
    add_drop_byte_select[51] = 6
    
    add_byte_mask=[]
    for i in range(64):
        add_byte_mask.append(0)
    add_byte_mask[10] = 0xff
    add_byte_mask[11] = 0xff
    add_byte_mask[48] = 0xff
    add_byte_mask[49] = 0xff
    add_byte_mask[50] = 0xff
    add_byte_mask[51] = 0xff
    
    return (add_drop_byte_select,add_byte_mask)
cb9037_SetOtnOhaConfig(channel=4, map_level=3, sgmii_channel=0, add_byte_select=add_drop_byte_select, add_byte_mask=add_byte_mask, add_mfas_align=0, drop_byte_select=add_drop_byte_select, drop_ohbu_length=16, port_enable=1)
    '''
    def cb9037_SetOtnOhaConfig(self, channel, map_level, sgmii_channel, add_byte_select, add_byte_mask, add_mfas_align, drop_byte_select, drop_ohbu_length, port_enable):
        is_fw_ready = self.oha_is_ready()
        if not is_fw_ready:
            print("OHA firmware is not ready yet, exit")
            return
        self._b.mdio_write_string(0xbc00, add_byte_select, Broker.LITTLE_ENDIAN)
        self._b.mdio_write_string(0xbc20, add_byte_mask, Broker.LITTLE_ENDIAN)
        self._b.mdio_write_string(0xbc40, drop_byte_select, Broker.LITTLE_ENDIAN)
        self._b.mdio_write(0x9038, drop_ohbu_length)
        set_val = (channel << 4) | (map_level << 7) | (sgmii_channel << 9) | (
                add_mfas_align << 10) | (port_enable << 11)
        if 'Success' == self.cb_action_t1(0x9037, 1, set_val):
            print("SetOtnOhaConfig successfully")
            return
        print("failed to SetOtnOhaConfig")
        return

    # cb9037_GetOtnOhaConfig(0, 1),
    def cb9037_GetOtnOhaConfig(self, channel, map_level):
        is_fw_ready = self.oha_is_ready()
        if not is_fw_ready:
            print("OHA firmware not ready yet, exit")
            return
        status = self.cb_action_t1(0x9037, 2, (channel << 4) | (map_level << 7))
        if status == "Success":
            print("GetOtnOhaConfig successfully")
            result = {}
            result["sgmii_channel"] = (self._b.mdio_read(0x9037) >> 9) & 0b1
            result["add_byte_select"] = self._b.mdio_read_string(0xbc00, 0x20, Broker.LITTLE_ENDIAN)
            result["add_byte_mask"] = self._b.mdio_read_string(0xbc20, 0x20, Broker.LITTLE_ENDIAN)
            result["add_mfas_align"] = (self._b.mdio_read(0x9037) >> 10) & 0b1
            result["drop_byte_select"] = self._b.mdio_read_string(0xbc40, 0x20, Broker.LITTLE_ENDIAN)
            result["drop_ohbu_length"] = (self._b.mdio_read(0x9038)) & 0xff
            result["port_enable"] = (self._b.mdio_read(0x9037) >> 11) & 0b1

            print(result)
        else:
            print("failed to GetOtnOhaConfig")
            return status

    def test_902e(self, action=0):
        if action == 1:  # load fw
            is_fw_ready = self.oha_is_ready()
            if is_fw_ready:
                print("OHA firmware is already ready, exit")
                return
            self._b.mdio_write_bitx(0x902e, 3, 2, action)
            time.sleep(2)
            while self.oha_action_status_cip(0x902e) or self.oha_action_status_idle(0x902e):
                time.sleep(1)
            if self.oha_action_status_success(0x902e):
                is_fw_ready = self.oha_is_ready()
                if is_fw_ready:
                    print("load oha firmware successfully")
                    return
            print("failed to load OHA firmware")
            return

        sgmii_channel = Oha_Sgmii_Channel.OHA_SGMII_CHANNEL_0
        sgmii_rate = Oha_Sgmii_Interface_Mode.OHA_SGMII_HALF_SPEED
        lpbk_mode = Oha_Loopback_Mode.OHA_LPBK_DISABLED
        rx_discard_on_address_mismatch = Oha_Frame_Discard_Mode.OHA_FRAME_ACCEPTED
        tx_mac_src_address = 0x00000000FEFEFEFE
        tx_mac_dst_address = 0x00000000FEFEFEFE
        if action == 2:  # set global config
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware not ready yet, exit")
                return

            set_val = (rx_discard_on_address_mismatch << 10) | (sgmii_channel << 9) | (sgmii_rate << 7) | (
                        lpbk_mode << 5) | (action << 2)
            self._b.mdio_write_uint64(0x902f, tx_mac_src_address, 1)
            self._b.mdio_write_uint64(0x9033, tx_mac_dst_address, 1)
            self._b.mdio_write(0x902e, set_val)
            # time.sleep(5)
            while self.oha_action_status_cip(0x902e) or self.oha_action_status_idle(0x902e):
                time.sleep(1)
            if self.oha_action_status_success(0x902e):
                print("SetOhaGlobalConfig successfully")
                # print(ca.GetOhaGlobalConfig(sgmii_channel))
            else:
                print("failed to SetOhaGlobalConfig")
            return
        if action == 3:  # get global config
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware not ready yet, exit")
                return

            set_val = (sgmii_channel << 9) | (action << 2)

            self._b.mdio_write(0x902e, set_val)
            # time.sleep(5)
            while self.oha_action_status_cip(0x902e) or self.oha_action_status_idle(0x902e):
                time.sleep(1)
            if self.oha_action_status_success(0x902e):
                print("GetOhaGlobalConfig successfully")
                result = {}
                result["sgmii_rate"] = (self._b.mdio_read(0x902e) >> 7) & 0b11
                result["lpbk_mode"] = (self._b.mdio_read(0x902e) >> 5) & 0b11
                result["rx_discard_on_address_mismatch"] = self._b.mdio_read_bit(0x902e, 10)
                result["tx_mac_src_address"] = self._b.mdio_read_uint64(0x902f, 1)
                result["tx_mac_dst_address"] = self._b.mdio_read_uint64(0x9033, 1)
                print(result)
            else:
                print("failed to GetOhaGlobalConfig")
            return
        print("invalid action code")

    def test_9037(self, action=0):
        channel = Framer_Channel.FRAMER_CH_A
        map_level = Oh_Map_Level.FRAMER_OH_SEL_MAP1
        port_enable = Enable.ENABLE
        sgmii_channel = Oha_Sgmii_Channel.OHA_SGMII_CHANNEL_0
        add_mfas_align = Enable.DISABLE
        drop_ohbu_length = 16

        add_byte_select = [12, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 13, 14, 15, 16,
                           17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
                           33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
                           49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64]
        add_byte_mask = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0,
                         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
        drop_byte_select = [12, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 13, 14, 15, 16,
                            17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
                            33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
                            49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64]
        if action == 1:  # SetOtnOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware is not ready yet, exit")
                return
            self._b.mdio_write_string(0xbc00, add_byte_select, Broker.LITTLE_ENDIAN)
            self._b.mdio_write_string(0xbc20, add_byte_mask, Broker.LITTLE_ENDIAN)
            self._b.mdio_write_string(0xbc40, drop_byte_select, Broker.LITTLE_ENDIAN)
            self._b.mdio_write(0x9038, drop_ohbu_length)
            set_val = (action << 2) | (channel << 4) | (map_level << 7) | (sgmii_channel << 9) | (
                        add_mfas_align << 10) | (port_enable << 11)
            self._b.mdio_write(0x9037, set_val)
            while self.oha_action_status_cip(0x9037) or self.oha_action_status_idle(0x9037):
                time.sleep(1)
            if self.oha_action_status_success(0x9037):
                print("SetOtnOhaConfig successfully")
                return
            print("failed to SetOtnOhaConfig")
            return

        if action == 2:  # GetOtnOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware not ready yet, exit")
                return

            set_val = (action << 2) | (channel << 4) | (map_level << 7)

            self._b.mdio_write(0x9037, set_val)
            while self.oha_action_status_cip(0x9037) or self.oha_action_status_idle(0x9037):
                time.sleep(1)
            if self.oha_action_status_success(0x9037):
                print("GetOtnOhaConfig successfully")
                result = {}
                result["sgmii_channel"] = (self._b.mdio_read(0x9037) >> 9) & 0b1
                result["add_byte_select"] = self._b.mdio_read_string(0xbc00, 0x20, Broker.LITTLE_ENDIAN)
                result["add_byte_mask"] = self._b.mdio_read_string(0xbc20, 0x20, Broker.LITTLE_ENDIAN)
                result["add_mfas_align"] = (self._b.mdio_read(0x9037) >> 10) & 0b1
                result["drop_byte_select"] = self._b.mdio_read_string(0xbc40, 0x20, Broker.LITTLE_ENDIAN)
                result["drop_ohbu_length"] = (self._b.mdio_read(0x9038)) & 0xff
                result["port_enable"] = (self._b.mdio_read(0x9037) >> 11) & 0b1

                print(result)
            else:
                print("failed to GetOtnOhaConfig")
            return
        print("invalid action code")

    def test_9039(self, action=0):
        channel = Framer_Channel.FRAMER_CH_A
        port_enable = Enable.ENABLE
        sgmii_channel = Oha_Sgmii_Channel.OHA_SGMII_CHANNEL_0
        drop_ohbu_length = 16
        add_pcs_mask = 10

        if action == 1:  # SetFlexeOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware is not ready yet, exit")
                return

            self._b.mdio_write(0x903A, drop_ohbu_length | (add_pcs_mask << 8))
            set_val = (action << 2) | (channel << 4) | (sgmii_channel << 7) | (port_enable << 8)
            self._b.mdio_write(0x9039, set_val)
            time.sleep(1)
            while self.oha_action_status_cip(0x9039) or self.oha_action_status_idle(0x9039):
                time.sleep(1)
            if self.oha_action_status_success(0x9039):
                print("SetFlexeOhaConfig successfully")
                return
            print("failed to SetFlexeOhaConfig")
            return

        if action == 2:  # GetFlexeOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware not ready yet, exit")
                return

            set_val = (action << 2) | (channel << 4)
            time.sleep(1)
            self._b.mdio_write(0x9039, set_val)
            while self.oha_action_status_cip(0x9039) or self.oha_action_status_idle(0x9039):
                time.sleep(1)
            if self.oha_action_status_success(0x9039):
                print("GetFlexeOhaConfig successfully")
                result = {}
                result["port_enable"] = (self._b.mdio_read(0x9039) >> 8) & 0b1
                result["sgmii_channel"] = (self._b.mdio_read(0x9039) >> 7) & 0b1
                result["drop_ohbu_length"] = (self._b.mdio_read(0x903A)) & 0xff
                result["add_pcs_mask"] = (self._b.mdio_read(0x903A) >> 8) & 0xff
                print(result)
            else:
                print("failed to GetOtnOhaConfig")
            return
        print("invalid action code")

    def test_903B(self, action=0):
        channel = Framer_Channel.FRAMER_CH_A
        sgmii_channel = Oha_Sgmii_Channel.OHA_SGMII_CHANNEL_0
        port_enable = Enable.ENABLE
        mfas_insertion_enable = Enable.DISABLE
        drop_ohbu_length = 40

        add_byte_select = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
            33, 34, 35, 36, 37, 38, 39, 40]
        add_byte_mask = [
            0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0]
        drop_byte_select = [
            1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
            33, 34, 35, 36, 37, 38, 39, 40]

        if action == 1:  # SetFlexoOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware is not ready yet, exit")
                return
            self._b.mdio_write_string(0xbc00, add_byte_select, Broker.LITTLE_ENDIAN)
            self._b.mdio_write_string(0xbc20, add_byte_mask, Broker.LITTLE_ENDIAN)
            self._b.mdio_write_string(0xbc40, drop_byte_select, Broker.LITTLE_ENDIAN)
            self._b.mdio_write(0x903C, drop_ohbu_length)
            set_val = (action << 2) | (channel << 4) | (sgmii_channel << 7) | (port_enable << 8) | (
                    mfas_insertion_enable << 9)
            self._b.mdio_write(0x903B, set_val)
            time.sleep(1)
            while self.oha_action_status_cip(0x903B) or self.oha_action_status_idle(0x903B):
                time.sleep(1)
            if self.oha_action_status_success(0x903B):
                print("SetFlexoOhaConfig successfully")
                return
            print("failed to SetFlexoOhaConfig")
            return

        if action == 2:  # GetFlexoOhaConfig
            is_fw_ready = self.oha_is_ready()
            if not is_fw_ready:
                print("OHA firmware not ready yet, exit")
                return

            set_val = (action << 2) | (channel << 4)

            self._b.mdio_write(0x903B, set_val)
            while self.oha_action_status_cip(0x903B) or self.oha_action_status_idle(0x903B):
                time.sleep(1)
            if self.oha_action_status_success(0x903B):
                print("GetFlexoOhaConfig successfully")
                result = {}
                result["sgmii_channel"] = (self._b.mdio_read(0x903B) >> 7) & 0b1
                result["add_byte_select"] = self._b.mdio_read_string(0xbc00, 0x20, Broker.LITTLE_ENDIAN)
                result["add_byte_mask"] = self._b.mdio_read_string(0xbc20, 0x20, Broker.LITTLE_ENDIAN)
                result["drop_byte_select"] = self._b.mdio_read_string(0xbc40, 0x20, Broker.LITTLE_ENDIAN)
                result["drop_ohbu_length"] = (self._b.mdio_read(0x903C)) & 0xff
                result["mfas_insertion_enable"] = (self._b.mdio_read(0x903B) >> 9) & 0b1
                result["port_enable"] = (self._b.mdio_read(0x903B) >> 8) & 0b1

                print(result)
            else:
                print("failed to GetFlexoOhaConfig")
            return
        print("invalid action code")