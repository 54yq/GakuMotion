# GakuMotion Agent Guidelines

## Branch & Release Model

GakuMotion follows a 5-tier branch and release progression (see [CONTRIBUTING.md](CONTRIBUTING.md)):

- `feature/*` (`feat/<name>`, `fix/<name>`) -> `dev` -> `main` -> `vX.Y.Z` tag -> GitHub Release.
- Land validated integration work on `dev`, merge `dev` into `main` regularly, and keep any hotfixes merged back into `dev`.
- Never commit build outputs, caches, credentials, or unauthorized game assets.

## Build & Verification Entrypoints

- **Native & Importer Builds (`build.ps1`)**:
  - `powershell -NoProfile -File build.ps1 -Target Runtime` — C++ runtime plugin (`build/native/GakuMotion.dll`).
  - `powershell -NoProfile -File build.ps1 -Target NativeAOT` — C# NativeAOT VMD importer (`build/nativeaot/GakuMotion.VmdImporter.Native.dll`).
  - `powershell -NoProfile -File build.ps1 -Target Contracts` — Stage-load contract inputs/checks.
  - `powershell -NoProfile -File build.ps1 -Target All` (or `Frontend`, `Preflight`) — Full plugin, importer, and React UI build (see [BUILD_NOTES.md](BUILD_NOTES.md)).
- **Frontend Build & Tests**:
  - `powershell -NoProfile -File frontend\build.ps1 -Dependencies Ci` — Offline production build for `GakuMotion.UI/` with relative-path and source-map checks.
  - `powershell -NoProfile -File tests\run_frontend_tests.ps1` — TypeScript typecheck, Vitest unit tests, `preview:build`, and production asset gate.
- **Offline C++ & Bridge Contract Tests**:
  - `powershell -NoProfile -File tests\run_web_panel_tests.ps1` — Headless `gakumotion.web-panel/v1` bridge contract tests.
  - `powershell -NoProfile -File tests\run_gui_ux_tests.ps1` — Legacy ImGui UX test suite (`GKMOTION_ENABLE_IMGUI`).
  - `powershell -NoProfile -File tests\run_release_tests.ps1` — Synthetic core, stage-load boundary, and ImGui skeleton syntax checks.
- **Cross-Repo Contract Parity**:
  - `powershell -NoProfile -File tools\check_loader_contracts.ps1` — Verify SHA-256 parity of vendored `GakuLoader` SDK headers.
  - `powershell -NoProfile -File tools\check_contract_parity.ps1` — Verify SHA-256 parity of shared `GakuCharaAdapter` / `RinhaFacialFit` contracts and eye-key tables.

## Documentation & Handoff Hygiene

- Keep long-term architecture, API, format, and user documentation in `docs/` (indexed by [docs/README.md](docs/README.md)).
- Do not add `docs/history/` or point-in-time handoff/review notes to tracked Git.
- Store local-only session handoffs, investigation notes, and point-in-time summaries in `DevAgents/handoffs/` (gitignored via `.gitignore`).

## Safety, Provenance & Boundaries

- Retain dependency licenses and attribution notices (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)). Keep source and parameter provenance accurate.
- Do not deploy to game directories, control a running game, access real user motions/models/captures, publish a Release, or push/modify remote repositories unless explicitly authorized by the current user request.
- Keep user data and unrelated working changes intact. Use synthetic inputs for isolated offline tests.
- Record offline build/test results separately from in-game loading and visual acceptance.
- Make local Git checkpoints after validating requested changes.

This repository has no automatic game-deployment step.
