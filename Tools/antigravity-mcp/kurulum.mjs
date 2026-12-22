// Kurulum denetimi. Çalıştır: node Tools\antigravity-mcp\kurulum.mjs
// 1) agy kurulu ve oturum açık mı bakar.
// 2) Antigravity'nin MCP ayarına unreal-mcp kaydını ekler (önce yedek alır).
// 3) Claude ayarına yapıştırılacak metni ekrana yazar ve panoya kopyalar.
import { spawnSync } from 'node:child_process';
import { existsSync, readFileSync, writeFileSync, copyFileSync, mkdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import os from 'node:os';
import path from 'node:path';

const here = path.dirname(fileURLToPath(import.meta.url));
const local = process.env.LOCALAPPDATA ?? '';
const agy = process.env.AGY_BIN
  ?? [path.join(local, 'agy', 'bin', 'agy.exe'), path.join(local, 'Microsoft', 'WinGet', 'Links', 'agy.exe')].find((p) => local && existsSync(p))
  ?? 'agy';
const stop = (msg) => { console.error('\nDURDU: ' + msg); process.exit(1); };

if (Number(process.versions.node.split('.')[0]) < 20) stop('Node.js 20 veya üstü gerekli.');

const v = spawnSync(agy, ['--version'], { encoding: 'utf8' });
if (v.error) stop('Antigravity CLI bulunamadı. Önce: winget install Google.AntigravityCLI (sonra yeni terminal aç)');
console.log('agy sürümü: ' + v.stdout.trim());
if (spawnSync(agy, ['login', '--status'], { stdio: 'ignore' }).status !== 0) stop('Google oturumu açık değil. Önce: agy login');
console.log('Google oturumu: açık');

const cfgPath = path.join(os.homedir(), '.gemini', 'config', 'mcp_config.json');
let cfg = {};
if (existsSync(cfgPath)) {
  const raw = readFileSync(cfgPath, 'utf8').replace(/^\uFEFF/, '');
  if (raw.trim()) { try { cfg = JSON.parse(raw); } catch { stop(`${cfgPath} geçerli JSON değil. Dosyaya dokunulmadı.`); } }
}
if (cfg.mcpServers?.['unreal-mcp']) console.log('Antigravity: unreal-mcp zaten kayıtlı');
else {
  mkdirSync(path.dirname(cfgPath), { recursive: true });
  if (existsSync(cfgPath)) copyFileSync(cfgPath, `${cfgPath}.${Date.now()}.yedek`);
  cfg.mcpServers = { ...cfg.mcpServers, 'unreal-mcp': { serverUrl: 'http://127.0.0.1:8000/mcp' } };
  writeFileSync(cfgPath, JSON.stringify(cfg, null, 2) + '\n');
  console.log('Antigravity: unreal-mcp eklendi');
}

const snippet = JSON.stringify({ mcpServers: {
  'unreal-mcp': { command: 'npx', args: ['-y', 'mcp-remote@0.19.0', 'http://127.0.0.1:8000/mcp', '--transport', 'http-only'] },
  antigravity: { command: 'node', args: [path.join(here, 'server.mjs')] },
} }, null, 2);
console.log('\nClaude > Settings > Developer > Edit Config dosyasına eklenecek metin:\n\n' + snippet);
if (process.platform === 'win32' && !spawnSync('clip', { input: snippet }).error) console.log('\nMetin panoya kopyalandı.');
