# Camino 2: UNICAST directo a la computadora (requiere reflashear)

Alternativa por WiFi para macOS, **cuando sí se puede reflashear el ESP32**. En
vez de depender del broadcast (que macOS pierde por power-save de WiFi), el ESP32
manda los datos por **unicast** directo a la computadora, que sí se entrega
confiable.

> **No hay que conocer ni hardcodear la IP de la Mac.** La computadora se anuncia
> con un `HELLO` y el ESP32 **aprende su IP** sola. Sobrevive a que el DHCP del
> softAP asigne otra IP.

## Cómo funciona

Sistema real (2 placas):

```
emisor ──unicast──► ESP32_B receptor (AP, 192.168.4.1) ──unicast a IP aprendida──► Mac
node (Mac) ──"HELLO" a 192.168.4.1──────────────────────┘ (el receptor aprende la IP)
```

El **receptor** (que es el AP de IP fija y ya recibe todo del emisor) actúa como
hub: registra a quien manda `HELLO` y reenvía cada valor por unicast.

Prueba local sin sensor (1 placa): usa `ESP32_emulador_AP`, que hace de AP +
emisor + hub unicast a la vez.

## Qué reflashear

- **Sistema real:** `esp32/ESP32_B_receptor/` (el emisor NO cambia).
- **Prueba local:** `esp32/ESP32_emulador_AP/`.

Ambos sketches ya traen la lógica de registro + unicast (más el broadcast viejo,
para no romper Linux/`servidor.js`).

## Uso en la computadora

1. Reflashear el sketch correspondiente (arriba).
2. Conectar la computadora al WiFi `ESP32-AP`.
3. En `node/`:

   ```bash
   npm install        # ws (serialport no se usa en este camino)
   node servidor_unicast.js
   ```

4. Si aparece el diálogo de **"Red local"** de macOS, dale **Permitir** (el
   `HELLO` saliente es justo lo que lo dispara).
5. Abrir Hydra y pegar `hydra/hydra_presion.js` (mismo `ws://localhost:8080`).

## Qué deberías ver

En node:
- `✅ OK: primer dato recibido de 192.168.4.x -> "512"` → funciona.
- `❌ Fallo al saludar… (EACCES)` → es el permiso de "Red local": actívalo en
  Ajustes › Privacidad y seguridad › Red local.
- `… SIN DATOS todavia` sin EACCES → no es macOS; revisa WiFi conectado al
  `ESP32-AP` y que el emisor esté emitiendo.

En el Monitor Serie del ESP32 (opcional, si tienes USB):
- `[REG] Computadora nueva: 192.168.4.x` → el ESP32 registró a la Mac.
- `Recibido: 512 -> reenviando a 1 computadora(s)` → está reenviando.

## Cuándo usar este camino vs el serial

- **Camino 2 (este):** mantiene la instalación inalámbrica, pero **exige
  reflashear** el ESP32 (depende de estar presente para hacerlo).
- **Camino serial (`servidor_serial.js`):** no toca el firmware, pero **ata el
  receptor por USB** a la computadora. Ver `docs/servidor_serial.md`.
