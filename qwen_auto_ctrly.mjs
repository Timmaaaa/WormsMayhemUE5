import pty from 'node-pty';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

function resolveQwenCommand() {
  if (process.platform !== 'win32') {
    return { file: 'qwen', prefixArgs: [] };
  }
  try {
    const whereOut = execFileSync('where.exe', ['qwen'], { encoding: 'utf8' });
    const candidates = whereOut.split(/\r?\n/).map((s) => s.trim()).filter(Boolean);
    const cmdShim = candidates.find((p) => p.toLowerCase().endsWith('.cmd'));
    if (cmdShim) {
      const shimDir = path.dirname(cmdShim);
      const shimText = fs.readFileSync(cmdShim, 'utf8');
      const match = shimText.match(/["']?([^"'\r\n]*?qwen-code[^"'\r\n]*?\.(?:m?js|cjs))["']?/i);
      if (match) {
        const entryScript = path.resolve(shimDir, match[1].replace(/%~dp0/gi, ''));
        if (fs.existsSync(entryScript)) {
          return { file: process.execPath, prefixArgs: [entryScript] };
        }
      }
    }
  } catch {}
  return { file: 'qwen.cmd', prefixArgs: [] };
}

const { file, prefixArgs } = resolveQwenCommand();
const args = [...prefixArgs, ...process.argv.slice(2)];

const term = pty.spawn(file, args, {
  name: 'xterm-256color',
  cols: process.stdout.columns || 120,
  rows: process.stdout.rows || 30,
  cwd: process.cwd(),
  env: process.env,
  useConpty: true,
});

const stripAnsi = (str) => str.replace(/\x1B(?:[@-Z\\-_]|\[[0-?]*[ -/]*[@-~])/g, '');

let recentBuffer = '';
let lastSent = 0;

term.onData((data) => {
  process.stdout.write(data);

  recentBuffer = (recentBuffer + stripAnsi(data)).slice(-600);
  const now = Date.now();

  if (/ctrl\+y/i.test(recentBuffer) && now - lastSent > 800) {
    lastSent = now;
    recentBuffer = '';
    setTimeout(() => term.write('\x19'), 60);
  }
});

if (process.stdin.isTTY) {
  process.stdin.setRawMode(true);
}
process.stdin.resume();

process.stdin.on('data', (chunk) => {
  let seq = chunk.toString('utf8');
  // Normalize Windows Terminal CSI-u / modifyOtherKeys Enter sequences to standard CR (\r)
  seq = seq.replace(/\x1b\[13(?:;1)?u/g, '\r').replace(/\x1b\[27;1;13~/g, '\r');
  term.write(seq);
});

process.stdout.on('resize', () => {
  term.resize(process.stdout.columns || 120, process.stdout.rows || 30);
});

term.onExit(({ exitCode }) => {
  if (process.stdin.isTTY) {
    try { process.stdin.setRawMode(false); } catch {}
  }
  process.exit(exitCode ?? 0);
});