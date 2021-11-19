'''
import itla_x99_decode as x99
print(x99.itla_x99_decode(rsp))
'''
import struct 

def itla_x99_decode(rawdata):
    decode_results = {}

    dataformat = int(rawdata[0])            
    if dataformat == 2:
        datastructure = [
            ["L","stateflags"          ,"" ],
            ["f","f1temp"              ,"degC" ],
            ["f","f2temp"              ,"degC" ],
            ["f","siblocktemp"         ,"degC" ],
            ["f","N5Volts"             ,"V" ],
            ["f","demodrealerr"        ,"" ],
            ["f","tmpdebug"            ,"" ],
            ["L","tmpdebugU32"         ,"" ],
            ["f","df1"                 ,"degC" ],
            ["f","df2"                 ,"degC" ],
            ["f","filter1_power"       ,"" ],
            ["f","filter2_power"       ,"" ],
            ["f","sled_current"        ,"mA" ],
            ["f","photodiode_current"  ,"uA" ],
            ["f","sled_temperature"    ,"degC" ],
            ["f","gain_medium_current" ,"mA" ]
        ] 
    elif dataformat == 3 or dataformat == 4: # v3 reports sled_current from control, v4 reports from domain
        datastructure = [
            ["L","stateflags"          ,"" ],
            ["f","f1temp"              ,"degC" ],
            ["f","f2temp"              ,"degC" ],
            ["f","siblocktemp"         ,"degC" ],
            ["f","N5Volts"             ,"V" ],
            ["f","demodrealerr"        ,"" ],
            ["f","tmpdebug"            ,"" ],
            ["L","tmpdebugU32"         ,"" ],
            ["L","tmpdebugU32_2"       ,"" ],
            ["f","df1"                 ,"degC" ],
            ["f","df2"                 ,"degC" ],
            ["f","filter1_power"       ,"W" ],
            ["f","filter2_power"       ,"W" ],
            ["f","sled_current"        ,"mA" ],
            ["f","photodiode_current"  ,"uA" ],
            ["f","sled_temperature"    ,"degC" ],
            ["f","gain_medium_current" ,"mA" ]
        ]
    elif dataformat == 6: # v3 reports sled_current from control, v4 reports from domain
        datastructure = [
            ["L","stateflags"          ,"" ],
            ["f","f1temp"              ,"degC" ],
            ["f","f2temp"              ,"degC" ],
            ["f","siblocktemp"         ,"degC" ],
            ["f","reg22V"              ,"V" ],
            ["f","demodrealerr"        ,"" ],
            ["f","tmpdebug"            ,"" ],
            ["L","tmpdebugU32"         ,"" ],
            ["L","tmpdebugU32_2"       ,"" ],
            ["f","df1"                 ,"degC" ],
            ["f","df2"                 ,"degC" ],
            ["f","filter1_power"       ,"W" ],
            ["f","filter2_power"       ,"W" ],
            ["f","sled_current"        ,"mA" ],
            ["f","photodiode_current"  ,"uA" ],
            ["f","sled_temperature"    ,"degC" ],
            ["f","gain_medium_current" ,"mA" ]
        ]  
    elif dataformat == 7: 
        datastructure = [
            ["L","stateflags"          ,"" ],
            ["f","f1temp"              ,"degC" ],
            ["f","f2temp"              ,"degC" ],
            ["f","siblocktemp"         ,"degC" ],
            ["f","reg22V"              ,"V" ],
            ["f","demodrealerr"        ,"" ],
            ["f","tmpdebug"            ,"" ],
            ["L","tmpdebugU32"         ,"" ],
            ["L","tmpdebugU32_2"       ,"" ],
            ["f","df1"                 ,"degC" ],
            ["f","df2"                 ,"degC" ],
            ["f","filter1_power"       ,"W" ],
            ["f","filter2_power"       ,"W" ],
            ["f","sled_current"        ,"mA" ],
            ["f","photodiode_current"  ,"uA" ],
            ["f","sled_temperature"    ,"degC" ],
            ["f","gain_medium_current" ,"mA" ],
            ["f","sled_current_set"    ,"" ],
            ["f","caseT"               ,"degC" ],
            ["f","Vcc"                 ,"V" ],
        ]                
    else:
        print("x99 Error: unrecognized data format")
        return decode_results

    i = 2
    for vartype,varname,units in datastructure:
        decodeddata = struct.unpack('>' + vartype,rawdata[i:i+4])[0]
        decode_results[varname] = decodeddata
        i += 4

    return decode_results

if __name__ == '__main__':
    sample_rawdata = b'\x07\x50\x02\x00\x8f\xeb\x42\x99\x92\xb0' + \
        b'\x42\xc0\x5c\xe0\x42\x7f\x7f\xd5\x41\xb0\x65\x75\xbb\x40\xda\x90' + \
        b'\x7f\xc0\x00\x00\x00\xbb\xc4\x50\x00\xba\x87\x86\xbb\x37\x00\x00' + \
        b'\xba\x0e\x00\x00\x3c\xda\xa8\x3f\x3d\x3d\xa0\x0e\x3d\x9e\x8e\x6b' + \
        b'\x44\xb0\x01\xd2\x42\x48\x02\x18\x43\x91\xf2\xba\xbe\xcf\x60\xdc' + \
        b'\x41\xd2\x90\x04\x40\x54\x6b\x60'
    decodes = itla_x99_decode(sample_rawdata)
    print(decodes)