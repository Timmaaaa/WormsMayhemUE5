import pty from 'node-pty';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const SCRIPT_DIR = path.dirname(fileURLToPath(import.meta.url));
const LOG_FILE   = path.join(SCRIPT_DIR, 'auto_pilot.log');

// === Auto-Pilot Timing (ms) ===
const COMPRESS_DELAY_MS    = 500;    // Delay before typing /compress or /compress-fast
const RESUME_DELAY_MS      = 600;    // Delay before typing /goal resume after compression
const ENTER_DELAY_MS       = 120;    // Pause between command text and first Enter (\r)
const SUBMIT_ENTER_MS      = 80;     // Second Enter (\r) to submit past Ink slash-autocomplete
const ACTION_COOLDOWN_MS   = 2000;   // Minimum gap between automated commands
const COMPRESS_MAX_WAIT_MS = 60000;  // Safety timeout if spinner hangs without a result message

// === Trigger Patterns ===
const RE_CTRL_Y            = /ctrl\+y/i;
const RE_COMPRESSING       = /Chatverlauf wird komprimiert|Compressing chat history/i;
const RE_API_CTX_ERR       = /Context is too large to send safely after automatic compression\.?\s*Estimated prompt tokens:\s*[\d.,]+;\s*hard limit:\s*[\d.,]+;\s*compression status:\s*COMPRESSION_FAILED_API_ERROR/i;
const RE_COMPRESS_FAIL_DE  = /Chatverlauf konnte aufgrund eines API-Fehlers nicht komprimiert werden\./i;
const RE_COMPRESS_OK_DE    = /Chatverlauf komprimiert von\s+~?[\d.,]+\s+auf\s+~?[\d.,]+\s+Tokens?\.?/i;
const RE_COMPRESS_OK_EN    = /Chat history compressed from\s+~?[\d.,]+\s+to\s+~?[\d.,]+\s+tokens?\.?/i;

const stripAnsi     = (str) => str.replace(/\x1B(?:[@-Z\\-_]|\[[0-?]*[ -/]*[@-~])/g, '');
const normalizeText = (str) => stripAnsi(str).replace(/\r?\n/g, ' ').replace(/\s+/g, ' ');

function logTrigger(event, detail = '') {
  const line = `[${new Date().toISOString()}] ${event}${detail ? ' | ' + detail : ''}\n`;
  try { fs.appendFileSync(LOG_FILE, line, 'utf8'); } catch {}
}

function createTriggerEngine(onDispatch, onCancelPending = () => {}) {
  let recentBuffer = '';
  let lastCtrlYSent = 0;
  let lastActionSent = 0;
  let apiErrorStreak = 0;
  let germanFailStreak = 0;
  let awaitingCompression = false;
  let isCompressing = false;
  let compressStartedAt = 0;
  let goalResumeSent = false; // Strict one-shot latch: prevents /goal resume spam

  function dispatchSlash(cmd, delayMs, reason) {
    lastActionSent = Date.now();
    recentBuffer = '';
    if (cmd === '/compress' || cmd === '/compress-fast') {
      goalResumeSent = false; // Re-arm one-shot resume for this new compression cycle
    }
    logTrigger(`DISPATCH ${cmd}`, `${reason} (delay=${delayMs}ms)`);
    onDispatch({ type: 'slash', cmd, delayMs, reason });
  }

  return {
    getState() {
      return { isCompressing, awaitingCompression, apiErrorStreak, germanFailStreak, goalResumeSent };
    },
    resetStreaks() {
      apiErrorStreak = 0;
      germanFailStreak = 0;
      isCompressing = false;
      goalResumeSent = false;
    },
    feed(rawChunk, now = Date.now()) {
      recentBuffer = (recentBuffer + normalizeText(rawChunk)).slice(-1200);

      // 1. Auto-approve Ctrl+Y prompts
      if (RE_CTRL_Y.test(recentBuffer) && now - lastCtrlYSent > 800) {
        lastCtrlYSent = now;
        recentBuffer = '';
        logTrigger('DISPATCH Ctrl+Y (0x19)', 'Matched RE_CTRL_Y');
        onDispatch({ type: 'ctrly', delayMs: 60, reason: 'RE_CTRL_Y' });
        return;
      }

      // 2. Active compression banner ("Chatverlauf wird komprimiert") -> pause commands & wait
      if (RE_COMPRESSING.test(recentBuffer)) {
        if (!isCompressing) {
          logTrigger('WAIT_COMPRESSING', 'Detected "Chatverlauf wird komprimiert" - holding commands');
          onCancelPending();
        }
        isCompressing = true;
        awaitingCompression = true;
        goalResumeSent = false; // Re-arm one-shot resume once active compression completes
        compressStartedAt = now;
        recentBuffer = '';
        return;
      }

      // 3. German compression failure message -> releases wait lock and triggers retry
      if (RE_COMPRESS_FAIL_DE.test(recentBuffer)) {
        isCompressing = false;
        if (now - lastActionSent < ACTION_COOLDOWN_MS) return;

        germanFailStreak += 1;
        awaitingCompression = true;
        if (germanFailStreak < 3) {
          dispatchSlash('/compress', COMPRESS_DELAY_MS, `RE_COMPRESS_FAIL_DE (streak ${germanFailStreak}/3)`);
        } else if (germanFailStreak === 3) {
          dispatchSlash('/compress-fast', COMPRESS_DELAY_MS, 'RE_COMPRESS_FAIL_DE (streak 3/3 -> fallback)');
        } else {
          logTrigger('HALT_RETRY', 'RE_COMPRESS_FAIL_DE exceeded 3 attempts');
          recentBuffer = '';
        }
        return;
      }

      // 4. Compression succeeded -> releases wait lock and sends /goal resume ONCE
      const matchedExplicitSuccess = RE_COMPRESS_OK_DE.test(recentBuffer) || RE_COMPRESS_OK_EN.test(recentBuffer);
      const matchedGenericSuccess =
        awaitingCompression &&
        !/wird komprimiert|nicht komprimiert|COMPRESSION_FAILED|Compressing/i.test(recentBuffer) &&
        /\b(?:komprimiert|compressed)\b/i.test(recentBuffer);

      if (matchedExplicitSuccess || matchedGenericSuccess) {
        isCompressing = false;
        apiErrorStreak = 0;
        germanFailStreak = 0;
        awaitingCompression = false;
        recentBuffer = '';

        if (!goalResumeSent) {
          goalResumeSent = true;
          dispatchSlash('/goal resume', RESUME_DELAY_MS, matchedExplicitSuccess ? 'RE_COMPRESS_OK (one-shot)' : 'GENERIC_COMPRESS_OK (one-shot)');
        }
        return;
      }

      // 5. While "Chatverlauf wird komprimiert" is active, wait before sending any other command
      if (isCompressing) {
        if (now - compressStartedAt < COMPRESS_MAX_WAIT_MS) {
          return;
        }
        logTrigger('COMPRESS_WAIT_TIMEOUT', `Exceeded ${COMPRESS_MAX_WAIT_MS}ms - releasing wait lock`);
        isCompressing = false;
      }

      if (now - lastActionSent < ACTION_COOLDOWN_MS) {
        return;
      }

      // 6. Red API context overflow error (only when not currently compressing)
      if (RE_API_CTX_ERR.test(recentBuffer)) {
        apiErrorStreak += 1;
        awaitingCompression = true;
        if (germanFailStreak >= 3) {
          dispatchSlash('/compress-fast', COMPRESS_DELAY_MS, 'RE_API_CTX_ERR after 3 German failures');
        } else if (apiErrorStreak <= 3) {
          dispatchSlash('/compress', COMPRESS_DELAY_MS, `RE_API_CTX_ERR (streak ${apiErrorStreak}/3)`);
        } else {
          logTrigger('HALT_RETRY', 'RE_API_CTX_ERR exceeded 3 attempts');
          recentBuffer = '';
        }
      }
    }
  };
}

// Offline verification mode: node qwen_auto_pilot.mjs --test-triggers
if (process.argv.includes('--test-triggers')) {
  const actions = [];
  const engine = createTriggerEngine((evt) => actions.push(evt));
  let t = 10000;

  engine.feed('Chatverlauf wird komprimiert...', t);
  console.log('State while compressing:', engine.getState());

  // Simulated red error arriving during active compression -> must be ignored while waiting
  t += 1000;
  engine.feed('[API Error: Context is too large to send safely after automatic compression. Estimated prompt tokens: 183009; hard limit: 161320; compression status: COMPRESSION_FAILED_API_ERROR.]', t);
  console.log('Actions sent while compressing (expected 0):', actions.length);

  // Compression finishes -> must release wait lock and send /goal resume ONCE
  t += 3000;
  engine.feed('Chatverlauf komprimiert von 181189 auf ~120025 Token.', t);
  // Repeated redraws of the same banner must NOT dispatch /goal resume again
  t += 200;
  engine.feed('Chatverlauf komprimiert von 181189 auf ~120025 Token.', t);
  t += 500;
  engine.feed('komprimiert', t);

  console.log('State after compression:', engine.getState());
  console.log('Total actions (expected 1):', actions.length);
  actions.forEach((a, i) => console.log(`${i + 1}. [${a.type}] ${a.cmd || '0x19'} -> ${a.reason}`));
  process.exit(0);
}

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

let pendingSlashTimer = null;
let pendingEnterTimer = null;
let pendingSubmitTimer = null;

function cancelPendingSlash() {
  if (pendingSlashTimer) { clearTimeout(pendingSlashTimer); pendingSlashTimer = null; }
  if (pendingEnterTimer) { clearTimeout(pendingEnterTimer); pendingEnterTimer = null; }
  if (pendingSubmitTimer) { clearTimeout(pendingSubmitTimer); pendingSubmitTimer = null; }
}

const engine = createTriggerEngine(
  (evt) => {
    if (evt.type === 'ctrly') {
      setTimeout(() => term.write('\x19'), evt.delayMs);
    } else if (evt.type === 'slash') {
      cancelPendingSlash();
      pendingSlashTimer = setTimeout(() => {
        pendingSlashTimer = null;
        // Clear any leftover input in the TUI prompt before writing the slash command
        term.write('\x15');
        term.write(evt.cmd);
        pendingEnterTimer = setTimeout(() => {
          pendingEnterTimer = null;
          term.write('\r');
          // Second Enter ensures Ink submits even if the first \r closed slash-autocomplete
          pendingSubmitTimer = setTimeout(() => {
            pendingSubmitTimer = null;
            term.write('\r');
          }, SUBMIT_ENTER_MS);
        }, ENTER_DELAY_MS);
      }, evt.delayMs);
    }
  },
  cancelPendingSlash
);

term.onData((data) => {
  process.stdout.write(data);
  engine.feed(data);
});

if (process.stdin.isTTY) {
  process.stdin.setRawMode(true);
}
process.stdin.resume();

process.stdin.on('data', (chunk) => {
  let seq = chunk.toString('utf8');
  seq = seq.replace(/\x1b\[13(?:;1)?u/g, '\r').replace(/\x1b\[27;1;13~/g, '\r');
  if (seq.includes('\r')) {
    cancelPendingSlash();
    engine.resetStreaks();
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