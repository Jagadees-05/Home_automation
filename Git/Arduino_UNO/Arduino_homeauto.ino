#include <SoftwareSerial.h>

#define RX_PIN 10   // UNO receives from ESP32 -> connect ESP32 TX (GPIO17)
#define TX_PIN 11   // Not used

SoftwareSerial espSerial(RX_PIN, TX_PIN);

#define RELAY1 7   // Motor relay connected here

void setup() {
  Serial.begin(115200);    
  espSerial.begin(9600);   // Must match ESP32 Serial2 baud

  pinMode(RELAY1, OUTPUT);

  // Relay module is active LOW (LOW = ON, HIGH = OFF)
  digitalWrite(RELAY1, HIGH);  

  Serial.println("UNO ready - waiting for commands (1 = ON, 2 = OFF)");
}

void loop() {
  if (espSerial.available()) {
    String msg = espSerial.readStringUntil('\n');
    msg.trim();
    if (msg.length() == 0) return;

    Serial.print("From ESP32: ");
    Serial.println(msg);

    if (msg.equals("1")) {
      digitalWrite(RELAY1, LOW);   // Motor ON
      Serial.println("Motor ON");
    } 
    else if (msg.equals("2")) {
      digitalWrite(RELAY1, HIGH);  // Motor OFF
      Serial.println("Motor OFF");
    } 
    else {
      Serial.println("Unknown command");
    }
  }
}
