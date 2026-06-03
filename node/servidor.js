// servidor.js
// Puente UDP → WebSocket
// Recibe valores del sensor por UDP y los reenvía a Hydra via WebSocket.
//
// Uso:
//   npm install ws
//   node servidor.js

const dgram = require('dgram');
const { WebSocketServer } = require('ws');

const UDP_PORT = 4210;
const WS_PORT  = 8080;

// Servidor WebSocket para Hydra
const wss = new WebSocketServer({ port: WS_PORT });
console.log(`WebSocket escuchando en ws://localhost:${WS_PORT}`);

// Servidor UDP
const udpServer = dgram.createSocket({ type: 'udp4', reuseAddr: true });

udpServer.on('message', (msg) => {
  const valor = msg.toString().trim();
  console.log('UDP recibido:', valor);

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

udpServer.bind(UDP_PORT, () => {
  console.log(`UDP escuchando en puerto ${UDP_PORT}`);
});

// Info de clientes conectados
wss.on('connection', () => {
  console.log(`Cliente Hydra conectado. Total: ${wss.clients.size}`);
});
