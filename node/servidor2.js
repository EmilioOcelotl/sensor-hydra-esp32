// servidor2.js
// Variante de prueba de servidor.js para DESCARTAR el lado macOS.
//
// Idea: en macOS 15+ el permiso de "Red local" se dispara al *enviar*
// trafico a la subred, no al escuchar. Un servidor que solo recibe queda
// bloqueado en silencio y nunca aparece en Ajustes > Privacidad > Red local.
// Aqui mandamos un par de paquetes UDP al arrancar (broadcast a la subred del
// AP) para forzar el dialogo de privacidad. Al darle "Permitir", node queda
// autorizado y entonces deberia empezar a recibir.
//
// Uso:
//   node servidor2.js
//   -> Si aparece el dialogo de "Red local", dale Permitir.
//   -> Si despues de permitir SIGUE sin imprimir "UDP recibido", el problema
//      NO es macOS (apunta al broadcast del softAP del ESP32).
//   -> Puede ser necesario reiniciar node una vez concedido el permiso.

const dgram = require('dgram');
const { WebSocketServer } = require('ws');

const UDP_PORT     = 4210;
const WS_PORT      = 8080;
const BROADCAST_IP = '192.168.4.255'; // subred del AP del ESP32
const PROBE_INTENTOS = 4;             // cuantos paquetes de sondeo mandar
const PROBE_INTERVALO = 800;          // ms entre sondeos
const PROBE_PAYLOAD = 'probe-red-local'; // marca para ignorar nuestro propio sondeo

// Servidor WebSocket para Hydra
const wss = new WebSocketServer({ port: WS_PORT });
console.log(`WebSocket escuchando en ws://localhost:${WS_PORT}`);

// Servidor UDP
const udpServer = dgram.createSocket({ type: 'udp4', reuseAddr: true });

udpServer.on('message', (msg, rinfo) => {
  const valor = msg.toString().trim();

  // En BSD/macOS, el broadcast a la subred se entrega tambien al socket local
  // que lo envio. Ignoramos nuestro propio sondeo para no dar un falso positivo
  // (solo queremos imprimir cuando llegue algo REAL de la ESP32).
  if (valor === PROBE_PAYLOAD) return;

  console.log(`UDP recibido de ${rinfo.address}:${rinfo.port} ->`, valor);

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

// Sondeo de salida: forzar el dialogo de "Red local" de macOS.
function lanzarSondeo() {
  const probe = Buffer.from(PROBE_PAYLOAD);
  let n = 0;

  const timer = setInterval(() => {
    n++;
    udpServer.send(probe, 0, probe.length, UDP_PORT, BROADCAST_IP, (err) => {
      if (err) {
        // EACCES suele significar permiso de red local denegado/pendiente,
        // o que falto habilitar broadcast.
        console.error(`Sondeo ${n} falló:`, err.message);
      } else {
        console.log(`Sondeo ${n}/${PROBE_INTENTOS} enviado a ${BROADCAST_IP}:${UDP_PORT}`);
      }
    });
    if (n >= PROBE_INTENTOS) clearInterval(timer);
  }, PROBE_INTERVALO);
}

udpServer.bind(UDP_PORT, () => {
  // setBroadcast(true) es obligatorio para poder mandar a una direccion de
  // broadcast; sin esto el send falla con EACCES y no dispara el dialogo.
  udpServer.setBroadcast(true);
  console.log(`UDP escuchando en puerto ${UDP_PORT}`);
  console.log('Lanzando sondeos para forzar el permiso de Red local de macOS...');
  lanzarSondeo();
});

// Info de clientes conectados
wss.on('connection', () => {
  console.log(`Cliente Hydra conectado. Total: ${wss.clients.size}`);
});
