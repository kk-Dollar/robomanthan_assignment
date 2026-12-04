#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include <WiFiUdp.h>

WiFiUDP udp;
const int PORT=4210;
const int PIN_PWMA = 25, PIN_AIN1 = 26, PIN_AIN2 = 27, PIN_STBY = 33;
const int PWM_CHANNEL = 0, PWM_FREQ = 20000, PWM_BITS = 8;

// Speed for each finger count (index = count). 40% is the lowest speed
// at which this motor reliably starts from rest.
const int SPEED_PERCENT[6] = {0, 40, 50, 60, 80, 100};
const unsigned long FAILSAFE_MS = 500;  // stop if no packet for this long

unsigned long lastPacketMs = 0;
int currentPercent = -1;  // -1 = not set yet, so the first command always applies

void setMotorPercent(int percent) {
  if (percent == currentPercent) return;  // nothing changed
  currentPercent = percent;
  ledcWrite(PWM_CHANNEL, percent * 255 / 100);
  Serial.printf("Motor speed: %d%%\n", percent);
}

void setup() {
  Serial.begin(115200);
  delay(1000);  

  pinMode(PIN_AIN1, OUTPUT);
  pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_STBY, OUTPUT);
  digitalWrite(PIN_AIN1, HIGH);  
  digitalWrite(PIN_AIN2, LOW);
  digitalWrite(PIN_STBY, HIGH);  

  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_BITS);
  ledcAttachPin(PIN_PWMA, PWM_CHANNEL);
  setMotorPercent(0);  // start stopped

  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setSleep(false); //fewer dropped packets
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected, IP: ");
  Serial.println(WiFi.localIP());

  udp.begin(PORT);
  Serial.printf("Listening for UDP on port %d\n", PORT);
}

void loop() {
  int size = udp.parsePacket();  // 0 if nothing arrived (does not wait)
  if (size > 0) {
    char buf[8];
    int len = udp.read(buf, sizeof(buf) - 1);  // leave room for '\0'
    buf[len] = '\0';

    int count = buf[0] - '0';  // '3' -> 3
    if (len == 1 && count >= 0 && count <= 5) {
      lastPacketMs = millis();  // heartbeat: the laptop is alive
      setMotorPercent(SPEED_PERCENT[count]);
    } else {
      Serial.printf("Ignored invalid packet: \"%s\"\n", buf);
    }
  }

  // Failsafe: runs every loop, packet or not
  if (millis() - lastPacketMs > FAILSAFE_MS && currentPercent != 0) {
    Serial.println("FAILSAFE: no packet for 500 ms, stopping motor");
    setMotorPercent(0);
  }
}

