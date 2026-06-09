// servidor_unicast.js  (camino 2)
// Puente UDP -> WebSocket con UNICAST de doble via, pensado para macOS.
//
// Requiere firmware con relay unicast: ESP32_B_receptor (sistema real) o
// ESP32_emulador_AP (prueba local). REFLASHEAR es obligatorio para este camino.
//
// Diferencia con servidor.js / servidor_serial.js:
//   - No depende del broadcast del ESP32 (que macOS pierde por power-save WiFi).
//   - Le manda un "HELLO" UNICAST al AP (192.168.4.1). El ESP32 aprende nuestra
//     IP del HELLO (no hay que hardcodearla) y nos responde el valor por UNICAST,
//     que si llega confiable.
//   - Ese HELLO saliente tambien dispara el dialogo de "Red local" de macOS.
//
// Uso:
//   node servidor_unicast.js
//   -> Si aparece el dialogo de "Red local", dale Permitir.
//   -> Mira las lineas con OK / SIN DATOS y reportalas.

const dgram = require('dgram');
const os = require('os');
const { WebSocketServer } = require('ws');

const UDP_PORT  = 4210;
const WS_PORT   = 8080;
const ESP32_IP  = '192.168.4.1'; // softAP del ESP32 (IP fija del AP / receptor)
const HELLO      = 'HELLO';
const HELLO_INTERVALO  = 1000; // ms entre saludos (mantiene viva la suscripcion)
const WATCHDOG_TIMEOUT = 4000; // ms sin datos -> avisar
const WATCHDOG_CHECK   = 2000; // cada cuanto revisa el watchdog

let ultimoDato = 0;     // timestamp del ultimo dato REAL recibido
let totalRecibidos = 0; // contador de paquetes de datos

// Preflight: confirmar que esta computadora esta conectada al WiFi del ESP32.
// El AP reparte IPs 192.168.4.x; si no tenemos una, NO estamos en su red y el
// HELLO nunca llegara al receptor (causa #1 de "SIN DATOS" para quien no es
// tecnico). Lo detectamos y lo decimos en lenguaje claro.
function ipEnRedAP() {
  const ifaces = os.networkInterfaces();
  for (const nombre of Object.keys(ifaces)) {
    for (const dir of ifaces[nombre] || []) {
      if (dir.family === 'IPv4' && !dir.internal &&
          dir.address.startsWith('192.168.4.')) {
        return dir.address;
      }
    }
  }
  return null;
}

const miIP = ipEnRedAP();
if (miIP) {
  console.log(`✅ Conectada al WiFi del ESP32 (mi IP: ${miIP}).`);
} else {
  console.log('────────────────────────────────────────────────────────');
  console.log('⚠️  NO pareces estar conectada al WiFi "ESP32-AP".');
  console.log('   (no encontre una IP 192.168.4.x en esta computadora)');
  console.log('   1) Arriba a la derecha, abre el WiFi y conectate a "ESP32-AP".');
  console.log('   2) Contrasena: 12345678');
  console.log('   3) Vuelve a correr:  node servidor_unicast.js');
  console.log('   (Es normal que macOS diga "sin acceso a Internet": el ESP32');
  console.log('    no da internet, solo los datos. Quedate conectada igual.)');
  console.log('────────────────────────────────────────────────────────');
}

// Servidor WebSocket para Hydra
const wss = new WebSocketServer({ port: WS_PORT });
console.log(`WebSocket escuchando en ws://localhost:${WS_PORT}`);

// Servidor UDP
const udpServer = dgram.createSocket({ type: 'udp4', reuseAddr: true });

udpServer.on('message', (msg, rinfo) => {
  const valor = msg.toString().trim();

  // Ignorar nuestro propio HELLO si volviera por algun rebote.
  if (valor === HELLO) return;

  totalRecibidos++;
  if (ultimoDato === 0) {
    console.log(`\n✅ OK: primer dato recibido de ${rinfo.address} -> "${valor}"`);
    console.log('   (la cadena unicast ESP32 -> Mac funciona)\n');
  }
  ultimoDato = Date.now();

  // Reenviar a todos los clientes Hydra conectados
  wss.clients.forEach(client => {
    if (client.readyState === 1) { // 1 = OPEN
      client.send(valor);
    }
  });
});

udpServer.on('error', (err) => {
  console.error('Error UDP:', err);
});

// Saludo periodico al ESP32 (unicast). Mantiene viva la suscripcion y, en la
// Mac, dispara el permiso de "Red local".
function saludar() {
  const hello = Buffer.from(HELLO);
  setInterval(() => {
    udpServer.send(hello, 0, hello.length, UDP_PORT, ESP32_IP, (err) => {
      if (err) {
        // EACCES suele ser permiso de "Red local" denegado/pendiente en macOS.
        console.error(`❌ Fallo al saludar al ESP32 (${err.code || err.message}).`);
        console.error('   En macOS revisa: Ajustes > Privacidad y seguridad > Red local.');
      }
    });
  }, HELLO_INTERVALO);
}

// Watchdog: si no llega ningun dato, decir claramente que revisar.
function watchdog() {
  setInterval(() => {
    if (ultimoDato === 0) {
      console.log('… SIN DATOS todavia. Saludando al ESP32, esperando respuesta unicast.');
      console.log('   Si esto persiste >10s: 1) confirma WiFi ESP32-AP conectado,');
      console.log('   2) acepta el permiso de "Red local", 3) revisa que el ESP32 emita');
      console.log('   (las tiras LED deben reaccionar), 4) si todo lo demas esta bien,');
      console.log('   el receptor quiza no tiene el firmware con relay unicast.');
    } else {
      const ms = Date.now() - ultimoDato;
      if (ms > WATCHDOG_TIMEOUT) {
        console.log(`⚠️  Llegaron datos antes, pero llevan ${(ms / 1000).toFixed(1)}s sin llegar (¿se desconecto?).`);
      }
    }
  }, WATCHDOG_CHECK);
}

udpServer.bind(UDP_PORT, () => {
  console.log(`UDP escuchando en puerto ${UDP_PORT}`);
  console.log(`Saludando al ESP32 en ${ESP32_IP}:${UDP_PORT} cada ${HELLO_INTERVALO}ms...`);
  saludar();
  watchdog();
});

// Info de clientes conectados
wss.on('connection', () => {
  console.log(`Cliente Hydra conectado. Total: ${wss.clients.size}`);
});
