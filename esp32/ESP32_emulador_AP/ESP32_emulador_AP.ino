// ESP32_emulador_AP
// Una sola ESP32 para pruebas sin sensor.
// Levanta el Access Point WiFi Y genera datos simulados (onda senoidal),
// que manda por UDP broadcast a las computadoras.
// No usa NeoPixel ni una segunda ESP32: solo sirve para probar el envio
// de datos y la lectura en Hydra.

#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

const char* AP_SSID      = "ESP32-AP";
const char* AP_PASS      = "12345678";
const char* BROADCAST_IP = "192.168.4.255"; // computadoras conectadas al AP
const int   UDP_PORT     = 4210;

WiFiUDP udp;
float t = 0.0;

void setup() {
  Serial.begin(115200);

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP activo. IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("[EMULADOR+AP ACTIVO - datos simulados]");

  udp.begin(UDP_PORT);
}

void loop() {
  // Onda senoidal lenta: ciclo completo cada ~6 segundos
  float seno = (sin(t) + 1.0) * 511.5; // rango 0.0 - 1023.0
  int valor = (int)seno;
  t += 0.05;

  char msg[16];
  snprintf(msg, sizeof(msg), "%d", valor);

  // Envio broadcast a computadoras conectadas al AP (igual que ESP32_A_emisor)
  udp.beginPacket(BROADCAST_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  Serial.print("[EMU] Valor: ");
  Serial.println(valor);

  delay(50); // 20 Hz
}
