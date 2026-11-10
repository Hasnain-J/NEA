#include <Adafruit_NeoPixel.h>

const int MOSFET = 22;
const int SERVO = 16;
const int THERMISTOR = 34;
const int LIMIT1 = 39;  // VN
const int LIMIT2 = 36;  // VP

Adafruit_NeoPixel rgb(1, 23, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);

  const int motorPins[] = {4, 13, 14, 27, 26, 25, 33, 32};
  for (int pin : motorPins) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }

  digitalWrite(MOSFET, LOW);
  pinMode(MOSFET, OUTPUT);

  pinMode(LIMIT1, INPUT);  // External 10k pull-up required
  pinMode(LIMIT2, INPUT);  // External 10k pull-up required
  analogReadResolution(12);

  ledcAttach(SERVO, 50, 16);
  ledcWrite(SERVO, 0);

  rgb.begin();
  rgb.clear();
  rgb.show();

  Serial.println("Commands:");
  Serial.println("1=light ON, 0=light OFF");
  Serial.println("a/b/c=servo 1200/1500/1800 microseconds");
  Serial.println("r/g/B=RGB colours, x=RGB OFF");
  Serial.println("s=stop servo pulses and turn lights OFF");
}

void loop() {
  if (Serial.available()) {
    char command = Serial.read();

    switch (command) {
      case '1': digitalWrite(MOSFET, HIGH); break;
      case '0': digitalWrite(MOSFET, LOW); break;

      case 'a': ledcWrite(SERVO, 3932); break;
      case 'b': ledcWrite(SERVO, 4915); break;
      case 'c': ledcWrite(SERVO, 5898); break;

      case 'r': rgb.setPixelColor(0, 30, 0, 0); break;
      case 'g': rgb.setPixelColor(0, 0, 30, 0); break;
      case 'B': rgb.setPixelColor(0, 0, 0, 30); break;
      case 'x': rgb.clear(); break;

      case 's':
        digitalWrite(MOSFET, LOW);
        ledcWrite(SERVO, 0);
        rgb.clear();
        break;
    }
    rgb.show();
  }

  static unsigned long lastReading = 0;
  if (millis() - lastReading >= 1000) {
    lastReading = millis();

    Serial.print("Thermistor raw: ");
    Serial.print(analogRead(THERMISTOR));
    Serial.print(" | VN: ");
    Serial.print(digitalRead(LIMIT1));
    Serial.print(" | VP: ");
    Serial.println(digitalRead(LIMIT2));
  }
}