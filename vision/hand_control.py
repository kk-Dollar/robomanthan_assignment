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


cap =cv2.VideoCapture(0)  # Open default camera (/dev/video0)

if not cap.isOpened():
    print("Error: Could not open camera.")
    sys.exit(1)

mp_hands = mp.solutions.hands
mp_draw = mp.solutions.drawing_utils
hands = mp_hands.Hands(max_num_hands=1, min_detection_confidence=0.7)

while True:
    ok, frame = cap.read()
    if not ok:
        print("Error: Frame grab failed.")
        break
    frame = cv2.flip(frame, 1)  # mirror image
    rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    results = hands.process(rgb_frame)

    if results.multi_hand_landmarks:
        for hand_landmarks in results.multi_hand_landmarks:
            mp_draw.draw_landmarks(frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
            label = results.multi_handedness[0].classification[0].label  # "Right" / "Left"
            count = count_fingers(hand_landmarks, label)
            cv2.putText(frame, f"{label}: {count}", (30, 80),
                        cv2.FONT_HERSHEY_SIMPLEX, 2, (0, 255, 0), 3)

    cv2.imshow('Camera Feed', frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):  # Press 'q' to quit
        break

hands.close()
cap.release()
cv2.destroyAllWindows()
