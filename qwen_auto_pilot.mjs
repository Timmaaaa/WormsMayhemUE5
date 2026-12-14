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

// Strip ANSI escape sequences and collapse line wraps so multi-line CLI banners match reliably
const stripAnsi = (str) => str.replace(/\x1B(?:[@-Z\\-_]|\[[0-?]*[ -/]*[@-~])/g, '');
const normalizeText = (str) => stripAnsi(str).replace(/\r?\n/g, ' ').replace(/\s+/g, ' ');

// Trigger patterns
const RE_CTRL_Y = /ctrl\+y/i;
const RE_API_CTX_ERR = /Context is too large to send safely after automatic compression\.?/i;
const RE_COMPRESS_FAIL_DE = /Chatverlauf konnte aufgrund eines API-Fehlers nicht komprimiert werden\./i;
const RE_COMPRESS_OK_DE = /Chatverlauf komprimiert von\s+~?[\d.,]+\s+auf\s+~?[\d.,]+\s+Tokens?\.?/i;
const RE_COMPRESS_OK_EN = /Chat history compressed from\s+~?[\d.,]+\s+to\s+~?[\d.,]+\s+tokens?\.?/i;

let recentBuffer = '';
let lastCtrlYSent = 0;
let lastActionSent = 0;

let apiErrorStreak = 0;
let germanFailStreak = 0;
let awaitingCompression = false;

// === Auto-Pilot Timing (ms) ===
const COMPRESS_DELAY_MS  = 1500;   // Delay before typing /compress or /compress-fast
const RESUME_DELAY_MS    = 2000;   // Delay before typing /goal resume after compression
const ENTER_DELAY_MS     = 1500;   // Pause between command text and Enter (\r)
const ACTION_COOLDOWN_MS = 30000;  // Minimum gap between automated commands

function sendSlashCommand(cmd, delayMs = COMPRESS_DELAY_MS) {
  lastActionSent = Date.now();
  recentBuffer = '';
  setTimeout(() => {
    term.write(cmd);
    // Short pause before CR so Ink slash-command autocomplete accepts the full command cleanly
    setTimeout(() => term.write('\r'), ENTER_DELAY_MS);
  }, delayMs);
}

term.onData((data) => {
  process.stdout.write(data);

  recentBuffer = (recentBuffer + normalizeText(data)).slice(-1200);
  const now = Date.now();

  // 1. Auto-approve Ctrl+Y prompts
  if (RE_CTRL_Y.test(recentBuffer) && now - lastCtrlYSent > 800) {
    lastCtrlYSent = now;
    recentBuffer = '';
    setTimeout(() => term.write('\x19'), 60);
    return;
  }

  // Cooldown between automated slash commands so terminal redraws cannot double-trigger
  if (now - lastActionSent < ACTION_COOLDOWN_MS) {
    return;
  }

  // 2. German compression failure message ("Chatverlauf konnte aufgrund eines API-Fehlers nicht komprimiert werden.")
  if (RE_COMPRESS_FAIL_DE.test(recentBuffer)) {
    germanFailStreak += 1;
    awaitingCompression = true;

    if (germanFailStreak < 3) {
      sendSlashCommand('/compress');
    } else if (germanFailStreak === 3) {
      sendSlashCommand('/compress-fast');
    } else {
      // Stop auto-retrying after 3 consecutive failures + /compress-fast fallback
      recentBuffer = '';
    }
    return;
  }

  // 3. Red API context overflow error (with any token numbers)
  if (RE_API_CTX_ERR.test(recentBuffer)) {
    apiErrorStreak += 1;
    awaitingCompression = true;

    if (germanFailStreak >= 3) {
      sendSlashCommand('/compress-fast');
    } else if (apiErrorStreak <= 3) {
      sendSlashCommand('/compress');
    } else {
      recentBuffer = '';
    }
    return;
  }

  // 4. Compression succeeded ("Chatverlauf komprimiert von X auf ~Y Token." or generic success after /compress)
  const matchedExplicitSuccess = RE_COMPRESS_OK_DE.test(recentBuffer) || RE_COMPRESS_OK_EN.test(recentBuffer);
  const matchedGenericSuccess =
    awaitingCompression &&
    !/nicht komprimiert|COMPRESSION_FAILED/i.test(recentBuffer) &&
    /\b(?:komprimiert|compressed)\b/i.test(recentBuffer);

  if (matchedExplicitSuccess || matchedGenericSuccess) {
    apiErrorStreak = 0;
    germanFailStreak = 0;
    awaitingCompression = false;
    sendSlashCommand('/goal resume', RESUME_DELAY_MS);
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

  // Reset retry streaks when the user manually submits input
  if (seq.includes('\r')) {
    apiErrorStreak = 0;
    germanFailStreak = 0;
  }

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
