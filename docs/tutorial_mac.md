# Tutorial: Conectar tu computadora al sistema

## Qué vas a hacer
Tu computadora se conecta al WiFi de la ESP32, recibe los datos del sensor
y los envía a Hydra para generar visuales en tiempo real.

---

## 1. Instalar Node.js

1. Ir a https://nodejs.org
2. Descargar la versión **LTS** (botón verde grande)
3. Abrir el instalador y seguir los pasos
4. Verificar en Terminal:
   ```
   node --version
   ```
   Debe mostrar algo como `v20.x.x`

---

## 2. Conectarse al WiFi de la ESP32

1. Clic en el icono WiFi (barra superior, esquina derecha)
2. Seleccionar: **ESP32-AP**
3. Contraseña: **12345678**

> Abre Hydra en Chrome ANTES de conectarte — perderás internet al unirte a esta red.

---

## 3. Preparar el servidor

Abrir **Terminal** (`Cmd + Espacio` → "Terminal" → Enter):

```bash
# Entrar a la carpeta node/ del proyecto
cd ruta/a/sensor-hydra-esp32/node

# Instalar dependencia
npm install ws

# Correr el servidor
node servidor.js
```

Deberías ver:
```
WebSocket escuchando en ws://localhost:8080
UDP escuchando en puerto 4210
```

Cuando lleguen datos:
```
UDP recibido: 342
UDP recibido: 389
```

> Para detener el servidor: `Ctrl + C`

---

## 4. Abrir Hydra

1. Abrir **Chrome**
2. Ir a https://hydra.ojack.xyz
3. Borrar el código por defecto
4. Pegar el contenido de `hydra/hydra_presion.js`
5. Ejecutar con `Ctrl + Shift + Enter`

La pantalla cambia de color cuando hay actividad en el sensor.

---

## Solución de problemas

**No llegan datos UDP**
- Verifica que estás en el WiFi "ESP32-AP"
- Verifica que el servidor Node está corriendo

**Hydra no cambia**
- Verifica que el Serial Monitor de la ESP32 emisora muestra valores
- Verifica que el servidor Node imprime "UDP recibido:"
- Ejecuta de nuevo el código en Hydra con `Ctrl + Shift + Enter`

**Error `Cannot find module 'ws'`**
- Corre `npm install ws` dentro de la carpeta `node/`
