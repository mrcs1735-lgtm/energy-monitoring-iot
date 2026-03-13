#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "armadillo-01.rmq.cloudamqp.com";
const char* mqtt_username = "ftteiznm:ftteiznm"; 
const char* mqtt_password = "IMaz9-dHjTHHeRBVzZoeQEF9_UVSmUMv";
const char* mqtt_vhost = "ftteiznm"; 
char mqtt_client_id[20];
char mqtt_topic[50];

const char* device_id = "meter-001";

float voltage = 220.0;
float current = 1.0;
float power = 0.0;
float energy = 0.0;
float power_factor = 0.95;
float frequency = 50.0;

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    
    sprintf(mqtt_client_id, "ESP32Client-%ld", random(0xffff));
    
    if (client.connect(mqtt_client_id, mqtt_username, mqtt_password)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  setup_wifi();
  
  client.setServer(mqtt_server, 1883);
  
  sprintf(mqtt_topic, "iot/energy/%s", device_id);
  
  Serial.print("MQTT Topic: ");
  Serial.println(mqtt_topic);
  
  randomSeed(analogRead(0));
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  
  voltage = 220.0 + random(-50, 50) / 10.0;
  
  current = 1.0 + random(0, 400) / 100.0;
  
  power = voltage * current;
  
  energy += (power * 0.001) / 3600; // konversi ke kWh
  
  frequency = 50.0 + random(-2, 2) / 10.0;
  
  power_factor = 0.85 + random(0, 150) / 100.0;
  if (power_factor > 1.0) power_factor = 1.0;
  
  StaticJsonDocument<256> doc;
  doc["device_id"] = device_id;
  doc["voltage"] = voltage;
  doc["current"] = current;
  doc["power"] = power;
  doc["energy"] = energy;
  doc["power_factor"] = power_factor;
  doc["frequency"] = frequency;
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.print("Sending: ");
  Serial.println(jsonString);
  
  client.publish(mqtt_topic, jsonString.c_str());
  
  // Kirim setiap 5 detik
  delay(5000);
}