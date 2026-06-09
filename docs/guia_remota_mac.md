# Guía rápida para la Mac (modo unicast, sin reflashear)

Para la persona que opera la **Mac conectada a la pantalla**. No hace falta saber
de programación ni conectar cables nuevos: el sistema de ESP32 ya está armado y
funcionando (las tiras LED reaccionan). Esto solo conecta la Mac a esos datos.

> Por qué este modo: el camino por cable USB reiniciaba sin querer al ESP32 al
> abrir el puerto. Este modo usa **WiFi** y no toca el ESP32, así que evita ese
> problema. Detalle técnico en [`servidor_unicast.md`](servidor_unicast.md).

---

## Pasos (en orden)

### 1. Conecta la Mac al WiFi del ESP32
- Arriba a la derecha, abre el menú de **WiFi**.
- Conéctate a la red **`ESP32-AP`**.
- Contraseña: **`12345678`**
- macOS dirá algo como *"sin acceso a Internet"*. **Es normal y está bien**: el
  ESP32 no da internet, solo manda los datos. Quédate conectada igual.

### 2. Abre la Terminal y corre el servidor
- Abre la app **Terminal**.
- Escribe (o copia) estas dos líneas, una por una, y dale Enter:

  ```bash
  cd ~/Downloads/node      # la carpeta donde está el proyecto
  node servidor_unicast.js
  ```

  > Si la carpeta tiene otro nombre/ubicación, ajusta el `cd`. La pista: es la
  > carpeta que tiene el archivo `servidor_unicast.js`.

### 3. Acepta el permiso de "Red local"
- La primera vez, macOS puede preguntar si Terminal puede usar la **red local**.
- Dale **Permitir**. (Sin esto, los datos no llegan.)

### 4. Abre Hydra
- Abre **Google Chrome** y ve a `https://hydra.ojack.xyz`.
- Pega el contenido de `hydra/hydra_presion.js` y ejecútalo con
  **Ctrl/Cmd + Shift + Enter**.

---

## Cómo saber si funcionó

En la Terminal debe aparecer:

```
✅ Conectada al WiFi del ESP32 (mi IP: 192.168.4.x).
...
✅ OK: primer dato recibido de 192.168.4.1 -> "512"
```

Si ves eso, **ya está**: Hydra debería reaccionar.

---

## Si algo no anda (lee el mensaje de la Terminal)

| Lo que dice la Terminal | Qué significa | Qué hacer |
|---|---|---|
| `⚠️ NO pareces estar conectada al WiFi "ESP32-AP"` | La Mac no está en el WiFi del ESP32 | Repite el **Paso 1** y vuelve a correr el comando |
| `❌ Fallo al saludar… (EACCES)` | Falta el permiso de "Red local" | Ajustes › Privacidad y seguridad › **Red local** › activa **Terminal** |
| `SIN DATOS` pero **sí** estás en `ESP32-AP` y **sin** EACCES | El WiFi y el permiso están bien, pero no llega el dato | Confirma que las **tiras LED reaccionan**. Si reaccionan y aun así nada, avisar (puede ser el firmware del receptor) |
| `command not found: node` | No está instalado Node.js | Avisar: hay que instalar Node una vez con internet |

Para **detener** el servidor: en la Terminal, `Ctrl + C`.

---

## Foto que ayuda a diagnosticar en remoto

Si nada funciona, una **foto de la ventana de la Terminal** (con los mensajes) y
otra del **menú de WiFi** (mostrando a qué red está conectada) suele bastar para
saber qué pasa sin estar presente.
