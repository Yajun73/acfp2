import cv2
import time

cv2.namedWindow("Image") 
cap = cv2.VideoCapture(0) 
 
while(cap.isOpened()): 
	ret,img = cap.read()
	if ret == True:       
		cv2.imshow('Image',img)
		
		time.sleep(3)
		cv2.imwrite('test' + str(time.time()) +'.jpg',img)
		
		k = cv2.waitKey(100)
		if k == ord('q') or k == ord('Q'):
			# cv2.imwrite('test.jpg',img)
			break


cap.release()  
cv2.waitKey(0)
cv2.destroyAllWindow()