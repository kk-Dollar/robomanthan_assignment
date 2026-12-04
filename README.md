# Finger-count motor speed control

A laptop webcam watches my hand. The number of raised fingers sets the speed of a DC motor, sent wirelessly to an ESP32 over WiFi (UDP). 5 fingers is full speed, fewer fingers is slower, and a fist stops the motor.

Demo video: [media/demo.mp4](media/demo.mp4) (screen recording, with the motor in the top-right corner)



https://github.com/user-attachments/assets/3d8f3a99-2e8b-43a6-a9e5-3f7c3e3a3e39



![Hardware setup](media/setup.jpg)

## How it works

```
webcam -> MediaPipe Hands -> count fingers -> debounce -> UDP ----WiFi----> ESP32 -> PWM -> TB6612FNG -> motor
                                                                             |
                                                          no packet for 500 ms -> stop
```

**Laptop (`vision/hand_control.py`)**
1. Grab a frame with OpenCV and mirror it.
2. MediaPipe Hands finds 21 landmarks on the hand.
3. Count the raised fingers:
   - index to pinky: the finger is up if the tip is above its PIP joint (`tip.y < pip.y`; y grows downwards in the image)
   - thumb: it folds sideways, so its tip is compared with its IP joint on x. The direction depends on which hand it is (Left/Right from MediaPipe).
4. Debounce: a new count is accepted only after it has been the same for 5 frames in a row.
5. Send the stable count (one character, `"0"` to `"5"`) to the ESP32 over UDP, every frame.

**ESP32 (`firmware/src/main.cpp`)**
1. Join WiFi and listen on UDP port 4210.
2. Accept only packets that are exactly one character between `0` and `5`. Anything else is ignored.
3. Look up the speed for that count and set the PWM duty on the TB6612.
4. Failsafe: if no valid packet arrives for 500 ms, stop the motor.

## Hardware

- ESP32 dev board (ESP32-WROOM-32)
- TB6612FNG motor driver
- Small DC toy motor (3-6 V)
- Battery pack with a buck module set to 5 V (motor supply)
- Laptop with webcam
- Breadboard and jumper wires

### Wiring

| TB6612FNG | Connected to |
|-----------|--------------|
| VCC  | ESP32 3.3V |
| VM   | Buck output + (5 V) |
| GND  | Buck output - **and** ESP32 GND (common ground) |
| STBY | GPIO 33 |
| AIN1 | GPIO 26 |
| AIN2 | GPIO 27 |
| PWMA | GPIO 25 |
| AO1, AO2 | Motor |

The ESP32 is powered from the laptop over USB. The buck module only powers the motor. All grounds are connected together.

## Speed map

| Fingers | 0 | 1 | 2 | 3 | 4 | 5 |
|---------|---|---|---|---|---|---|
| Speed   | 0% | 40% | 50% | 60% | 80% | 100% |

I tested the motor with a PWM sweep first. Below about 40% it only hums and does not start from rest, so 1 finger starts at 40% instead of 20%. 3 fingers is still 60%, as asked in the task. The table is `SPEED_PERCENT` in `main.cpp` (and `SPEED` in `hand_control.py` for the on-screen text).

## How to run

**1. Laptop side**
```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r vision/requirements.txt
```
`mediapipe` is pinned to 0.10.14 because newer versions removed the `mp.solutions.hands` API used here.

**2. ESP32 firmware** (PlatformIO)
```bash
cp firmware/include/secrets.example.h firmware/include/secrets.h
# edit secrets.h with your WiFi name and password (2.4 GHz network)
cd firmware
pio run -t upload
pio device monitor        # shows the ESP32's IP address
```

**3. Run**
- Put the IP printed by the ESP32 into `ESP_IP` in `vision/hand_control.py`.
- The laptop and the ESP32 must be on the same network (I used a phone hotspot).
```bash
python vision/hand_control.py
```
Show your palm to the camera. Press `q` to quit (the motor stops by itself).

`vision/udp_test_sender.py` sends typed numbers to the ESP32. I used it to test the WiFi link before connecting the camera.

## Design choices

**MediaPipe for hand detection.** It gives 21 landmarks per hand and works in real time on a laptop CPU. A pure OpenCV approach (skin colour + contours) depends a lot on lighting and background.

**UDP instead of TCP/HTTP.** The count is sent about 30 times a second. If a packet is lost, the next one arrives about 33 ms later anyway. TCP would resend the old packet and make the newer ones wait behind it, so the motor would react late. For live control, fresh data is more useful than guaranteed old data.

**Debounce (5 frames).** The raw count sometimes flickers for one frame when the hand moves. Without debounce the motor would jerk. 5 frames at about 30 fps adds roughly 170 ms of delay, which still feels responsive.

**Heartbeat and 500 ms failsafe.** The laptop sends the count every frame even when it has not changed, so the ESP32 always knows the laptop is alive. UDP does not tell you when the other side is gone. If the Python program crashes or WiFi drops, packets stop and the ESP32 stops the motor after 500 ms instead of running at its last speed forever. Tested by quitting the program while the motor was at full speed: it stops within about half a second.

**Validation on the ESP32.** The ESP32 decides the motor speed, not the laptop. It only accepts `0` to `5`, so a corrupted or unexpected packet can never become a strange speed.

**20 kHz PWM, 8-bit.** At lower PWM frequencies the motor makes an audible whine. 20 kHz is above hearing range. 8-bit gives duty values 0 to 255.

**WiFi sleep disabled.** During testing some UDP packets were dropped. The cause was the ESP32's WiFi power saving (modem sleep). `WiFi.setSleep(false)` fixed it and also lowers latency.

**Separate supplies, common ground.** I first powered the ESP32 and the motor from the same 5 V buck. The ESP32 kept resetting (brownout) when WiFi was transmitting, and having USB and the buck on the same 5 V rail also made the USB serial chip stop responding. The final setup powers the ESP32 from USB and the motor from the buck, with the grounds connected so the PWM and direction signals have a common reference.

## Limitations

- The palm has to face the camera with fingers pointing up. A sideways or back-facing hand gives wrong counts.
- One hand at a time.
- Needs reasonable lighting.
- The ESP32 IP is hard-coded in the Python script. A hotspot can give a different IP after a restart.
- The motor only runs in one direction.
