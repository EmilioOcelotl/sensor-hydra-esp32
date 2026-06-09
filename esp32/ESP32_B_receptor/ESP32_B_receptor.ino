// ESP32_B_receptor
// Levanta un Access Point WiFi, recibe valores UDP del emisor
// y los mapea a color (hue) en una tira NeoPixel.
//
// Ademas actua como HUB UNICAST hacia las computadoras (camino 2):
//   - El emisor le manda los valores por unicast (igual que antes).
//   - Las computadoras (node) se anuncian con un "HELLO" y aqui guardamos su IP.
//   - Cada valor recibido del emisor se REENVIA por unicast a cada computadora.
//
// Por que unicast y no broadcast: un softAP entrega los frames broadcast
// best-effort (atados al beacon DTIM) y el power-save de WiFi de macOS se los
// come, asi que los datos no llegan a la Mac aunque este en la subred. El
// unicast si se entrega confiable (el AP lo bufferiza segun el power-save del
// cliente). No hay que conocer ni hardcodear la IP: se aprende del HELLO.
//
// Requiere libreria: Adafruit NeoPixel (Library Manager)

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>

const char* AP_SSID  = "ESP32-AP";
const char* AP_PASS  = "12345678";
const int   UDP_PORT = 4210;

#define LED_PIN   5
#define LED_COUNT 60 // O la cantidad de LEDs que tengas en tu tira

const int   MAX_CLIENTES = 8;
const unsigned long CLIENTE_TTL = 15000; // ms sin saludar antes de olvidar a un cliente

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
WiFiUDP udp;
char packetBuffer[64];

// Computadoras que se han anunciado con HELLO (IP + ultima vez que saludaron).
IPAddress     clienteIP[MAX_CLIENTES];
unsigned long clienteVisto[MAX_CLIENTES];
int           numClientes = 0;

// Convierte HSV a color NeoPixel
// h: 0-360, s: 0-255, v: 0-255
uint32_t hsvToColor(int h, uint8_t s, uint8_t v) {
  uint8_t r, g, b;
  int sector    = h / 60;
  int remainder = (h % 60) * 255 / 60;
  uint8_t p = v * (255 - s) / 255;
  uint8_t q = v * (255 - s * remainder / 255) / 255;
  uint8_t t = v * (255 - s * (255 - remainder) / 255) / 255;
  switch (sector) {
    case 0: r=v; g=t; b=p; break;
    case 1: r=q; g=v; b=p; break;
    case 2: r=p; g=v; b=t; break;
    case 3: r=p; g=q; b=v; break;
    case 4: r=t; g=p; b=v; break;
    default: r=v; g=p; b=q; break;
  }
  return strip.Color(r, g, b);
}

// Registra (o refresca) una computadora que mando HELLO.
void registrarCliente(IPAddress ip) {
  unsigned long ahora = millis();
  for (int i = 0; i < numClientes; i++) {
    if (clienteIP[i] == ip) {
      clienteVisto[i] = ahora;
      return;
    }
  }
  if (numClientes < MAX_CLIENTES) {
    clienteIP[numClientes]    = ip;
    clienteVisto[numClientes] = ahora;
    numClientes++;
    Serial.print("[REG] Computadora nueva: ");
    Serial.print(ip);
    Serial.print("  (total: ");
    Serial.print(numClientes);
    Serial.println(")");
  }
}

// Olvida computadoras que llevan mucho sin saludar.
void purgarClientes() {
  unsigned long ahora = millis();
  int n = 0;
  for (int i = 0; i < numClientes; i++) {
    if (ahora - clienteVisto[i] <= CLIENTE_TTL) {
      clienteIP[n]    = clienteIP[i];
      clienteVisto[n] = clienteVisto[i];
      n++;
    } else {
      Serial.print("[REG] Computadora expirada: ");
      Serial.println(clienteIP[i]);
    }
  }
  numClientes = n;
}

// Reenvia un valor (texto) por unicast a cada computadora registrada.
void reenviarAClientes(const char* msg, int len) {
  for (int i = 0; i < numClientes; i++) {
    udp.beginPacket(clienteIP[i], UDP_PORT);
    udp.write((const uint8_t*)msg, len);
    udp.endPacket();
  }
}

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.setBrightness(80);
  strip.show();

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP activo. IP: ");
  Serial.println(WiFi.softAPIP());

  udp.begin(UDP_PORT);
  Serial.println("Escuchando UDP... (relay unicast hacia computadoras activo)");
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
    packetBuffer[len] = '\0';

    // Distinguir por contenido:
    //  - Un saludo (no empieza con digito) => registrar a esa computadora.
    //  - Un valor numerico del emisor       => pintar NeoPixel y reenviar.
    char primero = packetBuffer[0];
    bool esNumero = (primero >= '0' && primero <= '9');

    if (!esNumero) {
      registrarCliente(udp.remoteIP()); // p.ej. "HELLO" de node
    } else {
      int valor = atoi(packetBuffer); // 0-1023
      Serial.print("Recibido: ");
      Serial.print(valor);
      Serial.print("  -> reenviando a ");
      Serial.print(numClientes);
      Serial.println(" computadora(s)");

      int hue = map(valor, 0, 1023, 0, 360);
      uint32_t color = hsvToColor(hue, 255, 255);
      for (int i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, color);
      }
      strip.show();

      // Reenvio unicast a las computadoras (lo que la Mac si recibe).
      reenviarAClientes(packetBuffer, len);
    }
  }

  purgarClientes();
}
