#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>

// Firebase helpers
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

// WiFi Credentials
#define WIFI_SSID "safewomen"
#define WIFI_PASSWORD "12345678"

// Hardware Pins
#define BUZZER D5
#define BUTTON_PIN D2

// Firebase Credentials
#define DATABASE_URL "safe-women-4a825-default-rtdb.asia-southeast1.firebasedatabase.app"
#define DATABASE_SECRET "KBbBvTi6ksBOkXOAybe7ZvU6lpRafWCj8nfh0feX"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

int lastButtonState = HIGH;

//--------------------------------------------------
// Connect WiFi with timeout
//--------------------------------------------------
void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED)
    return;

  Serial.println("\nConnecting to WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 10000) {
    Serial.print(".");
    delay(300);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi Connection Failed!");
  }
}

//--------------------------------------------------
// Siren Function
//--------------------------------------------------
void runSirenUntilCleared() {

  Serial.println("Siren Started");

  unsigned long lastFirebaseCheck = 0;

  while (true) {

    // Reconnect WiFi if needed
    if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
    }

    // Check Firebase every 2 seconds
    if (millis() - lastFirebaseCheck >= 2000) {

      lastFirebaseCheck = millis();

      if (WiFi.status() == WL_CONNECTED && Firebase.ready()) {

        if (Firebase.RTDB.getBool(&fbdo, "/safety/isTriggered")) {

          bool status = fbdo.boolData();

          Serial.print("Firebase Status: ");
          Serial.println(status);

          if (!status) {
            Serial.println("Alert Cleared");
            break;
          }

        } else {
          Serial.print("Firebase Read Failed: ");
          Serial.println(fbdo.errorReason());
        }
      }
    }

    // Siren Up
    for (int freq = 600; freq <= 1500; freq += 20) {
      tone(BUZZER, freq);
      delay(10);
    }

    // Siren Down
    for (int freq = 1500; freq >= 600; freq -= 20) {
      tone(BUZZER, freq);
      delay(10);
    }
  }

  noTone(BUZZER);
  Serial.println("Siren Stopped");
}

//--------------------------------------------------
// Setup
//--------------------------------------------------
void setup() {

  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  connectWiFi();

  // Firebase Configuration
  config.database_url = DATABASE_URL;
  config.signer.tokens.legacy_token = DATABASE_SECRET;

  Firebase.reconnectWiFi(true);
  Firebase.begin(&config, &auth);

  Serial.println("System Ready");
}

//--------------------------------------------------
// Main Loop
//--------------------------------------------------
void loop() {

  // Maintain WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  int currentButtonState = digitalRead(BUTTON_PIN);

  if (currentButtonState == LOW && lastButtonState == HIGH) {

    Serial.println("Safety Trigger Activated!");

    bool firebaseUpdated = false;

    if (WiFi.status() == WL_CONNECTED && Firebase.ready()) {

      if (Firebase.RTDB.setBool(
              &fbdo,
              "/safety/isTriggered",
              true)) {

        firebaseUpdated = true;
        Serial.println("Firebase Updated Successfully");
      }
      else {
        Serial.print("Firebase Update Failed: ");
        Serial.println(fbdo.errorReason());
      }
    }

    // Start siren regardless of internet status
    runSirenUntilCleared();

    delay(200);
  }

  lastButtonState = currentButtonState;
}
