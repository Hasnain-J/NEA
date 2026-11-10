const int STEP_PIN = 13;
const int DIR_PIN = 14;

void moveMotor(bool direction) {
  digitalWrite(DIR_PIN, direction);
  delay(10);

  for (int i = 0; i < 100; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delay(25);
    digitalWrite(STEP_PIN, LOW);
    delay(25);
  }
}

void setup() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(STEP_PIN, LOW);
  delay(3000);
}

void loop() {
  moveMotor(HIGH);
  delay(2000);

  moveMotor(LOW);
  delay(2000);
}