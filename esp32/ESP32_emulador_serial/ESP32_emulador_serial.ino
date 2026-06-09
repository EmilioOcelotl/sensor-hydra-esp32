// ESP32_emulador_serial
// Una sola ESP32, SIN WiFi, para AISLAR el tramo serial -> WebSocket -> Hydra.
//
// Por que existe: en una prueba a distancia, servidor_serial.js no recibio datos.
// El modo serial solo elimina el tramo WiFi receptor->computadora, pero el tramo
// WiFi emisor->receptor sigue ahi. Si ese enlace WiFi falla (por distancia), el
// receptor nunca imprime "Recibido: N" y el serial no tiene nada que reenviar.
//
// Este sketch quita el WiFi por completo: genera la misma onda senoidal que los
// emuladores y la imprime por USB con el MISMO formato que ESP32_B_receptor:
//   "Recibido: N  -> reenviando a 0 computadora(s)"
// asi servidor_serial.js la parsea igual que un dato real.
//
// Uso para encontrar el problema:
//   1) Flashear este sketch en UNA ESP32 y conectarla por USB.
//   2) Cerrar el Monitor Serie de Arduino (libera el puerto).
//   3) cd node && node servidor_serial.js
//   4) Abrir Hydra con hydra/hydra_presion.js
//
//   - Si Hydra reacciona  -> el tramo serial->WS->Hydra esta sano; el fallo de la
//     prueba a distancia esta en el WiFi (emisor->receptor) o en el driver USB.
//   - Si Hydra NO reacciona -> el problema esta aqui (driver/puerto/parseo/Hydra).
//
// No requiere ninguna libreria extra ni WiFi.

#include <math.h>

float t = 0.0;

void setup() {
  Serial.begin(115200);
  // El ESP32 se reinicia al abrir el puerto; deja un respiro antes de emitir.
  delay(500);
  Serial.println("[EMULADOR SERIAL - sin WiFi, datos simulados por USB]");
}

void loop() {
  // Onda senoidal lenta, identica a los otros emuladores: rango 0-1023.
  float seno = (sin(t) + 1.0) * 511.5;
  int valor = (int)seno;
  t += 0.05;

  // Mismo formato que ESP32_B_receptor para ejercitar el parser real.
  Serial.print("Recibido: ");
  Serial.print(valor);
  Serial.println("  -> reenviando a 0 computadora(s)");

  delay(50); // 20 Hz, igual que el emisor real
}
