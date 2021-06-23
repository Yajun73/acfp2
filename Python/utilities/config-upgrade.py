import sys
sys.path.append('..')
import argparse

from chameleon.broker import Broker
from chameleon.configuration import Configuration

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Chameleon Configuration Upgrade Tool')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM19',
                        help='COM Port name of host EVB')
    arguments = parser.parse_args()

    b = Broker()
    b.port = arguments.port

    cfg = Configuration(b)
    cfg.loadAll()
    to_save = False

    if 0xffffffff == cfg.config['Common']['crc32_common']:
        print('WARNING: old simple configuration table not supported!')
        sys.exit(-1)

    if 0xffffffff == cfg.config['100G-QPSK']['crc32_other']:
        print('Dual mode configuration table.')
        print('Copy 200G-QPSK to 100G-QPSK', end='', flush=True)
        cfg.config['100G-QPSK'] = cfg.config['200G-QPSK'].copy()
        print('.done')
        to_save = True

    if 0xffffffff == cfg.config['400G-16QAM']['crc32_other']:
        print('Copy 200G-16QAM-PS to 400G-16QAM', end='', flush=True)
        cfg.config['400G-16QAM'] = cfg.config['16QAM-PS'].copy()  # 200G-16QAM-PS
        print('.done')
        to_save = True

    if 0xffffffff == cfg.config['400ZR']['crc32_other']:
        print('Load default parameters for 400ZR', end='', flush=True)
        cfg.loadDefaultZR()
        print('.done')
        to_save = True

    if 0xffffffff == cfg.config['200G-16QAM']['crc32_other']:
        print('Load default parameters for 200G-16QAM', end='', flush=True)
        cfg.loadDefault200G_16QAM()
        print('.done')
        to_save = True

    if to_save:
        print('Save configuration tables.')
        cfg.saveAll()



