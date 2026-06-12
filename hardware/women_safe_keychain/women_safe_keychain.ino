#define BUZZER 9

void setup() {
  pinMode(BUZZER, OUTPUT);
}

void policeSiren10Sec() {
  unsigned long startTime = millis();

  while (millis() - startTime < 10000) {

    // Slow sweep up
    for (int freq = 400; freq <= 1300; freq += 5) {
      tone(BUZZER, freq);
      delay(8);

      if (millis() - startTime >= 10000) {
        noTone(BUZZER);
        return;
      }
    }

    // Quick drop
    for (int freq = 1300; freq >= 500; freq -= 20) {
      tone(BUZZER, freq);
      delay(4);

      if (millis() - startTime >= 10000) {
        noTone(BUZZER);
        return;
      }
    }
  }

  noTone(BUZZER);
}

void loop() {
  policeSiren10Sec();
  delay(5000);
}
