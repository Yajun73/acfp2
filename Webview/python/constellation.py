import sys
sys.path.append(r'..\..')
import configparser
#from Python.chameleon.broker import Broker
#import time
#import matplotlib
## import matplotlib.pyplot as plt
#matplotlib.use('Agg')
#from matplotlib import pyplot as plt

#import numpy as np
#import random

cf = configparser.ConfigParser()
cf.read("settings.ini")
SER_PORT = cf.get("device", "port")

#import sys
#sys.path.append('..')

import time
# import struct

from Python.chameleon.broker import Broker
# from Python.chameleon.dpin import DPin
# from Python.chameleon.ain import Ain
# from Python.chameleon.aout import Aout
from Python.chameleon.canopus import Canopus

b = Broker()
b.port = SER_PORT
print(SER_PORT)

from collections import namedtuple
import abc
from scipy import interpolate
#from api.canopus_enum import *
from math import cos, sin, pi

import matplotlib
matplotlib.use('Agg')

from matplotlib.pyplot import *

import numpy as np
from collections import defaultdict

NB_BIT_PER_RF_REG = 32


def get_float_from_fixed_point(fixed_point_number, n_bits, n_fixed, is_signed):
    sign = True
    if is_signed:
        if (fixed_point_number >> (n_bits - 1)) & 0x1:
            fixed_point_number ^= 0xFFFFFFFFFFFFFFFF
            fixed_point_number += 1
            sign = False
    float_number = (fixed_point_number & ((1 << n_bits) - 1))
    float_number *= 1.0 / (1 << n_fixed)
    if sign:
        return float_number
    else:
        return float_number * (-1.0)


SymbolsSequenceFormat = namedtuple(
    "SymbolsSequenceFormat",
    ["name", "n_bits", "n_fixed", "is_signed", "size"])

FcrClientFormat = namedtuple("FcrClientFormat", [
    "resid_phase_h_format", "est_modulus_h_format", "resid_phase_v_format",
    "est_modulus_v_format"
])
fcr_client_format = FcrClientFormat(
    resid_phase_h_format=SymbolsSequenceFormat(name="resid_phase_h",
                                               n_bits=8,
                                               n_fixed=8,
                                               is_signed=False,
                                               size=160),
    est_modulus_h_format=SymbolsSequenceFormat(name="est_modulus_h",
                                               n_bits=8,
                                               n_fixed=5,
                                               is_signed=False,
                                               size=160),
    resid_phase_v_format=SymbolsSequenceFormat(name="resid_phase_v",
                                               n_bits=8,
                                               n_fixed=8,
                                               is_signed=False,
                                               size=160),
    est_modulus_v_format=SymbolsSequenceFormat(name="est_modulus_v",
                                               n_bits=8,
                                               n_fixed=5,
                                               is_signed=False,
                                               size=160))

AdcClientFormat = namedtuple("AdcClientFormat", [
    "datapath_a_hi_format", "datapath_b_hi_format", "datapath_a_hq_format",
    "datapath_b_hq_format", "adc_fifo_sync_hi_format",
    "adc_fifo_sync_hq_format", "adc_fifo_sync_vi_format",
    "adc_fifo_sync_vq_format", "datapath_a_vi_format", "datapath_b_vi_format",
    "datapath_a_vq_format", "datapath_b_vq_format"
])
adc_client_format = AdcClientFormat(
    datapath_a_hi_format=SymbolsSequenceFormat(name="datapath_a_hi",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_b_hi_format=SymbolsSequenceFormat(name="datapath_b_hi",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_a_hq_format=SymbolsSequenceFormat(name="datapath_a_hq",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_b_hq_format=SymbolsSequenceFormat(name="datapath_b_hq",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    adc_fifo_sync_hi_format=SymbolsSequenceFormat(name="adc_fifo_sync_hi",
                                                  n_bits=1,
                                                  n_fixed=0,
                                                  is_signed=False,
                                                  size=1),
    adc_fifo_sync_hq_format=SymbolsSequenceFormat(name="adc_fifo_sync_hq",
                                                  n_bits=1,
                                                  n_fixed=0,
                                                  is_signed=False,
                                                  size=1),
    adc_fifo_sync_vi_format=SymbolsSequenceFormat(name="adc_fifo_sync_vi",
                                                  n_bits=1,
                                                  n_fixed=0,
                                                  is_signed=False,
                                                  size=1),
    adc_fifo_sync_vq_format=SymbolsSequenceFormat(name="adc_fifo_sync_vq",
                                                  n_bits=1,
                                                  n_fixed=0,
                                                  is_signed=False,
                                                  size=1),
    datapath_a_vi_format=SymbolsSequenceFormat(name="datapath_a_vi",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_b_vi_format=SymbolsSequenceFormat(name="datapath_b_vi",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_a_vq_format=SymbolsSequenceFormat(name="datapath_a_vq",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120),
    datapath_b_vq_format=SymbolsSequenceFormat(name="datapath_b_vq",
                                               n_bits=8,
                                               n_fixed=7,
                                               is_signed=True,
                                               size=120))

DacClientFormat = namedtuple("DacClientFormat",
                             ["dac_in_i_format", "dac_in_q_format"])

dac_client_format = DacClientFormat(
    dac_in_i_format=SymbolsSequenceFormat(name="dac_in_i",
                                          n_bits=8,
                                          n_fixed=7,
                                          is_signed=True,
                                          size=120),
    dac_in_q_format=SymbolsSequenceFormat(name="dac_in_q",
                                          n_bits=8,
                                          n_fixed=7,
                                          is_signed=True,
                                          size=120))


def get_formatted_du_data(du_data_cycle,
                          client_format,
                          last_word_n_data_bits=NB_BIT_PER_RF_REG):
    str_bin_du_data_cycle = ""
    for el in du_data_cycle[:(len(du_data_cycle) - 1)]:
        str_bin_du_data_cycle += format(int(el),
                                        "0{0}b".format(NB_BIT_PER_RF_REG))
    str_bin_du_data_cycle += format(int(du_data_cycle[-1]),
                                    "0{0}b".format(last_word_n_data_bits))
    str_du_data_cycle = str_bin_du_data_cycle[::-1]
    du_formatted_data = dict()
    offset = 0
    for sequence_format in client_format:
        str_bin_symbols_sequence = str_du_data_cycle[offset:(
            offset + sequence_format.n_bits * sequence_format.size)]
        reverted_str_bin_sequences = [
            str_bin_symbols_sequence[i:i + sequence_format.n_bits] for i in
            range(0, len(str_bin_symbols_sequence), sequence_format.n_bits)
        ]
        str_bin_sequences = []
        for reverted_str_bin_symbol in reverted_str_bin_sequences:
            str_bin_sequences.append(reverted_str_bin_symbol[::-1])
        symbols = []
        for str_symbol in str_bin_sequences:
            symbols.append(
                get_float_from_fixed_point(
                    fixed_point_number=int(str_symbol, 2),
                    n_bits=sequence_format.n_bits,
                    n_fixed=sequence_format.n_fixed,
                    is_signed=sequence_format.is_signed))
        offset = offset + sequence_format.n_bits * sequence_format.size
        du_formatted_data[sequence_format.name] = np.array(symbols)
    return du_formatted_data


# du_formats_dict = {DU_Signal_Source.DU_SIGNAL_SOURCE__ADC_OUTPUT: adc_client_format,
#                    DU_Signal_Source.DU_SIGNAL_SOURCE__FCR_OUTPUT: fcr_client_format,
#                    DU_Signal_Source.DU_SIGNAL_SOURCE__H_DAC_OUTPUT: dac_client_format,
#                    DU_Signal_Source.DU_SIGNAL_SOURCE__V_DAC_OUTPUT: dac_client_format}

du_formats_dict = {
    1: adc_client_format,
    2: fcr_client_format,
    3: dac_client_format,
    4: dac_client_format
}


class CanopusDuApi(object):
    """CanopusDuApi base class"""
    __metaclass__ = abc.ABCMeta

    def __init__(self, api, du_signal_source):
        """CanopusDuApi base class constructor. It expects an api object and a specific du signal source."""
        self.api = api
        self.du_signal_source = du_signal_source
        self.data_format = du_formats_dict[du_signal_source]
        self.run_du()
        self.data = None

    def run_du(self):
        """Execute RunDiagnosticUnitCapture api with selected source in constructor"""
        self.api.RunDiagnosticUnitCapture(self.du_signal_source)
        self.data = None

    def get_data(self, n_cycles):
        """Return raw data executing GetDiagnosticUnitCaptureData as many times as necessary
        to complete a DU read cycle. Only valid data elements are included"""
        self.data = defaultdict(list)
        for _ in range(n_cycles):
            du_api_data_cycle = []
            while True:
                #rsp = self.api.GetDiagnosticUnitCaptureData()
                #rsp = self.api.get_DiagnosticUnitCaptureData()
                rsp = self.api.get_diagnostic_unit_capture_data()
                print(rsp)

                du_api_data_cycle += rsp["data"][:rsp["valid_data_elements"]]
                if rsp["remaining_pages"] == 0:
                    break
            raw_data_cycle = np.array(du_api_data_cycle, dtype=np.int64)
            formatted_data_cycle = get_formatted_du_data(
                raw_data_cycle, self.data_format)
            for key in formatted_data_cycle:
                self.data[key] = np.concatenate(
                    [self.data[key], formatted_data_cycle[key]])
        return self.data

    @abc.abstractmethod
    def show(self):
        pass


class FcrDu(CanopusDuApi):
    def __init__(self, api):
        """FcrDu class constructor. It expects an api object"""
        CanopusDuApi.__init__(
            self, api, 2)  #DU_Signal_Source.DU_SIGNAL_SOURCE__FCR_OUTPUT

    def show(self, n_cycles=1):
        """Show constellation diagram and return figure handler object"""
        self.get_data(n_cycles)
        #is_qpsk = self.api.GetTransceiverMode()["line_modulation"] == Line_Modulation.LM_QPSK
        is_qpsk = self.api.get_transceiver_mode()["line_modulation"] == 4

        data_keys_pairs = ((fcr_client_format.est_modulus_h_format.name,
                            fcr_client_format.resid_phase_h_format.name),
                           (fcr_client_format.est_modulus_v_format.name,
                            fcr_client_format.resid_phase_v_format.name))

        rect = [-3, 3, -3, 3] if is_qpsk else [-5, 5, -5, 5]
        handler = figure(figsize=(14, 6))
        polarizations = ("h", "v")
        plot_colors = ("b.", "r.")

        for idx, (modulus_key, phase_key) in enumerate(data_keys_pairs):
            subplot(1, 2, idx + 1)
            xlabel("{0}i".format(polarizations[idx]))
            ylabel("{0}q".format(polarizations[idx]))
            xx = [
                modulus * cos(phase * 2 * pi) for modulus, phase in zip(
                    self.data[modulus_key], self.data[phase_key])
            ]
            yy = [
                modulus * sin(phase * 2 * pi) for modulus, phase in zip(
                    self.data[modulus_key], self.data[phase_key])
            ]
            if len(xx) < 6000:
                plot(xx, yy, plot_colors[idx])
            else:
                histogram, x_edges, y_edges = np.histogram2d(xx,
                                                             yy,
                                                             bins=[100, 100])
                h_masked = np.ma.masked_where(histogram == 0, histogram)
                extent = [x_edges[0], x_edges[-1], y_edges[0], y_edges[-1]]
                imshow(h_masked.T,
                       extent=extent,
                       interpolation='nearest',
                       origin='lower',
                       aspect='auto')
            axis(rect)
            grid()
        # show(block=True)

        # return handler

        # save picture to web dir #####################################################
        tt = str(time.time())
        handler.savefig('../../Webview/php/plot' + tt + '.png')
        close('all')
        # time.sleep(1)
        return 'plot' + tt + '.png'


class AdcDu(CanopusDuApi):
    def __init__(self, api):
        """AdcDu class constructor. It expects an api object"""
        CanopusDuApi.__init__(
            self, api, 1)  #DU_Signal_Source.DU_SIGNAL_SOURCE__ADC_OUTPUT

    def show(self, n_cycles=1):
        """Show eye diagram and ADC waveforms per line lane and return figure handler object"""
        print('xxxxx')
        self.get_data(n_cycles)
        #print(self.data)

        data_keys = (adc_client_format.datapath_b_hi_format.name,
                     adc_client_format.datapath_b_hq_format.name,
                     adc_client_format.datapath_b_vi_format.name,
                     adc_client_format.datapath_b_vq_format.name)
        labels = "hi", "hq", "vi", "vq"
        colours = ("b", "y") * 2
        ax = (0, 15, -1, 1)
        osr = 8.
        #osr_in = 1.2 if self.api.GetTransceiverMode()["lrx_osr"] == Osr_Line.SIX_OVER_FIVE else 1.5
        osr_in = 1.2 if self.api.get_transceiver_mode(
        )["lrx_osr"] == 2 else 1.5  #SIX_OVER_FIVE

        data_to_be_plotted = list()
        for key in data_keys:
            data_to_be_plotted.append(self.data[key].tolist())
        handler = figure(figsize=(14, 8))
        data_int = []
        for i, d in enumerate(data_to_be_plotted):
            t = np.arange(0, len(d) / osr_in, 1 / osr_in)
            tt = np.arange(0, t[-1], 1 / float(osr))
            m = min([len(t), len(d)])
            dataa = interpolate.interp1d(t[0:m], d[0:m], kind='cubic')(tt)
            data_ax = dataa[int(len(dataa) % 16)::][int(osr * 16):int(-osr *
                                                                      16):]
            data_int.append(dataa)
            x = np.transpose(
                np.reshape(data_ax,
                           (len(data_ax) // int(2 * osr), int(2 * osr))))
            subplot(len(data_to_be_plotted), 2, i * 2 + 1)
            ylabel(labels[i])
            plot(x, colours[i])
            axis(ax)
            grid()

        for i, d in enumerate(data_int):
            subplot(len(data_to_be_plotted), 2, i * 2 + 2)
            plot(d, ".-{0}".format(colours[i]))
            axis([0, len(d), ax[2], ax[3]])
            grid()
        show(block=True)

        #return handler

        # save picture to web dir #####################################################
        tt = str(time.time())
        handler.savefig('../../Webview/php/plot' + tt + '.png')
        close('all')
        # time.sleep(1)
        return 'plot' + tt + '.png'


class HDacDu(CanopusDuApi):
    def __init__(self, api):
        CanopusDuApi.__init__(
            self, api, 3)  #DU_Signal_Source.DU_SIGNAL_SOURCE__H_DAC_OUTPUT
        self.data = None

    def show(self, n_cycles=1):
        """Show eye diagram and DAC waveforms per line lane and return figure handler object"""
        self.get_data(n_cycles)
        data_keys = (dac_client_format.dac_in_i_format.name,
                     dac_client_format.dac_in_q_format.name)
        labels = "hi", "hq"
        colours = ("b", "y")
        ax = (0, 15, -1, 1)
        osr = 8.
        osr_in = 1.2 if self.api.GetTransceiverMode(
        )["lrx_osr"] == Osr_Line.SIX_OVER_FIVE else 1.5

        data_to_be_plotted = list()
        for key in data_keys:
            data_to_be_plotted.append(self.data[key].tolist())
        handler = figure(figsize=(14, 8))
        data_int = []
        for i, d in enumerate(data_to_be_plotted):
            t = np.arange(0, len(d) / osr_in, 1 / osr_in)
            tt = np.arange(0, t[-1], 1 / float(osr))
            m = min([len(t), len(d)])
            dataa = interpolate.interp1d(t[0:m], d[0:m], kind='cubic')(tt)
            data_ax = dataa[int(len(dataa) % 16)::][int(osr * 16):int(-osr *
                                                                      16):]
            data_int.append(dataa)
            x = np.transpose(
                np.reshape(data_ax,
                           (len(data_ax) / int(2 * osr), int(2 * osr))))
            subplot(len(data_to_be_plotted), 2, i * 2 + 1)
            ylabel(labels[i])
            plot(x, colours[i])
            axis(ax)
            grid()

        for i, d in enumerate(data_int):
            subplot(len(data_to_be_plotted), 2, i * 2 + 2)
            plot(d, ".-{0}".format(colours[i]))
            axis([0, len(d), ax[2], ax[3]])
            grid()
        show(block=True)

        return handler


class VDacDu(CanopusDuApi):
    def __init__(self, api):
        CanopusDuApi.__init__(
            self, api, 4)  #DU_Signal_Source.DU_SIGNAL_SOURCE__V_DAC_OUTPUT
        self.data = None

    def show(self, n_cycles=1):
        """Show eye diagram and DAC waveforms per line lane and return figure handler object"""
        self.get_data(n_cycles)
        data_keys = (dac_client_format.dac_in_i_format.name,
                     dac_client_format.dac_in_q_format.name)
        labels = "vi", "vq"
        colours = ("b", "y") * 2
        ax = (0, 15, -1, 1)
        osr = 8.
        osr_in = 1.2 if self.api.GetTransceiverMode(
        )["lrx_osr"] == Osr_Line.SIX_OVER_FIVE else 1.5

        data_to_be_plotted = list()
        for key in data_keys:
            data_to_be_plotted.append(self.data[key].tolist())
        handler = figure(figsize=(14, 8))
        data_int = []
        for i, d in enumerate(data_to_be_plotted):
            t = np.arange(0, len(d) / osr_in, 1 / osr_in)
            tt = np.arange(0, t[-1], 1 / float(osr))
            m = min([len(t), len(d)])
            dataa = interpolate.interp1d(t[0:m], d[0:m], kind='cubic')(tt)
            data_ax = dataa[int(len(dataa) % 16)::][int(osr * 16):int(-osr *
                                                                      16):]
            data_int.append(dataa)
            x = np.transpose(
                np.reshape(data_ax,
                           (len(data_ax) / int(2 * osr), int(2 * osr))))
            subplot(len(data_to_be_plotted), 2, i * 2 + 1)
            ylabel(labels[i])
            plot(x, colours[i])
            axis(ax)
            grid()

        for i, d in enumerate(data_int):
            subplot(len(data_to_be_plotted), 2, i * 2 + 2)
            plot(d, ".-{0}".format(colours[i]))
            axis([0, len(d), ax[2], ax[3]])
            grid()
        show(block=True)

        return handler


#b = Broker()
#b.port = 'COM19'

# ADC_cap = AdcDu(dsp) # Instantiates the ADC DU & automatically captures when initially run.
# #ADC_cap.get_data()        # Goes and Fetches the Data from DU memory
# ADC_cap.run_du()
# ADC_cap.show()            # Plots the data from the DU memory

#FCR_cap = FcrDu(dsp) # Instantiates the FCR DU & automatically captures when initially run.
#FCR_cap.run_du()
#FCR_cap.show()            # Plots the data from the DU memory

#
# To re-run a capture:
# ADC_cap.run_du()
# ADC_cap.show()
# or
# FCR_cap.run_du()
# FCR_cap.show()

############################################################################


def btn_fcr_capture_show():
    ret = fcr_output_capture()
    return ret


def fcr_output_capture():
    print("fcr_output_capture")
    dsp = Canopus(b)
    FCR_cap = FcrDu(dsp)
    #FCR_cap.get_data()
    FCR_cap.run_du()
    ret = FCR_cap.show(1)
    return ret


def btn_adc_capture_show():
    ret = adc_output_capture()
    return ret


def adc_output_capture():
    print("adc_output_capture")
    dsp = Canopus(b)
    ADC_cap = AdcDu(dsp)
    #FCR_cap.get_data()
    ADC_cap.run_du()
    ret = ADC_cap.show(1)
    return ret
