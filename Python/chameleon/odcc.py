from .broker import Broker
from .dpin import DPin
import ctypes
import time
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE


def odcc_exponent(reg_val):
    mantissa = (reg_val & 0x3ff) / 10
    exp_polarity = 1
    if reg_val >> 15 & 0b1:
        exp_polarity = -1
    exp = exp_polarity * ((reg_val >> 10) & 0x1f)
    print("{}e{}".format(mantissa, exp))
    return mantissa * (10 ** exp)


class ODCC:
    FRAMER_LIST = ["FramerA", "FramerB", "FramerC", "FramerD", "FramerX00GE"]
    DIRECTION_LIST = ["Ingress", "Egress"]
    MAP_LIST = ["Host", "Line", "Map1", "Map2", "Map3", "Map4"]
    LAYER_LIST = ["TCM1", "TCM2", "TCM3", "TCM4", "TCM5", "TCM6", "PM", "SM", ]
    TP_SIGNALTYPE_LIST = ["PRBS_7","PRBS_9","PRBS_11","PRBS_13","PRBS_15","PRBS_20","PRBS_23","PRBS_29","PRBS_31","NULL","AIS","LCK","OCI"]

    def __init__(self, broker):
        self._b = broker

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

    def get_txrx_eth_stats(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f00)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 68 * 5 * 2:
            for direct_idx in range(2):
                for framer_idx in range(5):
                    stats_dict["ether_stats_undersize_pkts"] = self._b.mdio_read_uint64(
                        0xAC02 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_64_octets"] = self._b.mdio_read_uint64(
                        0xAC06 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_65_to_127_octets"] = self._b.mdio_read_uint64(
                        0xAC0A + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_128_to_255_octets"] = self._b.mdio_read_uint64(
                        0xAC0E + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_256_to_511_octets"] = self._b.mdio_read_uint64(
                        0xAC12 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_512_to_1023_octets"] = self._b.mdio_read_uint64(
                        0xAC16 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_1024_to_1518_octets"] = self._b.mdio_read_uint64(
                        0xAC1A + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts_1519_to_max_octets"] = self._b.mdio_read_uint64(
                        0xAC1E + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_oversize_pkts"] = self._b.mdio_read_uint64(
                        0xAC22 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_pkts"] = self._b.mdio_read_uint64(
                        0xAC26 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_octets"] = self._b.mdio_read_uint64(
                        0xAC2A + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_broadcast_pkts"] = self._b.mdio_read_uint64(
                        0xAC2E + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_multicast_pkts"] = self._b.mdio_read_uint64(
                        0xAC32 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_jabbers"] = self._b.mdio_read_uint64(
                        0xAC36 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_fragments"] = self._b.mdio_read_uint64(
                        0xAC3A + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_crcalignerrors"] = self._b.mdio_read_uint64(
                        0xAC3E + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    stats_dict["ether_stats_packet_trap"] = self._b.mdio_read_uint64(
                        0xAC42 + (1 - direct_idx) * 68 * 5 + framer_idx * 68, 1)
                    key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
                    print("{}:{}".format(key, stats_dict))
                    ret[key] = stats_dict
        # return ret

    def get_pcs_bip_reporting(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f01)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 90:
            for direct_idx in range(2):
                for framer_idx in range(5):
                    stats_dict["accum_bip8_ber"] = self._b.mdio_read_odcc_exponent(
                        0xAC02 + direct_idx * 9 * 5 + framer_idx * 9)
                    stats_dict["accum_bip8_error_count"] = self._b.mdio_read_uint64(
                        0xAC03 + direct_idx * 9 * 5 + framer_idx * 9, 1)
                    stats_dict["accum_bip8_count"] = self._b.mdio_read_uint64(
                        0xAC07 + direct_idx * 9 * 5 + framer_idx * 9, 1)

                    key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
                    print("{}:{}".format(key, stats_dict))
                    ret[key] = stats_dict
        # return ret

    def get_host_pre_post_fec(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f02)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 90:
            for framer_idx in range(5):
                stats_dict["post_ber"] = self._b.mdio_read_odcc_exponent(0xAC02 + framer_idx * 9)
                stats_dict["accum_uncorrected_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC03 + framer_idx * 9, 1)
                stats_dict["accum_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC07 + framer_idx * 9, 1)
                stats_dict["pre_ber"] = self._b.mdio_read_odcc_exponent(0xAC2F + framer_idx * 9)
                stats_dict["accum_uncorrected_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC30 + framer_idx * 9, 1)
                stats_dict["accum_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC34 + framer_idx * 9, 1)
                key = "{}".format(self.FRAMER_LIST[framer_idx])
                print("{}:{}".format(key, stats_dict))
                ret[key] = stats_dict
        # return ret

    def get_overhead_pm_cnt(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f03)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 180:
            for map_idx in range(2):  # 0: host - map 1: line - map
                for layer_idx in range(2):  # 0: PM(6), 1: SM(7)
                    for framer_idx in range(5):
                        stats_dict["near_ebc_count"] = self._b.mdio_read_uint64(
                            0xAC02 + framer_idx * 9 + layer_idx * 9 * 5 + map_idx * 9 * 5 * 2, 1)
                        stats_dict["far_ebc_count"] = self._b.mdio_read_uint64(
                            0xAC06 + framer_idx * 9 + layer_idx * 9 * 5 + map_idx * 9 * 5 * 2, 1)
                        stats_dict["near_ds"] = (self._b.mdio_read(
                            0xAC0A + framer_idx * 9 + layer_idx * 9 * 5 + map_idx * 9 * 5 * 2) >> 8) & 0xff
                        stats_dict["far_ds"] = (self._b.mdio_read(
                            0xAC0A + framer_idx * 9 + layer_idx * 9 * 5 + map_idx * 9 * 5 * 2) >> 0) & 0xff
                        key = "{}_{}_{}".format(self.FRAMER_LIST[framer_idx], self.LAYER_LIST[layer_idx + 6],
                                                self.MAP_LIST[map_idx])
                        print("{}:{}".format(key, stats_dict))
                        ret[key] = stats_dict
            # return ret

    def lldp_SetEthernetPacketTrapConfig(self,channel, direction, mac_source_address, mac_source_address_mask, mac_destination_address, mac_destination_address_mask, mac_ethertype, mac_ethertype_mask):
        '''
        :param channel: 0:A, 1:B, 2:C ,3:D
        :param direction: 1:Ingress  2:Egress
        :param mac_source_address: 48bits address(6bytes)
        :param mac_destination_address: 48bits address(6bytes)
        :param mac_ethertype: 16bits(2bytes)
        :return:
        '''
        self._b.mdio_write_uint48(0xAC04,mac_source_address, Broker.BIG_ENDIAN)
        self._b.mdio_write_uint48(0xAC07, mac_destination_address, Broker.BIG_ENDIAN)
        self._b.mdio_write(0xAC0A, mac_ethertype)
        self._b.mdio_write_uint48(0x90D4, mac_source_address_mask, Broker.BIG_ENDIAN)
        self._b.mdio_write_uint48(0x90D7, mac_destination_address_mask, Broker.BIG_ENDIAN)
        self._b.mdio_write(0x90DA, mac_ethertype_mask)
        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        self._b.mdio_write(0x9445, (channel<<12)|(direction<<8)|(1<<4)) # action:set(1)
        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        status = self._b.mdio_read_bitx(0x9445,3,0)
        if 1 == status:
            return "Success"
        elif 0xf == status:
            return "Fail"
        else:
            return "Other fault,code = {}".format(status)

    def lldp_GetEthernetPacketTrapConfig(self, channel, direction):
        '''
        :param channel: 0:A, 1:B, 2:C ,3:D
        :param direction: 1:Ingress  2:Egress
        :return:
        '''

        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        self._b.mdio_write(0x9445, (channel << 12) | (direction << 8) | (2 << 4))  # action:Get(2)
        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        status = self._b.mdio_read_bitx(0x9445, 3, 0)
        if 1 == status:
            result = {}
            result["channel"] = self.FRAMER_LIST[channel]
            result["direction"] = self.DIRECTION_LIST[direction-1]
            result["mac_source_address"] = self._b.mdio_read_uint48(0xAC04, Broker.BIG_ENDIAN)
            result["mac_source_address_mask"] = self._b.mdio_read_uint48(0x90D4, Broker.BIG_ENDIAN)
            result["mac_destination_address"] = self._b.mdio_read_uint48(0xAC07, Broker.BIG_ENDIAN)
            result["mac_destination_address_mask"] = self._b.mdio_read_uint48(0x90D7, Broker.BIG_ENDIAN)
            result["mac_ethertype"] = self._b.mdio_read(0xAC0A)
            result["mac_ethertype_mask"] = self._b.mdio_read(0x90DA)
            print("Success")
            return result
        elif 0xf == status:
            return "Fail"
        else:
            return "Other fault,code = {}".format(status)

    def lldp_get_frame_9445(self, channel,direction):
        '''
        :param channel: 0:A, 1:B, 2:C ,3:D
        :param direction: 1:Ingress  2:Egress
        :return:
        '''
        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        self._b.mdio_write(0x9445, (channel << 12) | (direction << 8) | (3 << 4))  # action:Read(3)
        while 2 == self._b.mdio_read_bitx(0x9445, 3, 0):
            time.sleep(1)
        status = self._b.mdio_read_bitx(0x9445, 3, 0)
        if 1 == status:
            print("No packet")
            return "Success"
        if 3 == status:
            print("Packet captured")
            ret = {}
            stats_dict = {}
            data_len = self._b.mdio_read(0xac01) - 9
            frame_size = self._b.mdio_read(0xAC02)
            stats_dict["frame_size"] = frame_size
            stats_dict["remaining_bytes"] = self._b.mdio_read(0xAC03)
            stats_dict["mac_source_address"] = self._b.mdio_read_uint48(0xAC04, 1)
            stats_dict["mac_destination_address"] = self._b.mdio_read_uint48(0xAC07, 1)
            stats_dict["mac_ethertype"] = self._b.mdio_read(0xAC0A)
            data = []
            for i in range(data_len):  # Little Endian
                reg_val = self._b.mdio_read(0xAC0B + i)
                data.append(reg_val & 0xff)
                data.append((reg_val >> 8) & 0xff)
            stats_dict["data"] = data
            data_info = {}
            if frame_size > 0:
                preamble = 0
                sfd = 0
                da = 0
                sa = 0
                eth_type = 0
                payload = 0
                fcs = 0
                for i in range(7):
                    preamble += hex(int(data[i]))[2:].zfill(2)
                sfd = hex(int(data[7]))[2:].zfill(2)
                for i in range(6):
                    da += hex(int(data[i+8]))[2:].zfill(2)
                for i in range(6):
                    sa += hex(int(data[i+14]))[2:].zfill(2)
                for i in range(2):
                    eth_type += hex(int(data[i+20]))[2:].zfill(2)
                for i in range(frame_size - 26):
                    payload += hex(int(data[i+22]))[2:].zfill(2)
                for i in range(4):
                    fcs += hex(int(data[i + frame_size -4]))[2:].zfill(2)
                data_info["Preamble"] = preamble
                data_info["SFD"] = sfd
                data_info["DA"] = da
                data_info["SA"] = sa
                data_info["Eth_type"] = eth_type
                data_info["Payload"] = payload
                data_info["FCS"] = fcs

            stats_dict["data_info"] = data_info
            key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
            # print("{}:{}".format(key, stats_dict))
            ret[key] = stats_dict
            return ret
        elif 0xf == status:
            return "Fail"
        else:
            return "Other fault,code = {}".format(status)

    def lldp_get_frame_cdb(self, channel, direction):
        '''
        :param channel: 0:A, 1:B, 2:C ,3:D
        :param direction: 1:Ingress  2:Egress
        :return:
        '''
        framer_idx = channel
        direct_idx = direction-1
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac02, framer_idx + direct_idx*4)
        self._b.mdio_write(0xac01, 1)
        self._b.mdio_write(0xac00, 0x0f04)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        data = []
        status_bit = (4 - framer_idx) + 8 if direct_idx == 0 else (4 - framer_idx)
        status = self._b.mdio_read_bit(0x9446,status_bit) == 1
        if not status:
            print("No packet")
            stats_dict["data"] = data
            key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
            # print("{}:{}".format(key, stats_dict))
            ret[key] = stats_dict
        else:
            data_len = self._b.mdio_read(0xac01) - 9
            frame_size = self._b.mdio_read(0xAC02)
            stats_dict["frame_size"] = frame_size
            stats_dict["remaining_bytes"] = self._b.mdio_read(0xAC03)
            stats_dict["mac_source_address"] = self._b.mdio_read_uint48(0xAC04, 1)
            stats_dict["mac_destination_address"] = self._b.mdio_read_uint48(0xAC07, 1)
            stats_dict["mac_ethertype"] = self._b.mdio_read(0xAC0A)

            for i in range(data_len):  # Little Endian
                reg_val = self._b.mdio_read(0xAC0B + i)
                data.append(reg_val & 0xff)
                data.append((reg_val >> 8) & 0xff)
            stats_dict["data"] = data
            data_info = {}
            if frame_size > 0:
                preamble = 0
                sfd = 0
                da = 0
                sa = 0
                eth_type = 0
                payload = 0
                fcs = 0
                for i in range(7):
                    preamble += hex(int(data[i]))[2:].zfill(2)
                sfd = hex(int(data[7]))[2:].zfill(2)
                for i in range(6):
                    da += hex(int(data[i + 8]))[2:].zfill(2)
                for i in range(6):
                    sa += hex(int(data[i + 14]))[2:].zfill(2)
                for i in range(2):
                    eth_type += hex(int(data[i + 20]))[2:].zfill(2)
                for i in range(frame_size - 26):
                    payload += hex(int(data[i + 22]))[2:].zfill(2)
                for i in range(4):
                    fcs += hex(int(data[i + frame_size - 4]))[2:].zfill(2)
                data_info["Preamble"] = preamble
                data_info["SFD"] = sfd
                data_info["DA"] = da
                data_info["SA"] = sa
                data_info["Eth_type"] = eth_type
                data_info["Payload"] = payload
                data_info["FCS"] = fcs

            stats_dict["data_info"] = data_info
            key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
            # print("{}:{}".format(key, stats_dict))
            ret[key] = stats_dict
        return ret

    def get_prbs_performance_monitor(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f05)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        stats_dict2 = {}
        if self._b.mdio_read(0xac01) == 135 + 36:
            for framer_idx in range(5):
                # pcs
                stats_dict["accum_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC02 + framer_idx * 27)
                stats_dict["accum_error_count"] = self._b.mdio_read_uint64(
                    0xAC03 + framer_idx * 27, 1)
                stats_dict["accum_bit_count"] = self._b.mdio_read_uint64(
                    0xAC07 + framer_idx * 27, 1)
                stats_dict["max_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC0B + framer_idx * 27)
                stats_dict["max_error_count"] = self._b.mdio_read_uint64(
                    0xAC0C + framer_idx * 27, 1)
                stats_dict["max_bit_count"] = self._b.mdio_read_uint64(
                    0xAC10 + framer_idx * 27, 1)
                stats_dict["min_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC14 + framer_idx * 27)
                stats_dict["min_error_count"] = self._b.mdio_read_uint64(
                    0xAC15 + framer_idx * 27, 1)
                stats_dict["min_bit_count"] = self._b.mdio_read_uint64(
                    0xAC19 + framer_idx * 27, 1)
                key = "pcs_{}".format(self.FRAMER_LIST[framer_idx])
                print("{}:{}".format(key, stats_dict))
                ret[key] = stats_dict
            # prbs
            stats_dict2["accum_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC89)
            stats_dict2["accum_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC8A, 1)
            stats_dict2["accum_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xAC8E, 1)
            stats_dict2["max_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC92)
            stats_dict2["max_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC93, 1)
            stats_dict2["max_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xAC97, 1)
            stats_dict2["min_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC9B)
            stats_dict2["min_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC9C, 1)
            stats_dict2["min_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xACA0, 1)
            stats_dict2["instant_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xACA4)
            stats_dict2["instant_prbs_error_count"] = self._b.mdio_read_uint64(
                0xACA5, 1)
            stats_dict2["instant_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xACA9, 1)
            framer_idx = 4  # X00GE
            key = "prbs_{}".format(self.FRAMER_LIST[framer_idx])
            print("{}:{}".format(key, stats_dict2))
            ret[key] = stats_dict2
        # return ret

    def get_line_performance(self):
        stats_dict = {}
        stats_dict["dsp_sensor1_temp"] = self._b.mdio_read(0x94D7) / 256
        stats_dict["dsp_sensor2_temp"] = self._b.mdio_read(0x94D8) / 256
        stats_dict["dsp_sensor3_temp"] = self._b.mdio_read(0x94D9) / 256
        stats_dict["dsp_sensor4_temp"] = self._b.mdio_read(0x94DA) / 256

        stats_dict["pre_Accum_PRE_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x94DB)
        stats_dict["pre_Accum_error_count"] = self._b.mdio_read_uint64(0x94DC, 1)
        stats_dict["pre_Accum_bit_count"] = self._b.mdio_read_uint64(0x94E0, 1)

        stats_dict["pre_Max_PRE_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x94E4)
        stats_dict["pre_Max_error_count"] = self._b.mdio_read_uint64(0x94E5, 1)
        stats_dict["pre_Max_bit_count"] = self._b.mdio_read_uint64(0x94E9, 1)

        stats_dict["pre_Min_PRE_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x94ED)
        stats_dict["pre_Min_error_count"] = self._b.mdio_read_uint64(0x94EE, 1)
        stats_dict["pre_Min_bit_count"] = self._b.mdio_read_uint64(0x94F2, 1)

        stats_dict["post_Accum_POST_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x9500)
        stats_dict["post_Accum_error_count"] = self._b.mdio_read_uint64(0x9501, 1)
        stats_dict["post_Accum_bit_count"] = self._b.mdio_read_uint64(0x9505, 1)

        stats_dict["post_Max_POST_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x9509)
        stats_dict["post_Max_error_count"] = self._b.mdio_read_uint64(0x950A, 1)
        stats_dict["post_Max_bit_count"] = self._b.mdio_read_uint64(0x950E, 1)

        stats_dict["post_Min_POST_FEC_BER"] = self._b.mdio_read_odcc_exponent(0x9512)
        stats_dict["post_Min_error_count"] = self._b.mdio_read_uint64(0x9513, 1)
        stats_dict["post_Min_bit_count"] = self._b.mdio_read_uint64(0x9517, 1)

        stats_dict["OSNR"] = self._b.mdio_read(0x951B) * 0.01
        stats_dict["Laser_Age"] = self._b.mdio_read(0x951C)
        stats_dict["module_op_time"] = self._b.mdio_read(0x951D)
        return stats_dict

    def get_dco_fw_info(self):
        ver = {}
        ver["active_version"] = self._b.mdio_read(0x951E)
        ver["standby_version"] = self._b.mdio_read(0x951F)
        ver["laser_id"] = self._b.mdio_read(0x9520)
        ver["mcu_chip_id"] = self._b.mdio_read(0x9521)
        ver["dsp_chip_id"] = self._b.mdio_read(0x9522)
        ver["icr_id"] = self._b.mdio_read(0x9523)
        for key in ver.keys():
            print("{}: {:#06x}".format(key, ver[key]))
        return ver

    def get_all_alarm(self):
        ret = {}
        stats_dict = {}
        # OTUCn_Alarms
        val_0x9467 = self._b.mdio_read(0x9467)
        ret["OTUCn_Alarms_x00GE_ingress"] = {"dLOM": val_0x9467 & 0b1,
                                                    "dLOF": (val_0x9467 >> 1) & 0b1,
                                                    "dLOML": (val_0x9467 >> 2) & 0b1}
        print("OTUCn_Alarms_x00GE_ingress:{}".format(ret["OTUCn_Alarms_x00GE_ingress"]))
        val_0x9468 = self._b.mdio_read(0x9468)
        ret["OTUCn_Alarms_x00GE_egress"] = {"dLOM": val_0x9468 & 0b1,
                                                   "dLOF": (val_0x9468 >> 1) & 0b1,
                                                   "dLOML": (val_0x9468 >> 2) & 0b1}
        print("OTUCn_Alarms_x00GE_egress:{}".format(ret["OTUCn_Alarms_x00GE_egress"]))
        # OTN_OHP_Alarms
        for framer_idx in range(5):
            for direct_idx in range(2):
                stats_dict["ddeg_bus"] = self._b.mdio_read(0x9469 + framer_idx*5 + direct_idx*5*5) >> 8
                stats_dict["dtim_bus"] = self._b.mdio_read(0x9469 + framer_idx*5 + direct_idx*5*5) & 0xff

                stats_dict["diae_bus "] = self._b.mdio_read(0x946A + framer_idx*5 + direct_idx*5*5) >> 8
                stats_dict["dbiae_bus"] = self._b.mdio_read(0x946A + framer_idx*5 + direct_idx*5*5) & 0xff

                stats_dict["dbdi_bus"] = self._b.mdio_read(0x946B + framer_idx*5 + direct_idx*5*5) >> 8
                stats_dict["dltc_bus"] = self._b.mdio_read(0x946B + framer_idx*5 + direct_idx*5*5) & 0xff

                stats_dict["dais_bus"] = self._b.mdio_read(0x946C + framer_idx*5 + direct_idx*5*5) >> 8
                stats_dict["doci_bus"] = self._b.mdio_read(0x946C + framer_idx*5 + direct_idx*5*5) & 0xff

                stats_dict["dlck_bus"] = self._b.mdio_read(0x946D + framer_idx * 5 + direct_idx * 5 * 5) >> 8
                stats_dict["dmsim"] = self._b.mdio_read_bit(0x946D + framer_idx * 5 + direct_idx * 5 * 5, 2)
                stats_dict["dplm"] = self._b.mdio_read_bit(0x946D + framer_idx * 5 + direct_idx * 5 * 5, 1)
                stats_dict["dcsf"] = self._b.mdio_read_bit(0x946D + framer_idx * 5 + direct_idx * 5 * 5, 0)
                key = "OTN_OHP_Alarms_{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
                print("{}:{}".format(key, stats_dict))
                ret[key] = stats_dict

        # Ethernet Alarms
        for framer_idx in range(5):
            for direct_idx in range(2):
                stats_dict["pcs_align_status_n"] = self._b.mdio_read_bit(0x949B + framer_idx * 6 + direct_idx * 5 * 6, 4)
                stats_dict["pcs_lf_detected"] = self._b.mdio_read_bit(0x949B + framer_idx * 6 + direct_idx * 5 * 6, 3)
                stats_dict["pcs_rf_detected "] = self._b.mdio_read_bit(0x949B + framer_idx * 6 + direct_idx * 5 * 6, 2)
                stats_dict["pcs_hi_ber"] = self._b.mdio_read_bit(0x949B + framer_idx * 6 + direct_idx * 5 * 6, 1)
                stats_dict["pcs_hi_ser"] = self._b.mdio_read_bit(0x949B + framer_idx * 6 + direct_idx * 5 * 6, 0)

                stats_dict["pcs257_am_lock_n"] = self._b.mdio_read(0x949C + framer_idx * 6 + direct_idx * 5 * 6)

                stats_dict["pcs66_block_lock_n"] = self._b.mdio_read_uint32(0x949D + framer_idx * 6 + direct_idx * 5 * 6 ,1)
                stats_dict["pcs66_am_lock_n"] = self._b.mdio_read_uint32(0x949F + framer_idx * 6 + direct_idx * 5 * 6 ,1)
                key = "Ethernet_Alarms_{}_{}".format(self.FRAMER_LIST[framer_idx],
                                                    self.DIRECTION_LIST[direct_idx])
                print("{}:{}".format(key, stats_dict))
                ret[key] = stats_dict
        # return ret

    def cb9451_SetOtuServerTestPatternGeneratorConfig(self, signal_type, enable):

        print("signal: {}".format(self.TP_SIGNALTYPE_LIST[signal_type]))
        self._b.mdio_write(0x9451,(signal_type << 0) | (enable << 8))

    def cb9452_SetOtuServerTestPatternCheckerConfig(self, signal_type, enable):

        print("signal: {}".format(self.TP_SIGNALTYPE_LIST[signal_type]))
        self._b.mdio_write(0x9452, (signal_type << 0) | (enable << 8))

    def gen_tti(self):
        tti_sapi = []
        tti_dapi = []
        tti_os = []
        for i in range(16):
            tti_sapi.append(i)
            tti_dapi.append(i)
            tti_os.append(2*i)
            tti_os.append(2 * i + 1)
        tti_sapi_expected = tti_sapi
        tti_dapi_expected = tti_dapi
        tti_os_expected = tti_os
        return tti_sapi, tti_dapi, tti_os, tti_sapi_expected, tti_dapi_expected, tti_os_expected

    def cb9404_SetOtnOhpSourceTti(self, channel, field_level, map_level, tti_sapi, tti_dapi, tti_os, enable):
        print("channel:{},field: {}, map: {}".format(self.FRAMER_LIST[channel],self.LAYER_LIST[field_level],self.MAP_LIST[map_level]))
        self._b.mdio_write_string(0x9405, tti_sapi, Broker.BIG_ENDIAN)
        self._b.mdio_write_string(0x940D, tti_dapi, Broker.BIG_ENDIAN)
        self._b.mdio_write_string(0xBC00, tti_os, Broker.BIG_ENDIAN)
        if 1 == enable:
            return self.cb_action_t1(0x9404, 1, (channel << 12) | (field_level << 8)| (map_level << 4))
        elif 0 == enable:
            return self.cb_action_t1(0x9404, 3, (channel << 12) | (field_level << 8) | (map_level << 4))

    def cb9404_GetOtnOhpSourceTti(self, channel, field_level, map_level):

        print("channel:{},field: {}, map: {}".format(self.FRAMER_LIST[channel],self.LAYER_LIST[field_level],self.MAP_LIST[map_level]))
        status = self.cb_action_t1(0x9404, 2, (channel << 12) | (field_level << 8)| (map_level << 4))
        if status == "Success":
            ret ={}
            ret["tti_sapi"] = self._b.mdio_read_string(0x9405, 8, Broker.BIG_ENDIAN)
            ret["tti_dapi"] = self._b.mdio_read_string(0x940D, 8, Broker.BIG_ENDIAN)
            ret["tti_os"] = self._b.mdio_read_string(0xBC00, 16, Broker.BIG_ENDIAN)
            return ret
        else:
            return status

    def cb9415_SetOtnOhpSinkTtiExpected(self, channel, field_level, map_level, tti_sapi_expected, tti_dapi_expected, tti_os_expected, tti_sapi_expected_mask, tti_dapi_expected_mask, tti_os_expected_mask):
        print("channel:{},field: {}, map: {}".format(self.FRAMER_LIST[channel],self.LAYER_LIST[field_level],self.MAP_LIST[map_level]))
        self._b.mdio_write_string(0x9416, tti_sapi_expected, Broker.BIG_ENDIAN)
        self._b.mdio_write_string(0x941E, tti_dapi_expected, Broker.BIG_ENDIAN)
        self._b.mdio_write_string(0xBC10, tti_os_expected, Broker.BIG_ENDIAN)
        self._b.mdio_write(0xbc30,tti_sapi_expected_mask)
        self._b.mdio_write(0xbc31, tti_dapi_expected_mask)
        self._b.mdio_write_uint32(0xbc32,tti_os_expected_mask,Broker.BIG_ENDIAN)

        return self.cb_action_t1(0x9415, 1, (channel << 12) | (field_level << 8)| (map_level << 4))

    def cb9415_GetOtnOhpSinkTtiExpected(self, channel, field_level, map_level):

        print("channel:{},field: {}, map: {}".format(self.FRAMER_LIST[channel],self.LAYER_LIST[field_level],self.MAP_LIST[map_level]))
        status = self.cb_action_t1(0x9415, 2, (channel << 12) | (field_level << 8)| (map_level << 4))
        if status == "Success":
            ret ={}
            ret["tti_sapi_expected"] = self._b.mdio_read_string(0x9416, 8, Broker.BIG_ENDIAN)
            ret["tti_dapi_expected"] = self._b.mdio_read_string(0x941E, 8, Broker.BIG_ENDIAN)
            ret["tti_os_expected"] = self._b.mdio_read_string(0xBC10, 16, Broker.BIG_ENDIAN)
            ret["tti_sapi_expected_mask"] = self._b.mdio_read(0xbc30)
            ret["tti_dapi_expected_mask"] = self._b.mdio_read(0xbc31)
            ret["tti_os_expected_mask"] = self._b.mdio_read_uint32(0xbc32, Broker.BIG_ENDIAN)
            return ret
        else:
            return status

    def cb9426_GetOtnOhpSinkTtiAccepted(self, channel, field_level, map_level):

        print("channel:{},field: {}, map: {}".format(self.FRAMER_LIST[channel],self.LAYER_LIST[field_level],self.MAP_LIST[map_level]))
        status = self.cb_action_t1(0x9426, 2, (channel << 12) | (field_level << 8)| (map_level << 4))
        if status == "Success":
            ret ={}
            ret["tti_sapi_accepted"] = self._b.mdio_read_string(0x9427, 8, Broker.BIG_ENDIAN)
            ret["tti_dapi_accepted"] = self._b.mdio_read_string(0x942F, 8, Broker.BIG_ENDIAN)
            ret["tti_os_accepted"] = self._b.mdio_read_string(0xBC20, 16, Broker.BIG_ENDIAN)
            return ret
        else:
            return status