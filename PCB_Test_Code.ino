#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>

constexpr uint8_t RGB_PIN = 33;
constexpr uint16_t RGB_PIXELS = 1;  // Change to your RGB strip's LED count.
constexpr uint8_t LIGHT_PIN = 32;
constexpr uint8_t SERVO_PIN = 25;

constexpr uint8_t THERMISTOR_PIN = 36;  // VP
constexpr uint8_t LIMIT_1_PIN = 39;     // VN
constexpr uint8_t LIMIT_2_PIN = 34;

constexpr uint32_t STEP_HALF_PERIOD_US = 10000;
constexpr uint32_t SENSOR_INTERVAL_MS = 1000;

struct Motor {
  uint8_t stepPin;
  uint8_t dirPin;
  uint8_t clockwiseLevel;
  bool running = false;
  bool stepHigh = false;
  uint32_t lastEdgeUs = 0;
};

Motor motors[] = {
  {23, 22, HIGH},  // Motor 1
  {21, 19, HIGH},  // Motor 2
  {18, 17, HIGH},  // Motor 3
  {16,  4, HIGH},  // Motor 4
  {13, 14, HIGH},  // Motor 5
  {27, 26, HIGH}   // Motor 6
};

Adafruit_NeoPixel rgb(RGB_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);
bool servoAttached = false;

void stopMotor(Motor &motor) {
  motor.running = false;
  motor.stepHigh = false;
  digitalWrite(motor.stepPin, LOW);
}

void startMotor(Motor &motor) {
  if (motor.running) return;

  digitalWrite(motor.dirPin, motor.clockwiseLevel);
  motor.lastEdgeUs = micros();
  motor.running = true;
}

void updateMotors() {
  const uint32_t now = micros();

  for (Motor &motor : motors) {
    if (!motor.running || now - motor.lastEdgeUs < STEP_HALF_PERIOD_US) {
      continue;
    }

    motor.lastEdgeUs = now;
    motor.stepHigh = !motor.stepHigh;
    digitalWrite(motor.stepPin, motor.stepHigh ? HIGH : LOW);
  }
}

void printSensors() {
  static uint32_t lastPrintMs = 0;
  const uint32_t now = millis();

  if (now - lastPrintMs < SENSOR_INTERVAL_MS) return;
  lastPrintMs = now;

  Serial.printf("Thermistor raw: %d | Limit 1: %d | Limit 2: %d\n",
                analogRead(THERMISTOR_PIN),
                digitalRead(LIMIT_1_PIN),
                digitalRead(LIMIT_2_PIN));
}

void setRgb(uint8_t red, uint8_t green, uint8_t blue) {
  rgb.fill(rgb.Color(red, green, blue));
  rgb.show();
}

void setServo(uint16_t pulseUs) {
  if (!servoAttached) {
    servoAttached = ledcAttach(SERVO_PIN, 50, 16);
    if (!servoAttached) {
      Serial.println("Could not start servo PWM");
      return;
    }
  }

  const uint32_t duty = (uint32_t(pulseUs) * 65536UL) / 20000UL;
  ledcWrite(SERVO_PIN, duty);
  Serial.printf("Servo set to %u us\n", unsigned(pulseUs));
}

void runCommand(const char *command) {
  const size_t length = strlen(command);

  if (command[0] >= '1' && command[0] <= '6') {
    const int index = command[0] - '1';

    if (length == 1) {
      startMotor(motors[index]);
      Serial.printf("Motor %d started\n", index + 1);
      return;
    }

    if (length == 2 && command[1] == '0') {
      stopMotor(motors[index]);
      Serial.printf("Motor %d stopped\n", index + 1);
      return;
    }
  }

  if (strcmp(command, "stop") == 0) {
    for (Motor &motor : motors) stopMotor(motor);
    Serial.println("All motors stopped");
  } else if (strcmp(command, "r") == 0) {
    setRgb(64, 0, 0);
  } else if (strcmp(command, "g") == 0) {
    setRgb(0, 64, 0);
  } else if (strcmp(command, "b") == 0) {
    setRgb(0, 0, 64);
  } else if (strcmp(command, "x") == 0) {
    setRgb(0, 0, 0);
  } else if (strcmp(command, "on") == 0) {
    digitalWrite(LIGHT_PIN, HIGH);
  } else if (strcmp(command, "off") == 0) {
    digitalWrite(LIGHT_PIN, LOW);
  } else if (strcmp(command, "q") == 0) {
    setServo(1200);
  } else if (strcmp(command, "servo r") == 0) {
    setServo(1500);
  } else if (strcmp(command, "s") == 0) {
    setServo(1800);
  } else {
    Serial.println("Unknown command");
  }
}

void setup() {
  Serial.begin(115200);

  for (Motor &motor : motors) {
    pinMode(motor.stepPin, OUTPUT);
    pinMode(motor.dirPin, OUTPUT);
    stopMotor(motor);
    digitalWrite(motor.dirPin, motor.clockwiseLevel);
  }

  // The limit inputs use the PCB's external 10 kΩ pull-ups.
  pinMode(LIMIT_1_PIN, INPUT);
  pinMode(LIMIT_2_PIN, INPUT);
  pinMode(THERMISTOR_PIN, INPUT);

  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);

  rgb.begin();
  setRgb(0, 0, 0);

  Serial.println("PCB test ready. Send one command per line.");
}

void loop() {
  updateMotors();
  printSensors();

  if (!Serial.available()) return;

  static char command[16];
  static size_t length = 0;
  static bool tooLong = false;
  const char input = char(Serial.read());

  if (input == '\n' || input == '\r') {
    if (tooLong) {
      Serial.println("Command too long");
    } else if (length > 0) {
      command[length] = '\0';
      runCommand(command);
    }
    length = 0;
    tooLong = false;
  } else if (length < sizeof(command) - 1) {
    command[length++] = input;
  } else {
    tooLong = true;
  }
}