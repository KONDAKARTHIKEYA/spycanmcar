#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Servo.h>

// ---------------- Pin Mapping ----------------
// Motors
#define M1A 5   // D1 (GPIO5)
#define M1B 4   // D2 (GPIO4)
#define M2A 0   // D3 (GPIO0) ⚠ boot pin
#define M2B 2   // D4 (GPIO2) ⚠ boot pin

// Servos
#define SERVO1_PIN 13 // D7 (GPIO13)
#define SERVO2_PIN 14 // D5 (GPIO14)

Servo servo1;
Servo servo2;

// Servo positions
int servo1Pos = 90;
int servo2Pos = 90;

// Motor stages
int forwardStage = 0;   // 0=stop, 1=90, 2=180
int backwardStage = 0;
int leftStage = 0;
int rightStage = 0;

// ESP-NOW struct
struct Command {
  int action;
};

Command cmd;

// ---------------- Helpers ----------------
void stopMotors() {
  digitalWrite(M1A, LOW);
  digitalWrite(M1B, LOW);
  digitalWrite(M2A, LOW);
  digitalWrite(M2B, LOW);
}

int nextStage(int current, bool up) {
  if (up) {
    if (current == 0) return 1;
    if (current == 1) return 2;
    return 2; // already max
  } else {
    if (current == 2) return 1;
    if (current == 1) return 0;
    return 0; // already min
  }
}

// ---------------- ESP-NOW Data Handler ----------------
void onDataRecv(uint8_t * mac, uint8_t *incomingData, uint8_t len) {
  memcpy(&cmd, incomingData, sizeof(cmd));

  switch (cmd.action) {
    case 1: // Forward step
      forwardStage = nextStage(forwardStage, true);
      backwardStage = 0; // reset opposite
      break;

    case 2: // Backward step
      backwardStage = nextStage(backwardStage, true);
      forwardStage = 0;
      break;

    case 3: // Left step
      leftStage = nextStage(leftStage, true);
      rightStage = 0;
      break;

    case 4: // Right step
      rightStage = nextStage(rightStage, true);
      leftStage = 0;
      break;

    case 5: // Servo1 Up
      servo1Pos = nextStage(servo1Pos / 90, true) * 90;
      servo1.write(servo1Pos);
      break;

    case 6: // Servo1 Down
      servo1Pos = nextStage(servo1Pos / 90, false) * 90;
      servo1.write(servo1Pos);
      break;

    case 7: // Servo2 Left
      servo2Pos = nextStage(servo2Pos / 90, true) * 90;
      servo2.write(servo2Pos);
      break;

    case 8: // Servo2 Right
      servo2Pos = nextStage(servo2Pos / 90, false) * 90;
      servo2.write(servo2Pos);
      break;

    default:
      break;
  }

  // --- Apply motor stage outputs ---
  stopMotors();

  if (forwardStage > 0) {
    digitalWrite(M1A, HIGH);
    digitalWrite(M2A, HIGH);
  } else if (backwardStage > 0) {
    digitalWrite(M1B, HIGH);
    digitalWrite(M2B, HIGH);
  } else if (leftStage > 0) {
    digitalWrite(M1A, HIGH);
    digitalWrite(M2B, HIGH);
  } else if (rightStage > 0) {
    digitalWrite(M1B, HIGH);
    digitalWrite(M2A, HIGH);
  }
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  Serial.println("Receiver Ready");

  WiFi.mode(WIFI_STA);

  pinMode(M1A, OUTPUT);
  pinMode(M1B, OUTPUT);
  pinMode(M2A, OUTPUT);
  pinMode(M2B, OUTPUT);
  stopMotors();

  // Attach servos at center
  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);
  servo1.write(servo1Pos);
  servo2.write(servo2Pos);

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW Init Failed!");
    return;
  }
  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onDataRecv);
}

// ---------------- Loop ----------------
void loop() {
  // All logic handled in onDataRecv
}
