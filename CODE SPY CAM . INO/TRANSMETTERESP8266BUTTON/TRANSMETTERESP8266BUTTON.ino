#include <ESP8266WiFi.h>
#include <espnow.h>

// Button pins
#define B1 5    // D1
#define B2 13   // D7
#define B3 14   // D5
#define B4 12   // D6

// Receiver MAC Address (replace with your receiver’s MAC)
uint8_t receiverMAC[] = {0x08, 0xF9, 0xE0, 0x6C, 0x25, 0xB6};

struct Command {
  int action;
};

Command cmd;

void sendCommand(int action) {
  cmd.action = action;
  esp_now_send(receiverMAC, (uint8_t *) &cmd, sizeof(cmd));
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  pinMode(B1, INPUT_PULLUP);
  pinMode(B2, INPUT_PULLUP);
  pinMode(B3, INPUT_PULLUP);
  pinMode(B4, INPUT_PULLUP);

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW init failed!");
    return;
  }
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
}

void loop() {
  if (digitalRead(B1) == LOW) sendCommand(1); // Forward
  else if (digitalRead(B2) == LOW) sendCommand(2); // Backward
  else if (digitalRead(B3) == LOW) sendCommand(3); // Left
  else if (digitalRead(B4) == LOW) sendCommand(4); // Right
  else sendCommand(0); // Stop
}
