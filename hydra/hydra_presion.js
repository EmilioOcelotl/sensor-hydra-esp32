// hydra_presion.js
// Pega este codigo en https://hydra.ojack.xyz
// Ejecutar con Ctrl + Shift + Enter
//
// Requiere que el servidor Node este corriendo:
//   cd node/ && node servidor.js

// -- Conexion WebSocket --
const ws = new WebSocket('ws://localhost:8080')
let presion = 0

ws.onmessage = (e) => {
  presion = parseInt(e.data) / 1023 // normalizar 0-1023 a 0.0-1.0
}

// -- Visual basico: color solido rotando en hue --
solid(presion, 1 - presion, 0.5)
  .out(o0)


// =============================================
// VARIACIONES — descomenta para probar
// =============================================

// Osciloscopio con movimiento
// osc(10, 0.05, presion * 6)
//   .color(presion, 1 - presion, 0.5)
//   .rotate(presion)
//   .out(o0)

// Gradiente que respira
// gradient(presion)
//   .color(presion, 0.2, 1 - presion)
//   .out(o0)

// Forma que pulsa
// shape(3, presion * 0.8 + 0.1, 0.01)
//   .color(presion, 1 - presion, 0.8)
//   .out(o0)
