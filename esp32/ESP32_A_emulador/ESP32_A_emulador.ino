// ESP32_A_emulador
// Genera datos simulados (onda senoidal) y los manda por UDP
// igual que ESP32_A_emisor — para pruebas sin sensor fisico.
// Sustituye ESP32_A_emisor durante el desarrollo.

#include <WiFi.h>
#include <WiFiUDP.h>
#include <math.h>

const char* AP_SSID      = "ESP32-AP";
const char* AP_PASS      = "12345678";
const char* RECEPTOR_IP  = "192.168.4.1";   // ESP32-B
const char* BROADCAST_IP = "192.168.4.255"; // computadoras
const int   UDP_PORT     = 4210;

WiFiUDP udp;
float t = 0.0;

void setup() {
  Serial.begin(115200);

  WiFi.begin(AP_SSID, AP_PASS);
  Serial.print("Conectando");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado: " + WiFi.localIP().toString());
  Serial.println("[EMULADOR ACTIVO - datos simulados]");
}

void loop() {
  // Onda senoidal lenta: ciclo completo cada ~6 segundos
  float seno = (sin(t) + 1.0) * 511.5; // rango 0.0 - 1023.0
  int valor = (int)seno;
  t += 0.05;

  char msg[16];
  snprintf(msg, sizeof(msg), "%d", valor);

  // Envio a ESP32-B (NeoPixel)
  udp.beginPacket(RECEPTOR_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  // Envio broadcast a computadoras
  udp.beginPacket(BROADCAST_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  Serial.print("[EMU] Valor: ");
  Serial.println(valor);

  delay(50); // 20 Hz
}
