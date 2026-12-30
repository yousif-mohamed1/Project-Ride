// Makes a release. See docs/releasing.md.
//   node scripts/release.mjs plan      shows the next version and its notes, and changes nothing
//   node scripts/release.mjs prepare   writes them into a commit on the branch release/vX.Y.Z
//   node scripts/release.mjs publish   on main, after that branch is merged: builds, tests, tags and uploads
import { execFileSync } from 'node:child_process';
import { copyFileSync, existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { delimiter, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { nextVersion, readCommit, releaseNotes } from './version.mjs';

const root = fileURLToPath(new URL('..', import.meta.url));
process.chdir(root);
process.env.PATH = join(root, 'tools/python/Scripts') + delimiter + process.env.PATH;
const read = (program, ...words) => execFileSync(program, words, { encoding: 'utf8' }).trim();
const run = (program, ...words) => { console.log(`> ${program} ${words.join(' ')}`); execFileSync(program, words, { stdio: 'inherit' }); };
const stop = (why) => { console.error(why); process.exit(1); };

const VERSION_LINE = /(project\(ProjectRide VERSION )(\d+\.\d+\.\d+)/;
const cmake = readFileSync('CMakeLists.txt', 'utf8');
const version = VERSION_LINE.exec(cmake)[2];
const tagExists = (tag) => read('git', 'ls-remote', '--tags', 'origin', `refs/tags/${tag}`) !== '';

function plan() {
  run('git', 'fetch', '--quiet', 'origin', 'tag', `v${version}`, '--no-tags');
  const commits = read('git', 'log', '--no-merges', '--reverse', '--format=%B%x00', `v${version}..HEAD`)
    .split('\0').map((text) => readCommit(text.trim())).filter(Boolean);
  const next = nextVersion(version, commits);
  if (!next) stop(`Nothing for players has changed since ${version}, so there is nothing to release.`);
  return { next, notes: releaseNotes(commits) };
}

function clean() {
  if (read('git', 'status', '--porcelain')) stop('There are changes that are not committed. Commit or remove them first.');
}

function prepare() {
  clean();
  const { next, notes } = plan();
  run('git', 'switch', '-c', `release/v${next}`);
  writeFileSync('CMakeLists.txt', cmake.replace(VERSION_LINE, `$1${next}`));
  const title = '# Changelog\n\nEvery release, newest first. The numbers follow [Semantic Versioning](https://semver.org).\n';
  const old = existsSync('CHANGELOG.md') ? readFileSync('CHANGELOG.md', 'utf8').slice(title.length) : '';
  writeFileSync('CHANGELOG.md', `${title}\n## ${next} (${new Date().toISOString().slice(0, 10)})\n\n${notes}${old}`);
  run('git', 'add', 'CMakeLists.txt', 'CHANGELOG.md');
  run('git', 'commit', '-m', `chore(release): Prepare v${next}`);
  console.log(`\nRead CHANGELOG.md, push the branch, merge it into main, and then run: node scripts/release.mjs publish`);
}

function publish() {
  clean();
  if (read('git', 'branch', '--show-current') !== 'main') stop('A release is made from main.');
  run('git', 'fetch', '--quiet', 'origin', 'main');
  if (read('git', 'rev-parse', 'HEAD') !== read('git', 'rev-parse', 'origin/main')) stop('main is not the same as on GitHub. Pull or push first.');
  const tag = `v${version}`;
  if (tagExists(tag)) stop(`${tag} is already released. Run "node scripts/release.mjs prepare" for the next one.`);
  const notes = new RegExp(`^## ${version.replaceAll('.', '\\.')} .*\\n([\\s\\S]*?)(?=^## |(?![\\s\\S]))`, 'm').exec(readFileSync('CHANGELOG.md', 'utf8'))?.[1].trim();
  if (!notes) stop(`CHANGELOG.md says nothing about ${version}.`);

  const folder = mkdtempSync(join(tmpdir(), 'project-ride-'));
  try {
    writeFileSync(join(folder, 'notes.md'), notes);
    writeFileSync(join(folder, 'tag.txt'), `Release ${version}\n\n${notes}\n`);
    // The tag comes before the build, so the exe says 0.32.0 and not 0.32.0+1a2b3c4. It is only pushed when all is well.
    run('git', 'tag', '-a', tag, '--cleanup=verbatim', '-F', join(folder, 'tag.txt'));
    try {
      run('cmake', '--preset', 'release', '--fresh');
      run('cmake', '--build', '--preset', 'release', '--clean-first');
      run('ctest', '--preset', 'release', '-j', '6');
      const says = read('powershell', '-NoProfile', '-Command', '(Get-Item build/ProjectRide.exe).VersionInfo.ProductVersion');
      if (says !== version) throw new Error(`The exe says it is ${says}, not ${version}`);
    } catch (error) {
      run('git', 'tag', '-d', tag);
      throw error;
    }
    const exe = join(folder, `Project-Ride-${version}.exe`);
    copyFileSync('build/ProjectRide.exe', exe);
    run('git', 'push', 'origin', tag);
    run('gh', 'release', 'create', tag, exe, '--verify-tag', '--title', `Project Ride ${version}`, '--notes-file', join(folder, 'notes.md'));
  } finally {
    rmSync(folder, { recursive: true, force: true });
  }
}

const jobs = { plan: () => { const { next, notes } = plan(); console.log(`${version} -> ${next}\n\n${notes}`); }, prepare, publish };
const job = jobs[process.argv[2]];
if (!job) stop('Use: node scripts/release.mjs plan | prepare | publish');
try { job(); } catch (error) { stop(error.message); }
