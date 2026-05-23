/*
 * Jax the Robot — Motor Controller
 *
 * Runs on Arduino Uno R3 with MH 4-way servo shield (L293D).
 * Reads newline-terminated JSON commands from USB Serial (115200 baud)
 * and drives the four DC motors via the AFMotor library.
 *
 * Command format:
 *   {"cmd":"move","left":200,"right":200}   forward
 *   {"cmd":"move","left":-200,"right":200}  spin left
 *   {"cmd":"stop"}                          stop all motors
 *
 * Speed range: -255 (full reverse) to 255 (full forward).
 *
 * Requires: AFMotor library (Adafruit Motor Shield v1)
 *   Install via Arduino Library Manager: search "Adafruit Motor Shield"
 */

#include <AFMotor.h>

// Motor port assignments — adjust to match your physical wiring
AF_DCMotor frontLeft(1);
AF_DCMotor frontRight(2);
AF_DCMotor rearLeft(3);
AF_DCMotor rearRight(4);

String inputBuffer = "";

void setup() {
  Serial.begin(115200);
  stopAll();
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      handleCommand(inputBuffer);
      inputBuffer = "";
    } else {
      inputBuffer += c;
    }
  }
}

void handleCommand(String raw) {
  raw.trim();
  if (raw.length() == 0) return;

  if (raw.indexOf("\"cmd\":\"stop\"") >= 0) {
    stopAll();
    Serial.println("{\"ok\":true,\"cmd\":\"stop\"}");
    return;
  }

  if (raw.indexOf("\"cmd\":\"move\"") >= 0) {
    int leftSpeed  = parseIntField(raw, "left");
    int rightSpeed = parseIntField(raw, "right");
    setLeft(leftSpeed);
    setRight(rightSpeed);
    Serial.println("{\"ok\":true,\"cmd\":\"move\"}");
    return;
  }

  Serial.println("{\"ok\":false,\"err\":\"unknown command\"}");
}

// Parse a simple integer field from a flat JSON string.
// Works for values like "left":-200 or "right":200.
int parseIntField(const String &json, const String &key) {
  String search = "\"" + key + "\":";
  int idx = json.indexOf(search);
  if (idx < 0) return 0;
  idx += search.length();
  // skip optional space
  while (idx < (int)json.length() && json[idx] == ' ') idx++;
  // collect digits and optional leading minus
  String num = "";
  if (json[idx] == '-') { num += '-'; idx++; }
  while (idx < (int)json.length() && isDigit(json[idx])) {
    num += json[idx++];
  }
  return num.length() > 0 ? num.toInt() : 0;
}

void setLeft(int speed) {
  applyMotor(frontLeft, speed);
  applyMotor(rearLeft, speed);
}

void setRight(int speed) {
  applyMotor(frontRight, speed);
  applyMotor(rearRight, speed);
}

void applyMotor(AF_DCMotor &motor, int speed) {
  speed = constrain(speed, -255, 255);
  if (speed > 0) {
    motor.setSpeed(speed);
    motor.run(FORWARD);
  } else if (speed < 0) {
    motor.setSpeed(-speed);
    motor.run(BACKWARD);
  } else {
    motor.setSpeed(0);
    motor.run(RELEASE);
  }
}

void stopAll() {
  applyMotor(frontLeft,  0);
  applyMotor(frontRight, 0);
  applyMotor(rearLeft,   0);
  applyMotor(rearRight,  0);
}
