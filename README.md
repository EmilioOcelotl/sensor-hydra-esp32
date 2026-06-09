# sensor-hydra-esp32

Sistema de visualización en tiempo real: un sensor de presión conectado a una ESP32 controla colores en una tira NeoPixel y genera visuales en Hydra via WiFi UDP → WebSocket.

## Arquitectura

```
ESP32-A (sensor) ──UDP──► ESP32-B (AP + NeoPixel)
        │
        └──UDP broadcast──► Computadora
                                │
                          Node.js (UDP → WebSocket)
                                │
                          Hydra en Chrome
```

## Estructura del repositorio

```
sensor-hydra-esp32/
├── esp32/
│   ├── ESP32_A_emisor/       # ESP32 con sensor real (GPIO34)
│   ├── ESP32_A_emulador/     # ESP32 sin sensor, genera datos simulados
│   ├── ESP32_B_receptor/     # ESP32 como AP + NeoPixel
│   ├── ESP32_emulador_AP/    # 1 sola ESP32: AP + datos simulados (sin NeoPixel)
│   └── ESP32_emulador_serial/# 1 sola ESP32 sin WiFi: datos simulados por USB serial
├── node/
│   └── servidor.js           # Puente UDP → WebSocket
├── hydra/
│   └── hydra_presion.js      # Sketch de Hydra
├── docs/
│   ├── tutorial.md           # Guía paso a paso (Mac/Linux/Windows)
│   ├── guia_remota_mac.md    # Guía corta para operar la Mac en remoto (unicast)
│   ├── servidor_unicast.md   # Camino unicast por WiFi (recomendado para macOS)
│   └── servidor_serial.md    # Camino alterno por cable USB
└── README.md
```

## Flujo de trabajo

> Para la parte de la computadora (instalar Node, conectarse al WiFi, correr el
> servidor y ejecutar Hydra) hay una guía detallada paso a paso en
> [`docs/tutorial.md`](docs/tutorial.md), pensada para gente con poca
> experiencia en la terminal. **Recuerda:** corre `npm install ws` dentro de
> `node/` **con internet, antes** de conectarte al `ESP32-AP`.

### Con sensor real
1. Flashear `ESP32_B_receptor` → levanta el AP WiFi
2. Flashear `ESP32_A_emisor` → lee sensor y manda UDP
3. Conectar computadora al WiFi `ESP32-AP`
4. Correr `node servidor.js` en la carpeta `node/`
5. Abrir Hydra y pegar `hydra_presion.js`

### Para pruebas sin sensor — dos ESP32 (emulador)
Úsalo cuando quieras probar el sistema completo **con NeoPixel** sin tener el
sensor físico. Si solo quieres probar el envío de datos y Hydra, usa la opción
de una sola ESP32 (más abajo).
1. Flashear `ESP32_B_receptor` → levanta el AP WiFi
2. Flashear `ESP32_A_emulador` → genera datos simulados y manda UDP
3. Continuar igual desde el paso 3

### Para pruebas sin sensor — una sola ESP32 (más simple)
Solo para probar el envío de datos y la lectura en Hydra. No usa NeoPixel
ni una segunda placa.
1. Flashear `ESP32_emulador_AP` → levanta el AP WiFi **y** genera datos simulados
2. Conectar computadora al WiFi `ESP32-AP`
3. Correr `node servidor.js` en la carpeta `node/`
4. Abrir Hydra y pegar `hydra_presion.js`

## Requisitos

### Hardware
- 2× ESP32-WROOM-32D
- Sensor de presión analógico (salida 0–3.3V) → GPIO34
- Tira NeoPixel (3+ LEDs) → GPIO5
- Cable USB con datos para cada ESP32

### Software
- Arduino IDE 2.x con board package ESP32 de Espressif
- Librería Adafruit NeoPixel (Library Manager)
- Node.js LTS
- Google Chrome

## Parámetros configurables

| Parámetro | Archivo | Variable |
|-----------|---------|----------|
| Nombre red WiFi | ESP32_A_emisor / ESP32_A_emulador / ESP32_B_receptor / ESP32_emulador_AP | `AP_SSID` |
| Contraseña WiFi | ESP32_A_emisor / ESP32_A_emulador / ESP32_B_receptor / ESP32_emulador_AP | `AP_PASS` |
| Puerto UDP | todos los archivos | `UDP_PORT` |
| Puerto WebSocket | servidor.js | `WS_PORT` |
| Número de LEDs | ESP32_B_receptor | `LED_COUNT` |
| Pin NeoPixel | ESP32_B_receptor | `LED_PIN` |
| Pin sensor | ESP32_A_emisor | `SENSOR_PIN` |

## Créditos

- [Hydra](https://hydra.ojack.xyz) — Olivia Jack
