from .broker import Broker
from .dpin import DPin
import ctypes
import time
from .crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE

def odcc_exponent(reg_val):
    mantissa = (reg_val & 0x3ff)/10
    exp_polarity = 1
    if reg_val >> 15 &0b1:
        exp_polarity = -1
    exp = exp_polarity * ((reg_val >> 10) & 0x1f)
    print("{}e{}".format(mantissa, exp))
    return mantissa * (10 ** exp)

class ODCC:
    FRAMER_LIST = ["FramerA","FramerB","FramerC","FramerD","FramerX00GE"]
    DIRECTION_LIST =["Ingress","Egress"]
    MAP_LIST = ["Host", "Line","Map1","Map2","Map3","Map4"]
    LAYER_LIST = ["TCM1", "TCM2", "TCM3", "TCM4", "TCM5", "TCM6", "PM", "SM",]
    def __init__(self, broker):
        self._b = broker

    def get_txrx_eth_stats(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f00)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 68*5*2:
            for direct_idx in range(2):
                for framer_idx in range(5):
                    stats_dict["ether_stats_undersize_pkts"] =self._b.mdio_read_uint64(0xAC02 + (1-direct_idx) * 68 * 5 + framer_idx*68,1)
                    stats_dict["ether_stats_pkts_64_octets"] = self._b.mdio_read_uint64(0xAC06 + (1 - direct_idx) * 68 * 5 + framer_idx * 68,1)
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
                    key = "{}_{}".format(self.FRAMER_LIST[framer_idx],self.DIRECTION_LIST[direct_idx])
                    print("{}:{}".format(key,stats_dict))
                    ret[key]= stats_dict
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
                    stats_dict["accum_bip8_ber"] =self._b.mdio_read_odcc_exponent(0xAC02 + direct_idx*9*5 + framer_idx*9)
                    stats_dict["accum_bip8_error_count"] = self._b.mdio_read_uint64(
                        0xAC03 + direct_idx*9*5 + framer_idx*9, 1)
                    stats_dict["accum_bip8_count"] = self._b.mdio_read_uint64(
                        0xAC07 + direct_idx*9*5 + framer_idx*9, 1)

                    key = "{}_{}".format(self.FRAMER_LIST[framer_idx],self.DIRECTION_LIST[direct_idx])
                    print("{}:{}".format(key,stats_dict))
                    ret[key]= stats_dict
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
                stats_dict["post_ber"] =self._b.mdio_read_odcc_exponent(0xAC02 + framer_idx*9)
                stats_dict["accum_uncorrected_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC03 + framer_idx*9, 1)
                stats_dict["accum_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC07 + framer_idx*9, 1)
                stats_dict["pre_ber"] = self._b.mdio_read_odcc_exponent(0xAC2F + framer_idx*9)
                stats_dict["accum_uncorrected_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC30 + framer_idx*9, 1)
                stats_dict["accum_codeword_count"] = self._b.mdio_read_uint64(
                    0xAC34 + framer_idx*9, 1)
                key = "{}".format(self.FRAMER_LIST[framer_idx])
                print("{}:{}".format(key,stats_dict))
                ret[key]= stats_dict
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
            for map_idx in range(2): #0: host - map 1: line - map
                for layer_idx in range(2): # 0: PM(6), 1: SM(7)
                    for framer_idx in range(5):
                        stats_dict["near_ebc_count"] = self._b.mdio_read_uint64(
                            0xAC02 + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2, 1)
                        stats_dict["far_ebc_count"] = self._b.mdio_read_uint64(
                            0xAC06 + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2, 1)
                        stats_dict["near_ds"] = (self._b.mdio_read(0xAC0A + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2) >> 8) & 0xff
                        stats_dict["far_ds"] = (self._b.mdio_read(0xAC0A + framer_idx*9 + layer_idx*9*5 + map_idx*9*5*2) >> 0) & 0xff
                        key = "{}_{}_{}".format(self.FRAMER_LIST[framer_idx],self.LAYER_LIST[layer_idx+6],self.MAP_LIST[map_idx])
                        print("{}:{}".format(key, stats_dict))
                        ret[key] = stats_dict
            # return ret

    def get_lldp_frame(self, chan):
        framer_idx = chan//2
        direct_idx = chan % 2
        print("{}:{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx]))
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac02, chan)
        self._b.mdio_write(0xac01, 1)
        self._b.mdio_write(0xac00, 0x0f04)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        data_len = self._b.mdio_read(0xac01) - 9
        stats_dict["frame_size"] = self._b.mdio_read(0xAC02)
        stats_dict["remaining_bytes"] = self._b.mdio_read(0xAC03)
        stats_dict["mac_source_address"] = self._b.mdio_read_uint32(0xAC04,1)
        stats_dict["mac_destination_address"] = self._b.mdio_read_uint32(0xAC07, 1)
        stats_dict["mac_ethertype"] = self._b.mdio_read(0xAC0A)
        data = []
        for i in range(data_len//2):
            data.append(self._b.mdio_read(0xAC0A)&0xff)
            data.append((self._b.mdio_read(0xAC0A) >> 8) & 0xff)
        stats_dict["data"] = data
        key = "{}_{}".format(self.FRAMER_LIST[framer_idx], self.DIRECTION_LIST[direct_idx])
        print("{}:{}".format(key, stats_dict))
        ret[key] = stats_dict
        # return ret

    def get_prbs_performance_monitor(self):
        while not self._b.cdb_idle():
            pass
        self._b.mdio_write(0xac01, 0)
        self._b.mdio_write(0xac00, 0x0f05)
        while self._b.cdb_cip():
            pass
        ret = {}
        stats_dict = {}
        if self._b.mdio_read(0xac01) == 135+36:
            for framer_idx in range(5):
                #pcs
                stats_dict["accum_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC02 + framer_idx*27)
                stats_dict["accum_error_count"] = self._b.mdio_read_uint64(
                    0xAC03 + framer_idx*27, 1)
                stats_dict["accum_bit_count"] = self._b.mdio_read_uint64(
                    0xAC07 + framer_idx*27, 1)
                stats_dict["max_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC0B + framer_idx*27)
                stats_dict["max_error_count"] = self._b.mdio_read_uint64(
                    0xAC0C + framer_idx*27, 1)
                stats_dict["max_bit_count"] = self._b.mdio_read_uint64(
                    0xAC10 + framer_idx*27, 1)
                stats_dict["min_pcs_ber"] = self._b.mdio_read_odcc_exponent(0xAC14 + framer_idx*27)
                stats_dict["min_error_count"] = self._b.mdio_read_uint64(
                    0xAC15 + framer_idx*27, 1)
                stats_dict["min_bit_count"] = self._b.mdio_read_uint64(
                    0xAC19 + framer_idx*27, 1)
                key = "{}".format(self.FRAMER_LIST[framer_idx])
                print("{}:{}".format(key, stats_dict))
                ret[key] = stats_dict
            #prbs
            stats_dict["accum_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC89)
            stats_dict["accum_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC8A, 1)
            stats_dict["accum_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xAC8E, 1)
            stats_dict["max_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC92)
            stats_dict["max_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC93, 1)
            stats_dict["max_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xAC97, 1)
            stats_dict["min_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xAC9B)
            stats_dict["min_prbs_error_count"] = self._b.mdio_read_uint64(
                0xAC9C, 1)
            stats_dict["min_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xACA0, 1)
            stats_dict["instant_prbs_ber"] = self._b.mdio_read_odcc_exponent(0xACA4)
            stats_dict["instant_prbs_error_count"] = self._b.mdio_read_uint64(
                0xACA5, 1)
            stats_dict["instant_prbs_bit_count"] = self._b.mdio_read_uint64(
                0xACA9, 1)
            framer_idx = 4 #X00GE
            key = "{}".format(self.FRAMER_LIST[framer_idx])
            print("{}:{}".format(key, stats_dict))
            ret[key] = stats_dict
        # return ret