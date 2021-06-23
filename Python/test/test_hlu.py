import os
import time
import shutil
import sys

if __name__ == '__main__':
    # DSP A image
    # cmd = "python ../utilities/dsp_move.py -m ../../Release/dsp_img/canopus_image_normal_v1_1_0_0_N.bin -dr 0x01010000 -p COM3"
    # os.system(cmd)
    # cmd = "python ../utilities/dsp_move.py --tohost -p COM3"
    # os.system(cmd)
    # cmd = "python ../utilities/dsp_move.py -d -v --image a -p COM3"
    # os.system(cmd)

    # DSP B image
    cmd = "python ../utilities/dsp_move.py -m ../../Release/dsp_img/canopus_image_normal_v1_1_0_255_N.bin -dr 0x010100ff -p COM3"
    # cmd = "python ../utilities/dsp_move.py -m ../../Release/dsp_img/canopus_image_normal_v1_2_0_0_N.bin -dr 0x01020000 -p COM3"
    os.system(cmd)
    cmd = "python ../utilities/dsp_move.py --tohost -p COM3"
    os.system(cmd)
    cmd = "python ../utilities/dsp_move.py -d -v --image b -p COM3"
    os.system(cmd)

    # DSP INFO
    cmd = "python ../utilities/dsp_move.py --info -p COM3"
    os.system(cmd)

    sys.exit(0)
