#include <WiFi.h>
#include <PubSubClient.h>

const char* ssid = "Airel_9842878776";
const char* password = "air88581";
const char* mqtt_server = "broker.emqx.io";

WiFiClient espClient;
PubSubClient client(espClient);

// Pins for Serial2
#define RXD2 16   // ESP32 RX (not used for forward-only)
#define TXD2 17   // ESP32 TX -> connect this to UNO SoftwareSerial RX (D10)

void setup_wifi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected, IP: ");
  Serial.println(WiFi.localIP());
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  Serial.print("MQTT [");
  Serial.print(topic);
  Serial.print("] -> ");
  Serial.println(msg);

  // Forward exact payload to UNO via Serial2 (with newline)
  Serial2.println(msg);
}

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    Serial.print("Attempting MQTT connection...");
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe("home/led");
      client.subscribe("home/motor");
      Serial.println("Subscribed to topics: home/led, home/motor");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(", retry in 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);                       // debug to PC
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2); // comms to UNO (TXD2 -> UNO RX_PIN)
  setup_wifi();

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();
}
