// Conexão com PostgreSQL (Aiven) para substituir o Redis na Vercel
const { Pool } = require('pg');
const crypto = require('crypto');

let pool;
function getPool() {
  if (!pool) {
    const rawUrl = process.env.DATABASE_URL;
    if (!rawUrl) {
      throw new Error('DATABASE_URL não configurada nas variáveis de ambiente.');
    }
    // Remove query params de ssl para delegar ao driver com rejectUnauthorized: false
    const connectionString = rawUrl.split('?')[0];
    pool = new Pool({
      connectionString,
      ssl: { rejectUnauthorized: false },
      max: 5,
      idleTimeoutMillis: 30000,
      connectionTimeoutMillis: 5000,
    });
  }
  return pool;
}

let tableInitialized = false;
async function ensureTable() {
  if (tableInitialized) return;
  const p = getPool();
  await p.query(`
    CREATE TABLE IF NOT EXISTS kv_store (
      key VARCHAR(100) PRIMARY KEY,
      value JSONB NOT NULL,
      updated_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
    );
  `);
  tableInitialized = true;
}

async function get(key) {
  await ensureTable();
  const p = getPool();
  const res = await p.query('SELECT value FROM kv_store WHERE key = $1', [key]);
  if (res.rows.length === 0) return null;
  return res.rows[0].value;
}

async function set(key, value) {
  await ensureTable();
  const p = getPool();
  await p.query(
    `INSERT INTO kv_store (key, value, updated_at)
     VALUES ($1, $2, NOW())
     ON CONFLICT (key) DO UPDATE
     SET value = EXCLUDED.value, updated_at = NOW()`,
    [key, JSON.stringify(value)]
  );
  return 'OK';
}

const safeEq = (given, expected) => {
  if (!expected) return false;
  const a = Buffer.from(String(given || '')), b = Buffer.from(String(expected));
  return a.length === b.length && crypto.timingSafeEqual(a, b);
};

const DEFAULT = { light: false, pump: false };

module.exports = { get, set, safeEq, DEFAULT };
