// Entrada principal /api para atender o builder da Vercel
const stateHandler = require('./state');

module.exports = (req, res) => {
  // Roteia para stateHandler por padrão ou devolve status da API
  if (req.url === '/' || req.url === '' || req.url === '/api') {
    return stateHandler(req, res);
  }
  return res.status(200).json({ status: 'SIMPET-GEO API online', timestamp: Date.now() });
};
