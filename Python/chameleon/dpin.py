from .broker import Broker

class DPin:
    # MCU_INT_MAIN after MCU1_SPI_CS_EN1 hehbtest
    IDS = '''
        DSP_CS
        RX_SSF_0_1
        RX_SSF_2_3
        CLK_SEC
        DSP_GPIO0    
        DSP_GPIO1
        LINE_LOS
        MCU_INT_MAIN
        MCU_INT2_MAIN      
        PRG_CNTL2  
        MCU1_SPI2_CS2
        LOW_PWR_MAIN
        RX_LOS
        MCU1_SPI2_CS1
        GLB_ALRM_N
        BER_THD_ALRM
        INNER_RST1
        MCU1_SPI2_CS3
        EN_PS
        TX_DIS
        EN_3V3_TEC
        EN_3V3_DRV
        EN_3V3_ICR
        ITLA_OIF_RST_N
        PRG_CNTL1
        PRG_CNTL3
        INNER_RST2

        PRG_ALRM1
        PRG_ALRM2
        PRG_ALRM3

        MCU2_SPI0_CS
        DSP_RST_N
        ITLA_DIS 
        ITLA_OIF_MODSEL       
        AD5272_RST_N
        ITLA_OIF_SRQ_N
        EN_TEC
        EN_SOA_PW
        TRACE_BER_SEL
        LOW_PWR_SLAVE
        MCU_INT2_SLAVE
        AD5274_RST_N
        MCU2_SPI2_CS
        MCU_INT_SLAVE
        EN_DSP_VDD18
        EN_N4V
        UMOD_SPI_RST
        EN_DSP_VDDA
        EN_5V_RX
        EN_5V_TX
        EN_15V
        EN_DSP_VDDA12
        ICR_SD_N
        MC_AGC_SEL
        EN_DSP_VDDM
        EN_DSP_VDD
        EN_4V_DRV 
    '''.split()

    def __init__(self, broker, id):
        self._b = broker
        self._id = self.IDS.index(id)
        self._valid = False
        self._state = False

    def __str__(self):
        return str( {self.IDS[self._id]:self.state})

    @property
    def id(self):
        return self.IDS[self._id]

    @property
    def valid(self):
        return self._valid

    @property
    def state(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f02)
        while self._b.ddb_cip():
            pass
        if 2 == self._b.mdio_read(0x9c01):
            self._valid = True
            self._state = self._b.mdio_read(0x9c03)
        else:
            self._valid = False
        return self._state

    @state.setter
    def state(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f03)
        while self._b.ddb_cip():
            pass
