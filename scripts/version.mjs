// Works out the next version from the commits, with Semantic Versioning (semver.org) and Conventional Commits.
// While the version is 0.y.z: a breaking change makes y bigger, everything else z.
// From 1.0.0 on: a breaking change makes the first number bigger, a feature the second, a fix the third.

export const TYPES = ['feat', 'fix', 'refactor', 'perf', 'docs', 'test', 'build', 'ci', 'chore', 'style', 'revert', 'init', 'deploy'];
const SUBJECT = /^([a-z]+)(?:\(([a-z0-9-]+)\))?(!)?: (.+)$/;

// What a commit message says, or null when it does not follow the rules.
export function readCommit(message) {
  const [subject] = message.split('\n');
  const match = SUBJECT.exec(subject);
  if (!match || !TYPES.includes(match[1])) return null;
  const [, type, scope = '', mark, text] = match;
  return { type, scope, text, breaking: Boolean(mark) || /^BREAKING[ -]CHANGE: /m.test(message) };
}

// Why this message is wrong, or an empty text.
export function problem(message) {
  const [subject] = message.split('\n');
  if (/^(Merge|Revert) /.test(subject)) return '';
  const commit = readCommit(message);
  if (!commit) return 'write it as "type(scope): Subject", with one of these types: ' + TYPES.join(', ');
  if (subject.length > 72) return `the first line has ${subject.length} characters, 72 is the most`;
  if (!/^[A-Z0-9]/.test(commit.text)) return 'start the subject with a capital letter';
  if (subject.endsWith('.')) return 'no full stop at the end of the first line';
  return '';
}

// The version after these commits, or null when nothing in them reaches the player.
export function nextVersion(version, commits) {
  const match = /^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)$/.exec(version);
  if (!match) throw new Error(`${version} is not a version like 1.2.3`);
  const [major, minor, patch] = match.slice(1).map(Number);
  const breaking = commits.some((commit) => commit.breaking), feature = commits.some(({ type }) => type === 'feat');
  if (!breaking && !commits.some(({ type }) => ['feat', 'fix', 'perf'].includes(type))) return null;
  if (major === 0) return breaking ? `0.${minor + 1}.0` : `0.${minor}.${patch + 1}`;
  return breaking ? `${major + 1}.0.0` : feature ? `${major}.${minor + 1}.0` : `${major}.${minor}.${patch + 1}`;
}

const GROUPS = [['Breaking changes', (c) => c.breaking], ['New', (c) => !c.breaking && c.type === 'feat'],
  ['Fixed', (c) => !c.breaking && c.type === 'fix'], ['Faster', (c) => !c.breaking && c.type === 'perf']];

export function releaseNotes(commits) {
  return GROUPS.map(([title, belongs]) => {
    const lines = commits.filter(belongs).map((commit) => `- ${commit.text}`);
    return lines.length ? `### ${title}\n\n${lines.join('\n')}\n` : '';
  }).filter(Boolean).join('\n');
}
