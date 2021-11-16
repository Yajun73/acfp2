
import sys
import time

from broker import Broker
from Upgrade import Upgrade

b = Broker()
upgrade = Upgrade(b)



def Start():
    status = upgrade.start()                
    if status != 'Success!':    
        print('start failed:', status)
        sys.exit(0)
    print('start Success')

def Download(Path):
    status = upgrade.download(Path)    
    if status != 'Success!':
        print('download failed:', status)
        sys.exit(0)
    print('download Success!')

def Complete():
    status = upgrade.complete()
    if status != 'Success!':
        print('complete failed:', status)
        sys.exit(0)
    print('complete Success!')

def Run():
    current_image = upgrade.ReadCurrentImage()
    if current_image == 'A':
        run_image = 'B'
    else:
        run_image = 'A'

    status = upgrade.run() # run another image
    if status != 'Success!':
        print("run {} failed".format(run_image))
        sys.exit(0)
    print("run {} Success!".format(run_image))
    return run_image

def Commit(run_image):
    status = upgrade.commit(run_image)
    if status != 'Success!':
        print('commit failed:', run_image)
        sys.exit(0)
    print('commit Success!', run_image)

epoch = time.time()

FW_Path = "Release-FW_01010103.bin"
Start()
Download(FW_Path)
Complete()
run_image = Run()
Commit(run_image)
print('Upgrade done, time: {:.3f} s'.format(time.time() - epoch))










