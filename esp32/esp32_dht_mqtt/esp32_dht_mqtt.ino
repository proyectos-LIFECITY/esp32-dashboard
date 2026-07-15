/*
 * ESP32 + DHT22 → MQTT (broker público EMQX)
 * ------------------------------------------
 * Publica cada 10 s un JSON {"temp":25.4,"hum":61.2} en el topic de datos.
 * Publica "online"/"offline" (retenido, con LWT) en el topic de estado
 * para que el dashboard muestre si la placa está en línea.
 *
 * Librerías (Arduino IDE → Gestor de librerías):
 *   - PubSubClient (Nick O'Leary)
 *   - DHT sensor library (Adafruit) + Adafruit Unified Sensor
 *
 * Conexión DHT22: VCC→3V3, GND→GND, DATA→GPIO 4 (con resistencia
 * pull-up de 10 kΩ entre DATA y VCC si el módulo no la trae).
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ------------ CONFIGURA AQUÍ ------------
const char* WIFI_SSID  = "JD";
const char* WIFI_PASS  = "barona123";

const char* MQTT_HOST  = "broker.emqx.io";   // broker público gratuito
const uint16_t MQTT_PORT = 1883;             // TCP plano (el dashboard usa WSS)

// Deben coincidir con la configuración del dashboard:
const char* TOPIC_DATOS  = "esp32/jdb-7k42q1/datos";
const char* TOPIC_ESTADO = "esp32/jdb-7k42q1/estado";

const uint32_t INTERVALO_MS = 10000;         // periodo de publicación
// ----------------------------------------

#define DHT_PIN  4
#define DHT_TYPE DHT22        // cambia a DHT11 si usas ese sensor

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient mqtt(espClient);
uint32_t ultimaPublicacion = 0;

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando a WiFi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
}

void conectarMQTT() {
  while (!mqtt.connected()) {
    String clientId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.printf("Conectando a MQTT %s... ", MQTT_HOST);
    // LWT: si la placa se desconecta, el broker publica "offline" retenido
    if (mqtt.connect(clientId.c_str(), nullptr, nullptr,
                     TOPIC_ESTADO, 1, true, "offline")) {
      Serial.println("OK");
      mqtt.publish(TOPIC_ESTADO, "online", true);   // retenido
    } else {
      Serial.printf("fallo rc=%d, reintento en 3 s\n", mqtt.state());
      delay(3000);
    }
  }
}

void publicarLectura() {
  float hum  = dht.readHumidity();
  float temp = dht.readTemperature();   // °C
  if (isnan(hum) || isnan(temp)) {
    Serial.println("Error leyendo el DHT, se omite esta publicación");
    return;
  }
  char payload[64];
  snprintf(payload, sizeof(payload), "{\"temp\":%.1f,\"hum\":%.1f}", temp, hum);
  mqtt.publish(TOPIC_DATOS, payload);
  Serial.printf("Publicado %s -> %s\n", TOPIC_DATOS, payload);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  conectarWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  conectarMQTT();
}

void loop() {
  conectarWiFi();
  if (!mqtt.connected()) conectarMQTT();
  mqtt.loop();

  if (millis() - ultimaPublicacion >= INTERVALO_MS) {
    ultimaPublicacion = millis();
    publicarLectura();
  }
}
