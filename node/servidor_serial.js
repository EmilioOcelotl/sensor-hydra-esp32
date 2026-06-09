// servidor_serial.js
// Puente SERIAL (USB) -> WebSocket. Alternativa que NO usa WiFi para llegar a
// la computadora, pensada para macOS, donde el broadcast UDP del ESP32 se
// pierde por el power-save de WiFi y/o el permiso de "Red local".
//
// Idea: el ESP32_B_receptor ya imprime cada valor por el puerto serie
// ("Recibido: N"). Si conectas el receptor por USB a la computadora, aqui
// leemos ese serial y lo reenviamos a Hydra por WebSocket, igual que servidor.js.
//
// REQUISITO: el ESP32_B_receptor debe estar conectado por USB a esta
// computadora (es el que tiene el dato; su NeoPixel reacciona = dato presente).
// La computadora NO necesita conectarse al WiFi ESP32-AP en este modo.
//
// Instalacion y uso: ver docs/servidor_serial.md
//   npm install            (instala ws + serialport)
//   node servidor_serial.js                 -> autodetecta el puerto
//   node servidor_serial.js /dev/cu.usbserial-XXXX   -> puerto manual

const { WebSocketServer } = require('ws');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');

const WS_PORT   = 8080;
const BAUD_RATE = 115200; // todos los sketches usan 115200
const WATCHDOG_TIMEOUT = 4000; // ms sin datos -> avisar
const WATCHDOG_CHECK   = 2000;

// Acepta lineas tipo "Recibido: 512", "Sensor: 512", "[EMU] Valor: 512"
// o una linea que sea solo un numero. Devuelve el entero o null.
function parsearValor(linea) {
  const conEtiqueta = linea.match(/(?:Recibido|Sensor|Valor)\s*:\s*(\d{1,4})/i);
  if (conEtiqueta) return parseInt(conEtiqueta[1], 10);
  const soloNumero = linea.trim().match(/^(\d{1,4})$/);
  if (soloNumero) return parseInt(soloNumero[1], 10);
  return null;
}

// Heuristica para reconocer el puerto del ESP32 (CP2102 / CH340) en mac/Linux.
function pareceESP32(p) {
  const campos = `${p.path} ${p.manufacturer || ''} ${p.vendorId || ''}`.toLowerCase();
  return /usbserial|slab|wchusbserial|silicon labs|1a86|10c4|wch|ch340|cp210/.test(campos);
}

async function elegirPuerto() {
  const manual = process.argv[2];
  if (manual) return manual;

  const puertos = await SerialPort.list();
  const candidatos = puertos.filter(pareceESP32);

  if (candidatos.length === 1) return candidatos[0].path;

  if (candidatos.length === 0) {
    console.error('❌ No encontre ningun puerto que parezca un ESP32.');
    console.error('   Puertos disponibles:');
    puertos.forEach(p => console.error(`     ${p.path}  ${p.manufacturer || ''}`));
    console.error('   Conecta el ESP32_B_receptor por USB, o pasa el puerto a mano:');
    console.error('     node servidor_serial.js /dev/cu.usbserial-XXXX');
    return null;
  }

  console.error('⚠️  Hay varios puertos posibles. Elige uno y pasalo a mano:');
  candidatos.forEach(p => console.error(`     node servidor_serial.js ${p.path}`));
  return null;
}

async function main() {
  const ruta = await elegirPuerto();
  if (!ruta) process.exit(1);

  const wss = new WebSocketServer({ port: WS_PORT });
  console.log(`WebSocket escuchando en ws://localhost:${WS_PORT}`);

  const port = new SerialPort({ path: ruta, baudRate: BAUD_RATE });
  const parser = port.pipe(new ReadlineParser({ delimiter: '\n' }));

  let ultimoDato = 0;

  port.on('open', () => {
    console.log(`Serial abierto en ${ruta} @ ${BAUD_RATE} baud`);
    console.log('Esperando datos del ESP32_B_receptor...');
    console.log('(el ESP32 se reinicia al abrir el puerto; es normal ver basura de arranque)\n');
  });

  port.on('error', (err) => {
    console.error(`❌ Error de serial: ${err.message}`);
    console.error('   ¿Puerto correcto? ¿Otra app (Arduino Serial Monitor) lo tiene abierto?');
    process.exit(1);
  });

  parser.on('data', (linea) => {
    const valor = parsearValor(linea);
    if (valor === null) return; // linea de arranque/log: ignorar

    if (ultimoDato === 0) {
      console.log(`\n✅ OK: primer dato por serial -> ${valor}`);
      console.log('   (la cadena ESP32 -> USB -> Hydra funciona)\n');
    }
    ultimoDato = Date.now();

    wss.clients.forEach(client => {
      if (client.readyState === 1) client.send(String(valor));
    });
  });

  // Watchdog: avisar si no llega nada.
  setInterval(() => {
    if (ultimoDato === 0) {
      console.log('… SIN DATOS todavia por serial. ¿El emisor esta encendido y el NeoPixel reacciona?');
    } else if (Date.now() - ultimoDato > WATCHDOG_TIMEOUT) {
      console.log(`⚠️  ${((Date.now() - ultimoDato) / 1000).toFixed(1)}s sin datos (¿se desconecto el emisor?).`);
    }
  }, WATCHDOG_CHECK);

  wss.on('connection', () => {
    console.log(`Cliente Hydra conectado. Total: ${wss.clients.size}`);
  });
}

main().catch((err) => {
  console.error('Error fatal:', err);
  process.exit(1);
});
