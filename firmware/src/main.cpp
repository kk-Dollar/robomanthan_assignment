#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include <WiFiUdp.h>

WiFiUDP udp;
const int PORT=4210;
const int PIN_PWMA = 25, PIN_AIN1 = 26, PIN_AIN2 = 27, PIN_STBY = 33;
const int PWM_CHANNEL = 0, PWM_FREQ = 20000, PWM_BITS = 8;

void setup() {
  Serial.begin(115200);
  delay(1000);  

  pinMode(PIN_AIN1, OUTPUT);
  pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_STBY, OUTPUT);
  digitalWrite(PIN_AIN1, HIGH);  // AIN1 HIGH + AIN2 LOW = forward
  digitalWrite(PIN_AIN2, LOW);
  digitalWrite(PIN_STBY, HIGH);  // wake the driver

  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_BITS);
  ledcAttachPin(PIN_PWMA, PWM_CHANNEL);
  ledcWrite(PWM_CHANNEL, 0);  // start stopped

  // Temporary speed sweep test (remove after testing)
  for (int percent = 0; percent <= 100; percent += 20) {
    int duty = percent * 255 / 100;  // multiply first: 20 / 100 would be 0 in integer maths
    ledcWrite(PWM_CHANNEL, duty);
    Serial.printf("Speed %d%% (duty %d)\n", percent, duty);
    delay(2000);
  }
  ledcWrite(PWM_CHANNEL, 0);
  Serial.println("Sweep done, motor stopped");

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
      Serial.printf("Received count: %d\n", count);
    } else {
      Serial.printf("Ignored invalid packet: \"%s\"\n", buf);
    }
  }
}

