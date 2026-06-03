// ESP32_B_receptor
// Levanta un Access Point WiFi, recibe valores UDP del emisor
// y los mapea a color (hue) en una tira NeoPixel.
// Requiere libreria: Adafruit NeoPixel (Library Manager)

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>

const char* AP_SSID  = "ESP32-AP";
const char* AP_PASS  = "12345678";
const int   UDP_PORT = 4210;

#define LED_PIN   5
#define LED_COUNT 60 // O la cantidad de LEDs que tengas en tu tira

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
WiFiUDP udp;
char packetBuffer[64];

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

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.setBrightness(80);
  strip.show();

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP activo. IP: ");
  Serial.println(WiFi.softAPIP());

  udp.begin(UDP_PORT);
  Serial.println("Escuchando UDP...");
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
    packetBuffer[len] = '\0';

    int valor = atoi(packetBuffer); // 0-1023
    Serial.print("Recibido: ");
    Serial.println(valor);

    int hue = map(valor, 0, 1023, 0, 360);
    uint32_t color = hsvToColor(hue, 255, 255);

    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, color);
    }
    strip.show();
  }
}
