// Antigravity CLI (agy) için yerel MCP sunucusu.
// Resmi agy programını headless modda çalıştırır. Kimlik bilgisi okumaz veya saklamaz.
// --dangerously-skip-permissions bayrağını hiçbir zaman kullanmaz.
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import { fileURLToPath } from 'node:url';
import { randomUUID } from 'node:crypto';
import { existsSync } from 'node:fs';
import path from 'node:path';

const PROJECT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const WIN = process.platform === 'win32';
const MAX_WAIT = 45; // Uzak bağlantı 60 saniyede kesildiği için bekleme sınırı
const MAX_PROMPT = 24000; // Windows komut satırı sınırının altında kalır

export function findAgy() {
  if (process.env.AGY_BIN) return process.env.AGY_BIN;
  const local = process.env.LOCALAPPDATA;
  if (WIN && local) {
    for (const p of [
      path.join(local, 'agy', 'bin', 'agy.exe'),
      path.join(local, 'Microsoft', 'WinGet', 'Links', 'agy.exe'),
    ]) if (existsSync(p)) return p;
  }
  return 'agy';
}

const jobs = new Map();

function killTree(child) {
  if (WIN) spawn('taskkill', ['/PID', String(child.pid), '/T', '/F'], { windowsHide: true, stdio: 'ignore' });
  else child.kill();
}

function launch(args) {
  const job = { id: randomUUID().slice(0, 8), started: Date.now(), out: '', err: '', done: false, code: null };
  job.promise = new Promise((resolve) => {
    const finish = (code) => {
      if (job.done) return;
      job.done = true; job.code = code; job.ended = Date.now(); resolve();
    };
    const child = spawn(findAgy(), args, { cwd: PROJECT, windowsHide: true, stdio: ['ignore', 'pipe', 'pipe'] });
    job.child = child;
    child.stdout.setEncoding('utf8').on('data', (d) => { job.out += d; });
    child.stderr.setEncoding('utf8').on('data', (d) => { job.err += d; });
    child.on('error', (e) => { job.err += e.code === 'ENOENT' ? 'agy bulunamadı. Antigravity CLI kurulu mu?' : e.message; finish(-1); });
    child.on('close', finish);
  });
  return job;
}

async function wait(job, seconds) {
  const s = Math.min(Math.max(Number(seconds) || 0, 0), MAX_WAIT);
  let timer;
  await Promise.race([job.promise, new Promise((r) => { timer = setTimeout(r, s * 1000); })]);
  clearTimeout(timer);
}

function report(job) {
  const seconds = Math.round(((job.ended ?? Date.now()) - job.started) / 1000);
  if (!job.done) return { job_id: job.id, state: 'running', seconds };
  let env = null;
  try { env = JSON.parse(job.out.trim()); } catch { /* düz metin döndü */ }
  const ok = !job.canceled && job.code === 0 && (!env || env.status === 'SUCCESS');
  return {
    job_id: job.id,
    state: job.canceled ? 'canceled' : ok ? 'done' : 'failed',
    seconds,
    exit_code: job.code,
    conversation_id: env?.conversation_id,
    response: env ? env.response : job.out,
    error: env?.error,
    // İzin verilmediği için atlanan işlemler stderr'e yazılır
    notices: job.err.trim().slice(-4000) || undefined,
  };
}

const str = (description) => ({ type: 'string', description });
const waitProp = { type: 'number', description: `Sonucu en fazla kaç saniye beklesin (0-${MAX_WAIT})` };

const tools = {
  antigravity_start: {
    description: 'Antigravity (Gemini) ajanına Simulasyon_game projesinde iş verir. Uzun iş sürerse job_id döner; antigravity_status ile izle. mode=plan plan çıkarır, mode=auto çalışma klasöründe dosya düzenler.',
    inputSchema: {
      type: 'object',
      properties: {
        prompt: str('Görev metni'),
        mode: { type: 'string', enum: ['plan', 'auto'], description: 'Varsayılan: plan' },
        model: str('antigravity_models çıktısındaki model adı'),
        conversation_id: str('Önceki konuşmayı sürdürmek için'),
        wait_seconds: waitProp,
      },
      required: ['prompt'],
    },
    async run({ prompt, mode = 'plan', model, conversation_id, wait_seconds = 40 }) {
      if (typeof prompt !== 'string' || !prompt.trim()) throw new Error('prompt boş olamaz');
      if (prompt.length > MAX_PROMPT) throw new Error(`prompt en fazla ${MAX_PROMPT} karakter olabilir`);
      if (!['plan', 'auto'].includes(mode)) throw new Error('mode plan veya auto olmalı');
      for (const v of [prompt.trim(), model, conversation_id])
        if (v !== undefined && String(v).startsWith('-')) throw new Error('Değer "-" ile başlayamaz');
      for (const j of jobs.values()) if (!j.done) throw new Error(`Süren iş var: ${j.id}. Önce bitmesini bekle veya iptal et`);
      const args = ['--output-format', 'json', '--mode', mode];
      if (model) args.push('--model', model);
      if (conversation_id) args.push('--conversation', conversation_id);
      args.push('-p', prompt.trim());
      const job = launch(args);
      jobs.set(job.id, job);
      await wait(job, wait_seconds);
      return report(job);
    },
  },
  antigravity_status: {
    description: 'Verilen işin durumunu ve bittiyse yanıtını döndürür.',
    inputSchema: { type: 'object', properties: { job_id: str('İş kimliği'), wait_seconds: waitProp }, required: ['job_id'] },
    async run({ job_id, wait_seconds = 40 }) {
      const job = jobs.get(job_id);
      if (!job) throw new Error('Böyle bir iş yok');
      await wait(job, wait_seconds);
      return report(job);
    },
  },
  antigravity_cancel: {
    description: 'Bu sunucunun başlattığı işi durdurur.',
    inputSchema: { type: 'object', properties: { job_id: str('İş kimliği') }, required: ['job_id'] },
    async run({ job_id }) {
      const job = jobs.get(job_id);
      if (!job) throw new Error('Böyle bir iş yok');
      if (!job.done) { job.canceled = true; killTree(job.child); await wait(job, 5); }
      return report(job);
    },
  },
  antigravity_models: {
    description: 'Hesapta kullanılabilen modelleri listeler.',
    inputSchema: { type: 'object', properties: {} },
    async run() {
      const job = launch(['models']);
      await wait(job, 40);
      if (!job.done) { killTree(job.child); throw new Error('Model listesi zaman aşımına uğradı'); }
      return report(job);
    },
  },
};

const send = (m) => process.stdout.write(JSON.stringify({ jsonrpc: '2.0', ...m }) + '\n');

async function handle(line) {
  let m;
  try { m = JSON.parse(line); } catch { return; }
  if (m.id === undefined || !m.method) return;
  const { id, method, params = {} } = m;
  if (method === 'initialize') {
    return send({ id, result: { protocolVersion: params.protocolVersion ?? '2025-06-18', capabilities: { tools: {} }, serverInfo: { name: 'antigravity', version: '1.0.0' } } });
  }
  if (method === 'ping') return send({ id, result: {} });
  if (method === 'tools/list') {
    return send({ id, result: { tools: Object.entries(tools).map(([name, t]) => ({ name, description: t.description, inputSchema: t.inputSchema })) } });
  }
  if (method === 'tools/call') {
    if (!Object.hasOwn(tools, params.name)) return send({ id, error: { code: -32602, message: 'Bilinmeyen araç' } });
    try {
      const r = await tools[params.name].run(params.arguments ?? {});
      return send({ id, result: { content: [{ type: 'text', text: JSON.stringify(r, null, 2) }], isError: r.state === 'failed' } });
    } catch (e) {
      return send({ id, result: { content: [{ type: 'text', text: e.message }], isError: true } });
    }
  }
  send({ id, error: { code: -32601, message: 'Desteklenmeyen yöntem' } });
}

const rl = createInterface({ input: process.stdin });
rl.on('line', handle);
rl.on('close', () => {
  for (const j of jobs.values()) if (!j.done) killTree(j.child);
  setTimeout(() => process.exit(0), 300);
});
