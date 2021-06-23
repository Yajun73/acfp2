from canopus.evk.canopus_evk import Canopus_Evk

evk_master = Canopus_Evk("localhost:7001", 1).evk(type = 'leopard')

evk_master.board_information()
evk_master.set_device_context(1) # switch FPGA to crossover mode (J107)

evk_master.startup() # just used to handle reset 

#evk_master.canopus_on_board_spi_communication(source=0)

chip = evk_master.chips[0]

#chip.load_and_boot_fw()
chip.load_and_boot_fw(fw_image_path=r"C:\lab\canopus_dv_A\USERS\flash_image_normal_v0_1_0_0_N.bin")

address_to_check = 0x800002c4
value_to_check = 0xDEADBEEF

evk_master.dut.register_write(address_to_check, value_to_check)
reg_value = evk_master.dut.register_read(address_to_check)
print hex(reg_value)


from random import randint
data_to_send =[randint(0, 255) for _ in range(504)]  # values must be between 0-255 (8 bits)
data2 =  chip.api.Echo(data_to_send)['data']
print data2
print data_to_send

if  data_to_send == data2:
    print "ok"

