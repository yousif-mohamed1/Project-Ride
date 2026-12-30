// The next version of the game follows from its commits (semver.org, conventionalcommits.org).
import test from 'node:test';
import assert from 'node:assert/strict';
import { nextVersion, problem, readCommit, releaseNotes } from '../scripts/version.mjs';

const commits = (...messages) => messages.map(readCommit);

test('before 1.0 a breaking change raises the middle number and the rest the last one', () => {
  assert.equal(nextVersion('0.31.0', commits('fix(menu): Stop the crash')), '0.31.1');
  assert.equal(nextVersion('0.31.4', commits('feat(menu): Add keys', 'fix(menu): Stop the crash')), '0.31.5');
  assert.equal(nextVersion('0.31.4', commits('fix(menu): Stop the crash', 'chore(repo)!: Remove the old game')), '0.32.0');
});

test('from 1.0 on the numbers mean breaking, feature and fix', () => {
  assert.equal(nextVersion('1.2.3', commits('fix(menu): Stop the crash')), '1.2.4');
  assert.equal(nextVersion('1.2.3', commits('fix(menu): Stop the crash', 'feat(menu): Add keys')), '1.3.0');
  assert.equal(nextVersion('1.2.3', commits('feat(save): Change the file\n\nBREAKING CHANGE: Old files do not load')), '2.0.0');
});

test('work that players never see makes no release', () => {
  assert.equal(nextVersion('0.31.0', commits('docs(readme): Correct a line', 'ci(github): Run the tests')), null);
  assert.throws(() => nextVersion('0.31', []), /not a version/);
});

test('a wrong message is explained and a right one is accepted', () => {
  assert.equal(problem('fix(menu): Stop the crash\n\n## Cause\n- The list got shorter'), '');
  assert.equal(problem('Merge fix/menu into main'), '');
  assert.match(problem('Version 31: the whole game in C++'), /type\(scope\)/);
  assert.match(problem('fixed(menu): Stop the crash'), /type\(scope\)/);
  assert.match(problem('fix(menu): stop the crash'), /capital/);
  assert.match(problem('fix(menu): Stop the crash.'), /full stop/);
  assert.match(problem(`fix(menu): ${'A'.repeat(70)}`), /72/);
});

test('the notes hold what players notice, and a breaking change only once', () => {
  const notes = releaseNotes(commits('feat(menu): Add keys', 'fix(ride): Pause', 'docs(readme): Correct a line', 'feat(save)!: Change the file'));
  assert.equal(notes, '### Breaking changes\n\n- Change the file\n\n### New\n\n- Add keys\n\n### Fixed\n\n- Pause\n');
});
