

import sys

sys.path.append("..")
import argparse
import math
import os
import struct
import secrets
import time
import random
import os
import time
import shutil
import sys

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.dpin import DPin

def download_dsp_bin(port):
    # DSP A image
    cmd = "python ../utilities/dsp_move.py --merge ../../Release/dsp_bin/canopus/canopus_image_normal_v1_5_0_0_N.bin -dr 0x01050000 -p {}".format(port)
    os.system(cmd)
    cmd = "python ../utilities/dsp_move.py --tohost -p {}".format(port)
    os.system(cmd)
    cmd = "python ../utilities/dsp_move.py -d -v -p {}".format(port)
    os.system(cmd)

    # DSP B image
    # cmd = "python ../utilities/dsp_move.py -m ../../Release/dsp_bin/canopus/canopus_image_normal_v1_1_0_255_N.bin -dr 0x010100ff -p {}".format(port)
    # os.system(cmd)
    # cmd = "python ../utilities/dsp_move.py --tohost -p {}".format(port)
    # os.system(cmd)
    # cmd = "python ../utilities/dsp_move.py -d -v --image b -p {}".format(port)
    # os.system(cmd)

    # DSP INFO
    cmd = "python ../utilities/dsp_move.py --info -p {}".format(port)
    os.system(cmd)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Module Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM13',
                        help='COM Port Name of Host-EVB.')
    arguments = parser.parse_args()

    download_dsp_bin(arguments.port)
    sys.exit(0)