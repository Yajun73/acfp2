from .broker import Broker
from .dpin import DPin
import ctypes
import time
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE
from .canopus import Canopus
from .canopus_api import CanopusApi

def odcc_exponent(reg_val):
    mantissa = (reg_val & 0x3ff) / 10
    exp_polarity = 1
    if reg_val >> 15 & 0b1:
        exp_polarity = -1
    exp = exp_polarity * ((reg_val >> 10) & 0x1f)
    print("{}e{}".format(mantissa, exp))
    return mantissa * (10 ** exp)


class CBREG:
    FRAMER_LIST = ["FramerA", "FramerB", "FramerC", "FramerD", "FramerX00GE"]
    DIRECTION_LIST = ["Ingress", "Egress"]
    DUAL_LIST = ["Host_Dual_0","Host_Dual_1","Host_Dual_2","Host_Dual_3"]

    prbs_sync_egress_regs = [0x84801284, 0x85001284, 0x85801284, 0x86001284]
    prbs_sync_ingress_regs = [0x84805058, 0x85005058, 0x85805058, 0x86005058]
    # MAP_LIST = ["Host", "Line", "Map1", "Map2", "Map3", "Map4"]
    # LAYER_LIST = ["TCM1", "TCM2", "TCM3", "TCM4", "TCM5", "TCM6", "PM", "SM", ]

    def __init__(self, broker):
        self._b = broker
        self._dsp = Canopus(self._b)
        self._ca = CanopusApi(self._dsp)

    def api_prbs_sync(self):
        if (self._b.mdio_read(0x900b) & 0xff) == 5:  # unsupport in ZR
            print("Unsupported in ZR Mode")
            return
        print("PRBS SYNC EGRESS")
        for reg in self.prbs_sync_egress_regs:
            print(self._ca.ReadRegister(reg))
        print("PRBS SYNC INGRESS")
        for reg in self.prbs_sync_ingress_regs:
            print(self._ca.ReadRegister(reg))
        print("val_90a6:{:#018b}".format(self._b.mdio_read(0x90a6)))


    def cb_action_t1(self, addr, action, config_val):
        '''
        :param action:
        :param config_val:
        :return:
        '''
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

    def cb9612_SetOtuClientTestPatternGeneratorConfig(self, channel, direction, signal_type, enable):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        return self.cb_action_t1(0x9612, 1, (channel << 5) | (direct_idx << 8) | (enable << 9) | (signal_type << 12))

    def cb9612_GetOtuClientTestPatternGeneratorConfig(self, channel, direction):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x9612, 2, (channel << 5) | (direct_idx << 8))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9612)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9612_SetOtuClientTestPatternCheckerConfig(self, channel, direction, signal_type, enable):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        return self.cb_action_t1(0x9612, 3, (channel << 5) | (direct_idx << 8) | (enable << 9) | (signal_type << 12))

    def cb9612_GetOtuClientTestPatternCheckerConfig(self, channel, direction):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x9612, 4, (channel << 5) | (direct_idx << 8))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9612)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9613_SetPcsTestPatternGeneratorConfig(self, channel, direction, signal_type, enable):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        return self.cb_action_t1(0x9613, 1, (channel << 5) | (direct_idx << 8) | (enable << 9) | (signal_type << 12))

    def cb9613_GetPcsTestPatternGeneratorConfig(self, channel, direction):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x9613, 2, (channel << 5) | (direct_idx << 8))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9613)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9613_SetPcsTestPatternCheckerConfig(self, channel, direction, signal_type, enable):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        return self.cb_action_t1(0x9613, 3, (channel << 5) | (direct_idx << 8) | (enable << 9) | (signal_type << 12))

    def cb9613_GetPcsTestPatternCheckerConfig(self, channel, direction):

        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x9613, 4, (channel << 5) | (direct_idx << 8))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9613)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9614_SetHostUnframedTestPatternGeneratorConfig(self, dual, signal_type, enable):

        print("{}".format(self.DUAL_LIST[dual]))
        return self.cb_action_t1(0x9614, 1, (dual << 5) | (enable << 9) | (signal_type << 12))

    def cb9614_GetHostUnframedTestPatternGeneratorConfig(self, dual):

        print("{}".format(self.DUAL_LIST[dual]))
        status = self.cb_action_t1(0x9614, 2, (dual << 5))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9614)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9614_SetHostUnframedTestPatternCheckerConfig(self, dual, signal_type, enable):

        print("{}".format(self.DUAL_LIST[dual]))
        return self.cb_action_t1(0x9614, 3, (dual << 5) | (enable << 9) | (signal_type << 12))

    def cb9614_GetHostUnframedTestPatternCheckerConfig(self, dual):

        print("{}".format(self.DUAL_LIST[dual]))
        status = self.cb_action_t1(0x9614, 4, (dual << 5))
        if status == "Success":
            ret = {}
            val_reg = self._b.mdio_read(0x9614)
            ret["signal_type"] = (val_reg >> 12) & 0b1111
            ret["enable"] = (val_reg >> 9) & 0b1
            return ret
        else:
            return status

    def cb9014_SetEthernetMaintenanceSignalConfig(self, channel, egress_signal_mode,inress_signal_mode):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x9014, 1, (inress_signal_mode << 5) | (egress_signal_mode << 6) | (channel << 9))

    def cb9014_GetEthernetMaintenanceSignalConfig(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x9014, 2, (channel << 9))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9014)
            ret["egress_maintenance_signal"] = (val_reg >> 5) & 0b1
            ret["ingress_maintenance_signal"] = (val_reg >> 6) & 0b1
            return ret
        else:
            return status

    def cb9014_SetOtnMaintenanceSignalConfig(self, channel, signal_mode):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x9014, 3, (signal_mode << 7) | (channel << 9))

    def cb9014_GetOtnMaintenanceSignalConfig(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x9014, 4, (channel << 9))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9014)
            ret["maintenance_signal"] = (val_reg >> 7) & 0b1
            return ret
        else:
            return status

    def cb9014_SetFlexOMaintenanceSignalConfig(self, channel, signal_mode):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x9014, 5, (signal_mode << 8) | (channel << 9))

    def cb9014_GetFlexOMaintenanceSignalConfig(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x9014, 6, (channel << 9))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9014)
            ret["maintenance_signal"] = (val_reg >> 8) & 0b1
            return ret
        else:
            return status