// ESP32_emulador_AP
// Una sola ESP32 para pruebas sin sensor.
// Levanta el Access Point WiFi Y genera datos simulados (onda senoidal).
//
// Envio de datos en DOS modos simultaneos:
//   1) BROADCAST a 192.168.4.255  -> funciona bien en Linux (camino viejo).
//   2) UNICAST a cada cliente que "saluda" con HELLO -> necesario para macOS
//      (camino 2). No hay que conocer ni hardcodear la IP: se aprende del HELLO.
//
// Por que el unicast: un softAP entrega los frames *broadcast* best-effort,
// atados al beacon DTIM. El power-save de WiFi de macOS se come esos frames y
// los datos nunca llegan, aunque la Mac este en la subred correcta. El trafico
// UNICAST si se entrega confiable. Por eso el cliente (node) manda un "HELLO"
// y aqui guardamos su IP para responderle directo.
//
// Este sketch sirve para PROBAR EN LOCAL el camino 2 (servidor_unicast.js) sin
// el sistema real de 2 placas.

#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

const char* AP_SSID      = "ESP32-AP";
const char* AP_PASS      = "12345678";
const char* BROADCAST_IP = "192.168.4.255"; // computadoras conectadas al AP
const int   UDP_PORT     = 4210;

const int   MAX_CLIENTES = 8;
const unsigned long CLIENTE_TTL = 15000; // ms sin saludar antes de olvidar a un cliente

WiFiUDP udp;
char rxBuffer[64];
float t = 0.0;

// Lista de clientes que se han anunciado (IP + ultima vez que saludaron)
IPAddress     clienteIP[MAX_CLIENTES];
unsigned long clienteVisto[MAX_CLIENTES];
int           numClientes = 0;

// Registra (o refresca) un cliente que acaba de mandar un paquete.
void registrarCliente(IPAddress ip) {
  unsigned long ahora = millis();
  for (int i = 0; i < numClientes; i++) {
    if (clienteIP[i] == ip) {
      clienteVisto[i] = ahora;
      return; // ya estaba: solo refrescamos su marca de tiempo
    }
  }
  if (numClientes < MAX_CLIENTES) {
    clienteIP[numClientes]    = ip;
    clienteVisto[numClientes] = ahora;
    numClientes++;
    Serial.print("[REG] Cliente nuevo: ");
    Serial.print(ip);
    Serial.print("  (total: ");
    Serial.print(numClientes);
    Serial.println(")");
  }
}

// Elimina clientes que llevan mucho sin saludar (compacta el arreglo).
void purgarClientes() {
  unsigned long ahora = millis();
  int n = 0;
  for (int i = 0; i < numClientes; i++) {
    if (ahora - clienteVisto[i] <= CLIENTE_TTL) {
      clienteIP[n]    = clienteIP[i];
      clienteVisto[n] = clienteVisto[i];
      n++;
    } else {
      Serial.print("[REG] Cliente expirado: ");
      Serial.println(clienteIP[i]);
    }
  }
  numClientes = n;
}

void setup() {
  Serial.begin(115200);

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP activo. IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("[EMULADOR+AP ACTIVO - datos simulados, broadcast + unicast]");

  udp.begin(UDP_PORT);
}

void loop() {
  // 1) Atender saludos entrantes (HELLO de node) para registrar clientes.
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(rxBuffer, sizeof(rxBuffer) - 1);
    rxBuffer[len] = '\0';
    registrarCliente(udp.remoteIP());
  }
  purgarClientes();

  // 2) Generar el valor simulado: onda senoidal, ciclo completo cada ~6 s.
  float seno = (sin(t) + 1.0) * 511.5; // rango 0.0 - 1023.0
  int valor = (int)seno;
  t += 0.05;

  char msg[16];
  snprintf(msg, sizeof(msg), "%d", valor);

  // 3a) Broadcast (compatibilidad con Linux / servidor.js).
  udp.beginPacket(BROADCAST_IP, UDP_PORT);
  udp.print(msg);
  udp.endPacket();

  // 3b) Unicast a cada cliente registrado (necesario para macOS).
  for (int i = 0; i < numClientes; i++) {
    udp.beginPacket(clienteIP[i], UDP_PORT);
    udp.print(msg);
    udp.endPacket();
  }

  Serial.print("[EMU] Valor: ");
  Serial.print(valor);
  Serial.print("  clientes unicast: ");
  Serial.println(numClientes);

  delay(50); // 20 Hz
}
