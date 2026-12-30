// Checks that commit messages follow the rules, because the next version comes from them.
// Use: node scripts/check-commits.mjs origin/main..HEAD
import { execFileSync } from 'node:child_process';
import { problem } from './version.mjs';

const range = process.argv[2] ?? 'origin/main..HEAD';
const messages = execFileSync('git', ['log', '--format=%h %B%x00', range], { encoding: 'utf8' }).split('\0').map((text) => text.trim()).filter(Boolean);
let wrong = 0;
for (const text of messages) {
  const [, hash, message] = /^(\S+) ([\s\S]*)$/.exec(text);
  const why = problem(message);
  if (why) { wrong++; console.error(`${hash} "${message.split('\n')[0]}": ${why}`); }
}
console.log(`${messages.length} commits checked, ${wrong} wrong`);
process.exitCode = wrong ? 1 : 0;
