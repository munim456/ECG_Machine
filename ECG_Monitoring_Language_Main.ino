#include <WiFi.h>
#include <PubSubClient.h>   // Install: Sketch > Include Library > Manage Libraries > "PubSubClient"

// ====== EDIT THESE 2 LINES ======
#define PASSWORD         "munim1234#"     // <-- your Munim WiFi password
#define TOKEN            "BBUS-EOV0sdWKiF1e0NfYekATtTfq8RfQj8"     // <-- Ubidots > API Credentials > Default token
// ================================

#define WIFISSID         "Munim"
#define MQTT_CLIENT_NAME "munimecg0001"           // any 8-12 letters/numbers, must be unique

#define DEVICE_LABEL     "iot_ecg_machine"        // Ubidots device label
#define VARIABLE_LABEL   "ecg_sensor_data"        // Ubidots variable label

// Wiring: AD8232 OUTPUT -> VP (GPIO36), LO+ -> D32, LO- -> D33
#define SENSOR_PIN 36
#define LO_PLUS    32
#define LO_MINUS   33

#define SAMPLE_DELAY_MS 100       // raise to 500 if Ubidots rate-limits you

const char mqttBroker[] = "things.ubidots.com";
char payload[100];
char topic[150];

WiFiClient ubidots;
PubSubClient client(ubidots);

void callback(char* t, byte* p, unsigned int length) {
  Serial.write(p, length);
  Serial.println(t);
}

void connectWiFi() {
  Serial.print("Waiting for WiFi...");
  WiFi.begin(WIFISSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  Serial.println("WiFi Connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    if (WiFi.status() != WL_CONNECTED) connectWiFi();
    Serial.println("Attempting MQTT connection...");
    if (client.connect(MQTT_CLIENT_NAME, TOKEN, "")) {
      Serial.println("Connected");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 2 seconds");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);
  pinMode(LO_PLUS, INPUT);
  pinMode(LO_MINUS, INPUT);
  Serial.println();
  connectWiFi();
  client.setServer(mqttBroker, 1883);
  client.setCallback(callback);
  snprintf(topic, sizeof(topic), "/v1.6/devices/%s", DEVICE_LABEL);
}

void loop() {
  if (!client.connected()) reconnect();

  int value;
  if (digitalRead(LO_PLUS) == HIGH || digitalRead(LO_MINUS) == HIGH) {
    value = 0;                       // electrode pad is off
    Serial.println("Leads off!");
  } else {
    value = analogRead(SENSOR_PIN);  // 0 - 4095
  }

  snprintf(payload, sizeof(payload), "{\"%s\": {\"value\": %d}}", VARIABLE_LABEL, value);
  Serial.print("Publishing: ");
  Serial.println(payload);
  client.publish(topic, payload);

  client.loop();
  delay(SAMPLE_DELAY_MS);
}