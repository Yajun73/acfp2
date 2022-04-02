'''
usage:
FCR:
python upload-fw.py -b fcr_cycle_1.bin --type 0x27 --size 0x80 --cycle 1 -p COM3
python upload-fw.py --show fcr_cycle_1.bin --type 0x27 -p COM3

ADC:
python upload-fw.py -b adc_cycle_1.bin --type 0x17 --size 0x80 --cycle 1 -p COM3
python upload-fw.py --show adc_cycle_1.bin --type 0x17 -p COM3

'''
import sys
import argparse
import time

sys.path.append("..")

from chameleon.broker import Broker
from chameleon.upload import Upload
from chameleon.star2 import FcrDu, AdcDu, SIGNAL_SOURCE__ADC_OUTPUT, SIGNAL_SOURCE__FCR_OUTPUT

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Master MCU Firmware upload Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM19',
                        help='COM Port name of host EVB')
    parser.add_argument('-b',
                        '--binary',
                        action='store',
                        default=False,
                        help='upload data filename.')
    parser.add_argument('--type',
                        action='store',
                        default=0x27,
                        help='upload type, 0x17:ADC, 0x27: FCR.')
    parser.add_argument('--size',
                        action='store',
                        default=0x80,
                        help='max upload block size')
    parser.add_argument('--cycle',
                        action='store',
                        default=0x1,
                        help='max upload block size,max:0xff')
    parser.add_argument('--show',
                        action='store',
                        default=False,
                        help='input data filename.')

    arguments = parser.parse_args()
    broker = Broker()
    broker.port = arguments.port
    upload = Upload(broker)

    epoch = time.time()
    if arguments.binary:
        if not arguments.size:
            raise ValueError("invalid size")

        if not arguments.type:
            raise ValueError("invalid type")

        if isinstance(arguments.size, str):
            upload_block_size = int(arguments.size, 16)
        else:
            upload_block_size = arguments.size

        if isinstance(arguments.type, str):
            upload_type = int(arguments.type, 16)  # 0x27 -> constellation
        else:
            upload_type = arguments.type

        if isinstance(arguments.cycle, str):
            upload_cycle = int(arguments.cycle, 16)
        else:
            upload_cycle = arguments.cycle

        print("file=", arguments.binary, "type=", hex(upload_type), 'size=', hex(upload_block_size), 'cycle=',
              hex(upload_cycle))

        broker.mdio_write(0x9044, upload_cycle)
        time.sleep(1)
        status = upload.start(upload_block_size, upload_type)
        if status != 'Success!':
            print('start failed:', status)
            sys.exit(0)
        print('start Success')

        status = upload.upload(arguments.binary)
        if status != 'Success!':
            print('upload failed:', status)
            sys.exit(0)
        print('upload Success!')

        upload.abort()

    if arguments.show:
        if not arguments.type:
            raise ValueError("invalid type")

        if isinstance(arguments.type, str):
            upload_type = int(arguments.type, 16)
        else:
            upload_type = arguments.type

        signal_source = (upload_type >> 4) & 0xf
        source_type = upload_type & 0xF
        if source_type == Upload.UPLOAD_SRC_TYPE_DSP_DU:
            if signal_source == SIGNAL_SOURCE__FCR_OUTPUT:
                obj = FcrDu(broker)
            elif signal_source == SIGNAL_SOURCE__ADC_OUTPUT:
                obj = AdcDu(broker)
            else:
                print('invalid signal_source', signal_source)
                sys.exit(0)

            obj.get_data_from_file(arguments.show)
            obj.show()
        else:
            print('invalid upload type', source_type)

    print('done, time: {:.3f} s'.format(time.time() - epoch))
