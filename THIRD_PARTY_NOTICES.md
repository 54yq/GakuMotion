# Third-party notices for GakuMotion

GakuMotion's first-party software is covered by the root MIT `LICENSE`.
The source and static-parameter provenance is recorded in `SOURCE_REVIEW.md`.
Original models, textures, motions, audio, recordings and training inputs are not bundled.

## Dear ImGui and embedded stb components

The declared upstream is https://github.com/ocornut/imgui at
`f3f6295d532b98e322691afb8ef418209d963786` (v1.89.4). The included local core
snapshot is fixed by individual SHA256 records. No upstream pristine-byte claim
is made because an independent source object was unavailable locally.

Retain `deps/imgui/LICENSE.txt` (MIT, Omar Cornut) and all original copyright and
license sections in the bundled `imstb_*.h` headers and embedded font source.
The upstream license at the declared commit was reviewed by the Loader staging
reviewer; that confirms the license text, not byte identity of every source file.

## MinHook, HDE32 and HDE64

Retain `include/minhook/LICENSE.txt` and each original source copyright header.
The complete license contains the MinHook and separate HDE32/HDE64 BSD-2-Clause
notices (Tsuda Kageyu and Vyacheslav Patkov). The license text was obtained by the
Loader staging reviewer from:

https://raw.githubusercontent.com/TsudaKageyu/minhook/8af6b4acae5a9388fd742b56fa79ece89d96f823/LICENSE.txt

This retained UTF-8/LF text is normalized; its hash is not presented as the raw
upstream blob hash. The selected local implementation is independently hashed.
The old research notice's “3-Clause” label was inaccurate for these texts.

## KineTexture

Retain `deps/KineTexture/src/KineTexture/LICENSE` and `NOTICE` (Apache-2.0).
The manifest records the original core revision and the separate corrected
NOTICE revision. No game-specific KineTexture export presets or model resources
are bundled in this core-only dependency.

## NumPy scalar float32 trigonometry adaptation

`candidate/csharp/src/GakuMotion.VmdImporter/Core/NativeFloatTrig.cs` transcribes
the scalar operation sequence and coefficients from NumPy 1.26.4. It is a
BSD-3-Clause third-party adaptation, not wholly first-party MIT code.

Retain `candidate/csharp/THIRD_PARTY_NOTICES.md` and
`candidate/csharp/third_party/numpy/LICENSE.txt` with relevant source and any
derived binaries. No NumPy binary or Python runtime is included here.

## Bundled Web UI runtime packages (`GakuMotion.UI`)

The compiled WebView2 frontend (`GakuMotion.UI/assets/*.js`) bundles open-source
JavaScript UI dependencies locked in `frontend/package-lock.json`:

- `react` (`^19.3.1`, MIT) and `react-dom` (`^19.3.1`, MIT)
- `@radix-ui/react-alert-dialog`, `@radix-ui/react-checkbox`,
  `@radix-ui/react-collapsible`, `@radix-ui/react-dialog`,
  `@radix-ui/react-label`, `@radix-ui/react-select`,
  `@radix-ui/react-separator`, `@radix-ui/react-slider`,
  `@radix-ui/react-slot`, `@radix-ui/react-switch`,
  `@radix-ui/react-tabs`, `@radix-ui/react-tooltip` (MIT, plus transitive
  MIT primitives recorded in `frontend/package-lock.json`)
- @remixicon/react (Remix Icon License 1.0)
- `lucide-react` (`^1.73.0`, ISC)
- `clsx` (`^2.1.1`, MIT) and `tailwind-merge` (`^3.7.0`, MIT)
- `class-variance-authority` (`^0.7.1`, Apache-2.0)

Build-time CSS/tooling (`tailwindcss`, `tailwindcss-animate`, `postcss`,
`autoprefixer`, `vite`, `vitest`, `playwright`, `typescript`) are listed in
`frontend/package.json` / `frontend/package-lock.json`; `node_modules` and source
maps are excluded from `GakuMotion.UI` and release packages.

## ozz-animation two-bone IK

The fork runtime with optional sole IK compiles the `IKTwoBoneJob` implementation and its header
dependency closure from ozz-animation 0.16.0, revision
`6cbdc790123aa4731d82e255df187b3a8a808256`.
The imported files match the pinned upstream bytes recorded in
`deps/ozz-animation/UPSTREAM.json`.
Retain `deps/ozz-animation/LICENSE.md` (MIT, Guillaume Blanc) and the original
source copyright and license headers.

Upstream release
[ozz-animation 0.16.0](https://github.com/guillaumeblanc/ozz-animation/releases/tag/0.16.0).

## GakuLoader public plugin SDK

GakuLoader contributors, MIT License. Public C ABI declarations from
[GakuLoader v1.2.1](https://github.com/Gaku-Mod-Tools/GakuLoader/tree/v1.2.1/include)
include GakuRenderCoordination.h and the render-frame service in GakuPlugin.h.
The MIT terms are reproduced below.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## GakuAudio v0.2.0

Copyright (c) 2026 GakuAudio Contributors. MIT.
https://github.com/crested-ezios/GakuAudio/tree/124cbfa7afbab2d3318e4244669f23dcc6f18c90

Motion embeds the engine, Media Foundation decoder, DSP graph, metadata reader,
miniaudio and stb_vorbis. The private adapter uses callbacks from GakuAudioPlugin.cpp.
See deps/GakuAudio/LICENSE and THIRD_PARTY_NOTICES.md (licenses/GakuAudio in binary packages).
