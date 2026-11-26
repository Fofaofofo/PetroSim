// GET /api/device?light=0|1&pump=0|1&rssi=-55  — chamado pelo ESP32 (header x-device-key)
// Regista o estado real do hardware e devolve o estado desejado.
const { get, set, safeEq, DEFAULT } = require('./_lib');
module.exports = async (req, res) => {
  if (!safeEq(req.headers['x-device-key'], process.env.DEVICE_KEY)) return res.status(401).json({ error: 'Chave inválida' });
  try {
    const q = req.query || {};
    await set('maquete:reported', { light: q.light === '1', pump: q.pump === '1', rssi: Number(q.rssi) || null, ts: Date.now() });
    const d = (await get('maquete:desired')) || DEFAULT;
    res.status(200).json({ light: !!d.light, pump: !!d.pump });
  } catch (e) { res.status(500).json({ error: e.message }); }
};
