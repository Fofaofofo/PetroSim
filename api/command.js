// POST /api/command  {light?:bool, pump?:bool}  — header x-control-pin
const { get, set, safeEq, DEFAULT } = require('./_lib');
module.exports = async (req, res) => {
  if (req.method !== 'POST') return res.status(405).json({ error: 'Método não permitido' });
  if (!process.env.CONTROL_PIN) return res.status(500).json({ error: 'CONTROL_PIN não configurado' });
  if (!safeEq(req.headers['x-control-pin'], process.env.CONTROL_PIN)) return res.status(401).json({ error: 'PIN inválido' });
  try {
    const b = req.body || {};
    const next = { ...((await get('maquete:desired')) || DEFAULT) };
    if (typeof b.light === 'boolean') next.light = b.light;
    if (typeof b.pump === 'boolean') next.pump = b.pump;
    next.ts = Date.now();
    await set('maquete:desired', next);
    res.status(200).json({ desired: next });
  } catch (e) { res.status(500).json({ error: e.message }); }
};
