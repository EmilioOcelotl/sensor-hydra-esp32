# Tutorial: Conectar tu computadora al sistema

Guía paso a paso para **macOS, Linux y Windows**. Está pensada para quien tiene
poca experiencia con la terminal. Si ya sabes usar Hydra, la única parte nueva
es preparar el servidor en la terminal.

## Qué vas a hacer
Tu computadora se conecta al WiFi de la ESP32, recibe los datos del sensor
(o del emulador) y los pasa a Hydra para generar visuales en tiempo real.

> ⚠️ **El orden importa.** Al conectarte al WiFi `ESP32-AP` **pierdes internet**.
> Por eso primero dejamos todo lo que necesita internet (abrir Hydra e instalar
> la dependencia), y hasta el final nos conectamos al WiFi de la ESP32.

---

## 1. Instalar Node.js (una sola vez)

1. Ir a https://nodejs.org
2. Descargar la versión **LTS** (el botón grande de la izquierda)
3. Abrir el instalador y seguir los pasos (Siguiente → Siguiente → Finalizar)
4. Verificar que quedó instalado (ver cómo abrir la terminal abajo) escribiendo:
   ```
   node --version
   ```
   Debe mostrar algo como `v20.x.x` o `v22.x.x`.

### Cómo abrir la terminal

- **macOS:** `Cmd + Espacio` → escribe "Terminal" → Enter.
- **Linux:** `Ctrl + Alt + T` (o busca "Terminal" en el menú de aplicaciones).
- **Windows:** menú Inicio → escribe "PowerShell" → Enter.

---

## 2. Abrir Hydra en Chrome (con internet todavía)

1. Abrir **Google Chrome**
2. Ir a https://hydra.ojack.xyz
3. Borrar el código de ejemplo
4. Pegar el contenido de `hydra/hydra_presion.js`
5. **Aún no lo ejecutes.** Basta con que la página esté cargada.

> Una vez cargada, Hydra funciona sin internet, así que no pasa nada si lo
> pierdes después.

---

## 3. Preparar el servidor (con internet todavía)

En la terminal, entra a la carpeta `node/` del proyecto. Sustituye `ruta/a/`
por donde lo descargaste:

```bash
cd ruta/a/sensor-hydra-esp32/node
```

> **Truco:** escribe `cd ` (con el espacio) y arrastra la carpeta `node` a la
> ventana de la terminal; la ruta se completa sola. Luego presiona Enter.

Instala la dependencia **una sola vez** (esto necesita internet):

```bash
npm install ws
```

Debe terminar con algo como `added 1 package`. No cierres esta terminal.

---

## 4. Conectarte al WiFi de la ESP32

1. Abre la lista de redes WiFi de tu sistema:
   - **macOS:** icono WiFi arriba a la derecha.
   - **Linux:** icono de red en la barra del sistema.
   - **Windows:** icono de red abajo a la derecha.
2. Selecciona la red: **ESP32-AP**
3. Contraseña: **12345678**

A partir de aquí **no tienes internet**, pero ya no lo necesitas: Hydra está
cargado y `ws` ya está instalado.

---

## 5. Arrancar el servidor

En la misma terminal de la carpeta `node/`:

```bash
node servidor.js
```

Deberías ver:
```
WebSocket escuchando en ws://localhost:8080
UDP escuchando en puerto 4210
```

Cuando lleguen datos de la ESP32, aparecerán líneas que cambian solas:
```
UDP recibido: 342
UDP recibido: 389
```

Y al ejecutar Hydra (siguiente paso) verás también:
```
Cliente Hydra conectado. Total: 1
```

> Para detener el servidor: `Ctrl + C`.

---

## 6. Ejecutar Hydra

Vuelve a la pestaña de Hydra en Chrome y ejecuta el código con
`Ctrl + Shift + Enter`.

La pantalla debe cambiar de color suavemente siguiendo los datos (con el
emulador, una onda que sube y baja cada ~6 segundos).

---

## Solución de problemas

**En la consola de Hydra aparecen muchos errores rojos**
Es normal. Mensajes como `api.hydrasynth.xyz`, `cdn.glitch.com` o `i18next`
son funciones en la nube del editor (login, traducciones, ícono) que fallan
porque no tienes internet. **No afectan los visuales.** Ignóralos.

**El color aparece pero NO cambia (se queda fijo)**
- Causa más común en sketches propios: en Hydra, los valores que cambian con el
  tiempo deben pasarse como **función flecha**. Usa `solid(() => presion, ...)`,
  no `solid(presion, ...)`. Con la variable directa, Hydra captura el valor una
  sola vez al ejecutar. El sketch `hydra_presion.js` ya viene corregido.
- Verifica también que en la terminal de Node aparezcan líneas `UDP recibido:`
  cambiando. Si no cambian, no están llegando datos (ver abajo).

**No aparece `UDP recibido:` en la terminal**
- Verifica que estás conectado al WiFi **ESP32-AP**.
- Verifica que el Monitor Serie del Arduino IDE muestra valores `[EMU] Valor: …`
  (emulador) o los del sensor (emisor real).

**No aparece `Cliente Hydra conectado`**
- Hydra no logró conectarse al WebSocket. Vuelve a ejecutar el código con
  `Ctrl + Shift + Enter` y revisa en la consola del navegador el mensaje
  `[hydra] WebSocket conectado`. Asegúrate de que `node servidor.js` sigue
  corriendo.

**Error `Cannot find module 'ws'`**
- Falta instalar la dependencia. Conéctate a internet, entra a la carpeta
  `node/` y corre `npm install ws` (paso 3).

**`node: command not found` / no reconoce `node`**
- Node.js no está instalado o la terminal no lo encuentra. Reinstala desde
  https://nodejs.org y abre una terminal nueva.
