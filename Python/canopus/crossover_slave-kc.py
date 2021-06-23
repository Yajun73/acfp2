from canopus.evk.canopus_evk import Canopus_Evk

evk = Canopus_Evk("localhost:7001").evk(type= 'leopard')
evk.startup()

# Switch FPGA to crossover (slave mode) (J108)
evk.canopus_on_board_spi_communication(1)