import socket
import sys

import cv2
import mediapipe as mp


def count_fingers(hand_landmarks, label):
    lm = hand_landmarks.landmark
    count = 0
    if lm[8].y < lm[6].y:
        count += 1
    if lm[12].y < lm[10].y:
        count += 1
    if lm[16].y < lm[14].y:
        count += 1
    if lm[20].y < lm[18].y:
        count += 1
    if label == "Right" and lm[4].x < lm[3].x:
        count += 1
    if label == "Left" and lm[4].x > lm[3].x:
        count += 1
    return count


ESP_IP = "10.201.194.192"  # printed by the ESP32 on its serial monitor
ESP_PORT = 4210
SPEED = [0, 40, 50, 60, 80, 100]  # % per finger count, must match the ESP32 table
N = 5  # frames a new count must stay the same before we accept it

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)  # IPv4 + UDP

cap = cv2.VideoCapture(0)  # Open default camera (/dev/video0)

if not cap.isOpened():
    print("Error: Could not open camera.")
    sys.exit(1)

mp_hands = mp.solutions.hands
mp_draw = mp.solutions.drawing_utils
hands = mp_hands.Hands(max_num_hands=1, min_detection_confidence=0.7)

# Debounce memory (kept between frames)
candidate = 0    # count we are currently watching
same_frames = 0  # how many frames in a row we have seen it
stable = 0       # count we actually send

while True:
    ok, frame = cap.read()
    if not ok:
        print("Error: Frame grab failed.")
        break
    frame = cv2.flip(frame, 1)  # mirror image
    rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    results = hands.process(rgb_frame)

    count = 0  # no hand visible = stop
    if results.multi_hand_landmarks:
        for hand_landmarks in results.multi_hand_landmarks:
            mp_draw.draw_landmarks(frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
            label = results.multi_handedness[0].classification[0].label  # "Right" / "Left"
            count = count_fingers(hand_landmarks, label)

    # Debounce: accept a new count only after N identical frames
    if count == candidate:
        same_frames += 1
    else:
        candidate = count
        same_frames = 1
    if same_frames >= N:
        stable = candidate

    # Send every frame, even if unchanged: it is also the heartbeat for the failsafe
    try:
        sock.sendto(str(stable).encode(), (ESP_IP, ESP_PORT))
    except OSError as e:
        print("Send failed:", e)  # e.g. WiFi dropped; the ESP32 failsafe stops the motor

    cv2.putText(frame, f"raw {count}  stable {stable}", (30, 60),
                cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 255, 0), 3)
    cv2.putText(frame, f"speed {SPEED[stable]}%", (30, 110),
                cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 255, 255), 3)

    cv2.imshow('Camera Feed', frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):  # Press 'q' to quit
        break

hands.close()
cap.release()
cv2.destroyAllWindows()
