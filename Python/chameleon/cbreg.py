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

    otuclient_prbs_sync_egress_regs = [0x84801284, 0x85001284, 0x85801284, 0x86001284]
    otuclient_prbs_sync_ingress_regs = [0x84805058, 0x85005058, 0x85805058, 0x86005058]
    otuserver_prbs_sync_ingress_regs = [0x848030c4, 0x850030c4, 0x858030c4, 0x860030c4, 0x98000cc0]
    MAP_LIST_DSP = ["Host", "Map1", "Map2", "Line"]
    LAYER_LIST = ["TCM1", "TCM2", "TCM3", "TCM4", "TCM5", "TCM6", "PM", "SM", ]

    def __init__(self, broker):
        self._b = broker
        self._dsp = Canopus(self._b)
        self._ca = CanopusApi(self._dsp)

    def api_prbs_sync(self):
        if (self._b.mdio_read(0x900b) & 0xff) == 5:  # unsupport in ZR
            print("Unsupported in ZR Mode")
            return
        print("OtuClient PRBS SYNC EGRESS")
        for idx,reg in enumerate(self.otuclient_prbs_sync_egress_regs):
            print(self.FRAMER_LIST[idx], self._ca.ReadRegister(reg))
        print("OtuClient PRBS SYNC INGRESS")
        for idx,reg in enumerate(self.otuclient_prbs_sync_ingress_regs):
            print(self.FRAMER_LIST[idx], self._ca.ReadRegister(reg))
        print("val_90a6:{:#018b}".format(self._b.mdio_read(0x90a6)))
        print("OtuServer PRBS SYNC INGRESS")
        for idx,reg in enumerate(self.otuserver_prbs_sync_ingress_regs):
            print(self.FRAMER_LIST[idx], self._ca.ReadRegister(reg))
        print("val_90EA:{:#018b}".format(self._b.mdio_read(0x90EA)))


    def cb_action_t1(self, addr, action, config_val):
        '''
        :param action:
        :param config_val:
        :return:
        '''
        # while 2 == self._b.mdio_read_bitx(addr, 1, 0):
        #     time.sleep(1)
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

    def cb90A7_SetEncryptionConfig(self, channel, direction, mode, switch_mode, key_lifetime, consequent_actions_enable):

        framer_idx = channel
        direct_idx = direction - 1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        self._b.mdio_write_uint64(0x90A8, key_lifetime, 1)
        return self.cb_action_t1(0x90A7, 1, (channel << 4)|(direct_idx << 7)|(mode <<8)|(switch_mode <<11)|(consequent_actions_enable<<12))

    def cb90A7_GetEncryptionConfig(self, channel, direction):

        framer_idx = channel
        direct_idx = direction - 1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x90A7, 2, (channel << 4)|(direct_idx << 7))
        if status == "Success":
            ret = {}
            val_reg = self._b.mdio_read(0x90A7)
            ret["mode"] = (val_reg >> 8) & 0b111
            ret["switch_mode"] = (val_reg >> 11) & 0b1
            ret["consequent_actions_enable"] = (val_reg >> 12) & 0b1
            ret["key_lifetime"] = self._b.mdio_read_uint64(0x90A8, 1)
            return ret
        else:
            return status

    def cb90AC_SetEncryptionKeySwitch(self, channel, direction, key, iv_nonce, iv_to_switch):

        framer_idx = channel
        direct_idx = direction - 1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        self._b.mdio_write_string(0xbc00, key, Broker.LITTLE_ENDIAN)
        self._b.mdio_write_uint32(0x90AD, iv_nonce,1)
        self._b.mdio_write_uint64(0x90AF, iv_to_switch,1)
        return self.cb_action_t1(0x90AC, 1, (channel << 4)|(direct_idx << 7))

    def cb90AC_GetEncryptionKeySwitch(self, channel, direction):

        framer_idx = channel
        direct_idx = direction - 1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        status = self.cb_action_t1(0x90AC, 2, (channel << 4)|(direct_idx << 7))
        if status == "Success":
            ret = {}
            ret["iv_nonce"] = self._b.mdio_read_uint32(0x90AD, 1)
            ret["iv_to_switch"] = self._b.mdio_read_uint64(0x90AF, 1)
            return ret
        else:
            return status

    def cb90B3_GetEncryptorStatus(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x90B3, 1, (channel << 4))
        if status == "Success":
            ret = {}
            val_reg = self._b.mdio_read(0x90B3)
            ret["key_swap_alarm"] = (val_reg >> 7) & 0b1
            ret["key_lifetime_alarm"] = (val_reg >> 8) & 0b1
            buff_start_addr = 0x90B4
            ret["current_iv_count"] = self._b.mdio_read_uint64(buff_start_addr, 1)
            ret["key_swap_counter"] = self._b.mdio_read_uint64(buff_start_addr+4, 1)
            ret["key_lifetime_counter"] = self._b.mdio_read_uint64(buff_start_addr+8, 1)
            ret["good_frames_counter"] = self._b.mdio_read_uint64(buff_start_addr+12, 1)
            ret["total_frames_counter"] = self._b.mdio_read_uint64(buff_start_addr+16, 1)
            return ret
        else:
            return status

    def cb90B3_GetDecryptorStatus(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x90B3, 2, (channel << 4))
        if status == "Success":
            ret = {}
            val_reg = self._b.mdio_read(0x90B3)
            ret["key_swap_alarm"] = (val_reg >> 7) & 0b1
            ret["key_lifetime_alarm"] = (val_reg >> 8) & 0b1
            ret["sequence_failure_alarm"] = (val_reg >> 9) & 0b1
            ret["spi_failure_alarm"] = (val_reg >> 10) & 0b1
            ret["authentication_failure_alarm"] = (val_reg >> 11) & 0b1
            ret["replay_attack_alarm"] = (val_reg >> 12) & 0b1
            buff_start_addr = 0x90B4
            ret["current_iv_count"] = self._b.mdio_read_uint64(buff_start_addr, 1)
            ret["key_swap_counter"] = self._b.mdio_read_uint64(buff_start_addr+4, 1)
            ret["key_lifetime_counter"] = self._b.mdio_read_uint64(buff_start_addr+8, 1)
            ret["good_frames_counter"] = self._b.mdio_read_uint64(buff_start_addr+12, 1)
            ret["total_frames_counter"] = self._b.mdio_read_uint64(buff_start_addr+16, 1)
            ret["sequence_failure_counter"] = self._b.mdio_read_uint64(buff_start_addr+20, 1)
            ret["spi_failure_counter"] = self._b.mdio_read_uint64(buff_start_addr+24, 1)
            ret["authentication_failure_counter"] = self._b.mdio_read_uint64(buff_start_addr+28, 1)
            return ret
        else:
            return status

    def cb90B3_ClearEncryptionReplayAttackAlarm(self, channel):

        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x90B3, 3, (channel << 4))

    def cb90DB_SetHostDynamicReprovisioning(self, channel, signal_type):
        if channel > 3:
            print("invalid channel(0~3)")
            return
        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x90DB, 1, (channel << 4) | (signal_type << 8) )

    def cb90DB_GetTransceiverMode(self, channel):
        if channel > 3:
            print("invalid channel(0~3)")
            return
        framer_idx = channel
        print("{}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x90DB, 2, (channel << 4))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x90DB)
            ret["signal_type"] = (val_reg >> 8) & 0xf
            return ret
        else:
            return status

    def cb9045_SetOtnOhpSourceCsf(self, channel, map_level, csf_mode, csf_override_value, csf_override_enable):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}, Map = {}".format(self.FRAMER_LIST[framer_idx], self.MAP_LIST_DSP[map_level]))
        return self.cb_action_t1(0x9045, 1, (channel << 4) | (map_level << 7) | (csf_mode << 9)
                                 | (csf_override_value << 10)| (csf_override_enable << 11))

    def cb9045_GetOtnOhpSourceCsf(self, channel, map_level):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}, Map = {}".format(self.FRAMER_LIST[framer_idx], self.MAP_LIST_DSP[map_level]))
        status = self.cb_action_t1(0x9045, 2, (channel << 4)| (map_level << 7) )
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9045)
            ret["csf_mode"] = (val_reg >> 9) & 0b1
            ret["csf_override_value"] = (val_reg >> 10) & 0b1
            ret["csf_override_enable"] = (val_reg >> 11) & 0b1

            return ret
        else:
            return status

    def cb902C_SetOtnOhpSourceBdi(self, channel, map_level, layer_level, mode, override_enable, override_value):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}, Map = {}, Layer = {}".format(self.FRAMER_LIST[framer_idx], self.MAP_LIST_DSP[map_level], self.LAYER_LIST[layer_level]))
        self._b.mdio_write(0x902D, override_value)
        return self.cb_action_t1(0x902c, 1, (channel << 4) | (map_level << 7) | (layer_level << 9)
                                 | (mode << 12)| (override_enable << 13))

    def cb902C_GetOtnOhpSourceBdi(self, channel, map_level, layer_level):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}, Map = {}, Layer = {}".format(self.FRAMER_LIST[framer_idx], self.MAP_LIST_DSP[map_level], self.LAYER_LIST[layer_level]))
        status = self.cb_action_t1(0x902c, 2, (channel << 4) | (map_level << 7) | (layer_level << 9))
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x902c)
            ret["mode"] = (val_reg >> 12) & 0b1
            ret["override_enable"] = (val_reg >> 13) & 0b1
            ret["override_value"] = self._b.mdio_read(0x902d)

            return ret
        else:
            return status

    def cb9615_SetOtuServerTestPatternGeneratorConfig(self, channel, signal_type, enable):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x9615, 1, (channel << 5) | (enable << 8) | (signal_type << 9))

    def cb9615_GetOtuServerTestPatternGeneratorConfig(self, channel):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x9615, 2, (channel << 5) )
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9615)
            ret["signal_type"] = (val_reg >> 9) & 0x3f
            ret["enable"] = (val_reg >> 8) & 0b1

            return ret
        else:
            return status

    def cb9615_SetOtuServerTestPatternCheckerConfig(self, channel, signal_type, enable):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        return self.cb_action_t1(0x9615, 3, (channel << 5) | (enable << 8) | (signal_type << 9))

    def cb9615_GetOtuServerTestPatternCheckerConfig(self, channel):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x9615, 4, (channel << 5) )
        if status == "Success":
            ret ={}
            val_reg = self._b.mdio_read(0x9615)
            ret["signal_type"] = (val_reg >> 9) & 0x3f
            ret["enable"] = (val_reg >> 8) & 0b1

            return ret
        else:
            return status

    def cb90EB_SetOtnOhpSinkDdegThreshold(self, channel, map_level, layer_level, degraded_threshold, accum_good_seconds, accum_bad_seconds):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        self._b.mdio_write_uint32(0x90EC, degraded_threshold, 1)
        self._b.mdio_write(0x90EE, (accum_good_seconds<<8) | accum_bad_seconds)
        return self.cb_action_t1(0x90EB, 1, (channel << 4) | (map_level << 7) | (layer_level << 9))

    def cb90EB_GetOtnOhpSinkDdegThreshold(self, channel, map_level, layer_level):
        if channel > 4:
            print("invalid channel(0~4)")
            return
        framer_idx = channel
        print("Channel = {}".format(self.FRAMER_LIST[framer_idx]))
        status = self.cb_action_t1(0x90EB, 2, (channel << 4) | (map_level << 7) | (layer_level << 9) )
        if status == "Success":
            ret ={}
            ret["degraded_threshold"] = self._b.mdio_read_uint32(0x90ec, 1)
            val_reg = self._b.mdio_read(0x90EE)
            ret["accum_good_seconds"] = (val_reg >> 8) & 0xff
            ret["accum_bad_seconds"] = val_reg & 0xff
            return ret
        else:
            return status