# Contributing to GakuMotion

Thank you for contributing to GakuMotion! Please review the guidelines below before submitting changes.

## Branch Workflow

GakuMotion follows a 5-tier branch and release progression:

- **`feature/*`** (e.g., `feat/<name>`, `fix/<name>`): Independent feature development and experiments; no stability promise.
- **`dev`**: Latest development output integration branch with basic engineering quality (experiments awaiting in-game acceptance remain disabled by default).
- **`main`**: `dev` snapshot validated over time, basically usable. Keep `main` aligned via regular merges from `dev`, and merge any hotfixes back to `dev`.
- **`vX.Y.Z` tag**: Official release source code snapshot that has passed release acceptance.
- **GitHub Release**: Official distribution with an explicit version commitment.

## Contribution Rules

1. **Clean Commits**: Keep commits atomic, well-described, and focused on a single change.
2. **No Build Artifacts or Caches**: Never commit binaries, build outputs (`build/`, `bin/`, `obj/`, `.dll`, `.exe`), temporary logs, or compiler/interpreter caches (`__pycache__/`, `*.pyc`).
3. **No Sensitive Assets**: Do not commit unauthorized game assets, proprietary shaders/models, private research datasets, tokens, credentials, or machine-specific absolute paths.
4. **Validation**: Verify that core unit tests, stage-load checks, and any relevant CLI or orchestrator tests pass cleanly before creating a PR.
