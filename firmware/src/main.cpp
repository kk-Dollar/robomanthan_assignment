#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"
#include <WiFiUdp.h>

WiFiUDP udp;
const int PORT=4210;

void setup() {
  Serial.begin(115200);
  delay(1000);  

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

