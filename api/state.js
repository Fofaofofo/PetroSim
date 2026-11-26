// GET /api/state  — usado pela interface web
const { get, DEFAULT } = require('./_lib');
module.exports = async (req, res) => {
  try {
    const desired = (await get('maquete:desired')) || DEFAULT;
    const reported = await get('maquete:reported');
    res.status(200).json({ desired, reported, online: !!reported && Date.now() - reported.ts < 6000, now: Date.now() });
  } catch (e) { res.status(500).json({ error: e.message }); }
};
