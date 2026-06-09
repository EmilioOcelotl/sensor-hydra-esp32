# Camino alterno: puente por SERIAL (USB) en vez de WiFi

Esta es una alternativa a `servidor.js` para usar **cuando el dato no llega a la
computadora por WiFi** (típico en macOS: el broadcast UDP del ESP32 se pierde por
el power-save del WiFi y/o el permiso de "Red local").

En vez de recibir el dato por WiFi, lo leemos por el cable **USB** del ESP32.
Esto evita por completo el WiFi del lado de la computadora.

## Cómo funciona

```
emisor ──WiFi UDP──► ESP32_B_receptor (AP) ──USB serial──► computadora ──node──► WebSocket ──► Hydra
```

El `ESP32_B_receptor` **ya imprime** cada valor por el puerto serie
(`Recibido: N`), sin necesidad de reflashear nada. `servidor_serial.js` lee esas
líneas y las reenvía a Hydra igual que `servidor.js`.

> Si el **NeoPixel reacciona** al sensor, el dato ya está en el receptor y por lo
> tanto también sale por su USB. El serial lo va a tener seguro.

## Requisito importante

- El **ESP32_B_receptor** debe estar conectado por **USB** a esta computadora
  (es el que tiene el dato). Un cable USB con datos, no solo de carga.
- En este modo la computadora **NO** necesita conectarse al WiFi `ESP32-AP`.
- Cierra el **Monitor Serie de Arduino** (u otra app que use el puerto): solo un
  programa puede tener el puerto serie abierto a la vez.

## Instalación (con internet, una sola vez)

Dentro de la carpeta `node/`:

```bash
cd node
npm install        # instala ws + serialport
```

`serialport` es un módulo nativo pero descarga binarios precompilados; no hace
falta compilar nada en condiciones normales.

### Driver USB-serial (solo si el puerto no aparece)

- Placas con chip **CP2102** (Silicon Labs): macOS reciente ya lo trae.
- Placas con chip **CH340**: puede necesitar el driver de WCH (CH34x) para macOS.

Para ver si el sistema reconoce la placa:

```bash
ls /dev/cu.*
```

Debe aparecer algo como `/dev/cu.usbserial-XXXX`, `/dev/cu.SLAB_USBtoUART` o
`/dev/cu.wchusbserial-XXXX`. Si no aparece ninguno con el ESP32 conectado,
instala el driver del chip correspondiente.

## Uso

```bash
cd node
node servidor_serial.js
```

- Autodetecta el puerto del ESP32. Si hay varios o ninguno, te dice qué hacer.
- Para forzar un puerto a mano:

  ```bash
  node servidor_serial.js /dev/cu.usbserial-XXXX
  ```

Luego abre Hydra y pega `hydra/hydra_presion.js` como siempre (se conecta al
mismo `ws://localhost:8080`, no cambia nada del lado de Hydra).

## Qué deberías ver

- `Serial abierto en /dev/cu.usbserial-XXXX @ 115200 baud`
- `✅ OK: primer dato por serial -> 512`  → todo el camino funciona.
- `… SIN DATOS todavia por serial` → revisa que el emisor esté encendido y que el
  NeoPixel reaccione; confirma que es el receptor el que está conectado por USB.

## Prueba AISLADA del tramo serial (para encontrar el problema)

Si en una prueba **a distancia** el servidor serial no recibió datos, recuerda
que este modo **solo** elimina el tramo WiFi receptor→computadora. El tramo WiFi
**emisor→receptor sigue ahí**: si ese enlace falla por distancia, el receptor
nunca imprime `Recibido:` y el serial no tiene nada que reenviar.

Para descartar el WiFi y probar **solo** `serial → WebSocket → Hydra`, usa el
sketch `esp32/ESP32_emulador_serial/`. Es una sola ESP32, **sin WiFi**, que
genera la onda senoidal y la imprime por USB con el mismo formato que el
receptor.

```bash
# 1) Flashea ESP32_emulador_serial en UNA ESP32 y conéctala por USB.
# 2) Cierra el Monitor Serie de Arduino (libera el puerto).
cd node
node servidor_serial.js
# 3) Abre Hydra con hydra/hydra_presion.js
```

- **Hydra reacciona** → el tramo serial→WS→Hydra está sano; el fallo de la
  prueba a distancia está en el WiFi (emisor→receptor) o en el driver USB.
- **Hydra no reacciona** → el problema está en este tramo (driver/puerto/parseo
  /Hydra), no en el WiFi.

## Prueba de humo sin node (opcional, para descartar driver/puerto)

Antes de correr node, puedes confirmar el camino con el monitor serie del sistema:

```bash
ls /dev/cu.*
screen /dev/cu.usbserial-XXXX 115200    # deberías ver "Recibido: N" fluyendo
```

Para salir de `screen`: `Ctrl-A` y luego `K`, confirmar con `y`. (Acuérdate de
cerrar `screen` antes de correr `node servidor_serial.js`, porque ocupa el puerto.)
