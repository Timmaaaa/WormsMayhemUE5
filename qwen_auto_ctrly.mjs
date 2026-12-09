import pty from 'node-pty';

const isWin = process.platform === 'win32';
const shell = isWin ? 'qwen.cmd' : 'qwen';
const args = process.argv.slice(2);

const term = pty.spawn(shell, args, {
  name: 'xterm-256color',
  cols: process.stdout.columns || 120,
  rows: process.stdout.rows || 30,
  cwd: process.cwd(),
  env: process.env,
});

// Strip ANSI escape codes to inspect clean prompt text
const stripAnsi = (str) => str.replace(/\x1B(?:[@-Z\\-_]|\[[0-?]*[ -/]*[@-~])/g, '');

let recentBuffer = '';
let lastSent = 0;

term.onData((data) => {
  process.stdout.write(data);

  recentBuffer = (recentBuffer + stripAnsi(data)).slice(-600);
  const now = Date.now();

  // Only inject Ctrl+Y (\x19) when Qwen CLI explicitly displays its Ctrl+Y prompt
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
process.stdin.on('data', (key) => term.write(key));

process.stdout.on('resize', () => {
  term.resize(process.stdout.columns || 120, process.stdout.rows || 30);
});

term.onExit(({ exitCode }) => process.exit(exitCode ?? 0));