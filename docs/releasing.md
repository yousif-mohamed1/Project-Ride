# Making a release

The version is in one place: `project(ProjectRide VERSION ...)` in `CMakeLists.txt`. It follows [Semantic Versioning](https://semver.org), and the script works out the next one from the commits since the last release.

| The commits hold | Now, at 0.y.z | From 1.0.0 on |
|---|---|---|
| a breaking change (`feat!:` or `BREAKING CHANGE:`) | 0.32.0 | 2.0.0 |
| `feat` | 0.31.1 | 1.1.0 |
| `fix` or `perf` | 0.31.1 | 1.0.1 |
| only other types | no release | no release |

Version 1.0.0 is a decision and not a calculation: write it into `CMakeLists.txt` yourself when the game is finished enough to promise that saved options and controls keep working.

## Steps

1. `node scripts/release.mjs plan` shows the next version and its notes. It changes nothing.
2. `node scripts/release.mjs prepare` makes the branch `release/vX.Y.Z` with the new version and `CHANGELOG.md`. Read the notes and make them friendly.
3. Push the branch and merge it into `main`.
4. On `main`: `node scripts/release.mjs publish`. It builds from nothing, runs every test, checks that the exe knows its version, and only then pushes the tag and uploads the exe.

It stops when something is not committed, `main` differs from GitHub, a test fails or the version was released before. You need the [GitHub CLI](https://cli.github.com), signed in.

The game does not look for new versions by itself. Players find them on the releases page.
