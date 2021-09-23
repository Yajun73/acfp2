import sys
sys.path.append('..')

import ctypes
import math
import csv
import os
import struct
import time
import numpy as np

from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.abc import ABC
from chameleon.cdm import DriverSPI
from chameleon.apc import APC

from Common import COMMON
from CaliCondition import CALICONDITION


class TESTCASE:
    def __init__(self, broker):
        self.b = broker
        self.Common = COMMON(self.b)
        self.CaliCondition = CALICONDITION()

    

    
    




    
