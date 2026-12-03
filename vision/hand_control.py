import sys

import cv2
import mediapipe as mp

cap = cv2.VideoCapture(0)  # Open default camera (/dev/video0)

if not cap.isOpened():
    print("Error: Could not open camera.")
    sys.exit(1)

while True:
    ok, frame = cap.read()
    if not ok:
        print("Error: Frame grab failed.")
        break
    frame = cv2.flip(frame, 1)  # mirror image
    cv2.imshow('Camera Feed', frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):  # Press 'q' to quit
        break

cap.release()
cv2.destroyAllWindows()
