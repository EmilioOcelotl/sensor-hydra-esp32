// ESP32_A_emisor
// Lee un sensor de presión analógico en GPIO34 y manda el valor
// por UDP a la ESP32-B (NeoPixel) y a las computadoras (broadcast).

#include <WiFi.h>
#include <WiFiUDP.h>

const char* AP_SSID      = "ESP32-AP";
const char* AP_PASS      = "12345678";
const char* RECEPTOR_IP  = "192.168.4.1";   // ESP32-B
const char* BROADCAST_IP = "192.168.4.255"; // computadoras
const int   UDP_PORT     = 4210;
const int   SENSOR_PIN   = 34;

WiFiUDP udp;

void setup() {
  Serial.begin(115200);
  analogReadResolution(10); // rango 0-1023

  WiFi.begin(AP_SSID, AP_PASS);
  Serial.print("Conectando");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado: " + WiFi.localIP().toString());
}

void loop() {
  int raw = analogRead(SENSOR_PIN);

  // Suavizado exponencial para reducir ruido del ADC
  static int suavizado = 0;
  suavizado = (suavizado * 7 + raw) / 8;

  char msg[16];
  snprintf(msg, sizeof(msg), "%d", suavizado);

  // Envio a ESP32-B (NeoPixel)
  udp.beginPacket(RECEPTOR_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  // Envio broadcast a computadoras
  udp.beginPacket(BROADCAST_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  Serial.print("Sensor: ");
  Serial.println(suavizado);

  delay(50); // 20 Hz
}
