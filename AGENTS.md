# Retro Sports Clips development guidelines

## Product and layout

This is an MIT-licensed assistant skill and local CLI, not a web service. Only football (soccer) is supported. Normal inspection and rendering are local; `auto` optionally calls a user-selected vision endpoint.

| Path | Responsibility |
| --- | --- |
| `plugins/retro-sports-clips/skills/football/SKILL.md` | Assistant workflow and editorial defaults |
| `plugins/retro-sports-clips/skills/football/references/timeline.md` | User/model JSON plan contract |
| `plugins/retro-sports-clips/skills/football/references/automation.md` | Provider configuration, approval and keys |
| `plugins/retro-sports-clips/skills/football/scripts/reel.py` | CLI, probing, sampling, API calls, compilation, FFmpeg pipeline and output checks |
| `plugins/retro-sports-clips/skills/football/scripts/timeline.py` | Plan validation, inferred motion and scene protocol serialization |
| `plugins/retro-sports-clips/skills/football/scripts/sprites.cpp` | Sprite engine plus shared raster drawing, text and overlay functions |
| `plugins/retro-sports-clips/skills/football/scripts/arcade.cpp` | Footage pixelation and screen tracking; includes `sprites.cpp` with `ARCADE` defined |
| `plugins/retro-sports-clips/skills/football/scripts/sound.py` | Existing procedural soundtrack and event effects |
| `tests/test_reel.py` | Synthetic media integration tests, validation, mocked uploads and native memory checks |
| `.claude-plugin/marketplace.json` | Marketplace registration |
| `plugins/retro-sports-clips/.claude-plugin/plugin.json` | Plugin metadata and release version |

There is no Python package manifest, pip dependency installation, frontend or database. Use the standard library unless a dependency is justified. Do not add a framework merely to reorganize the CLI.

## Setup and verification

Requirements: Python 3.10+, FFmpeg and ffprobe with libx264, and a C++17 compiler. Rendering uses `CXX` if set, otherwise `c++`; current native tests invoke `c++` directly.

Run from the repository root:

```sh
python3 -m unittest discover -s tests -v
claude plugin validate . --strict
```

- Run the full suite for code or plan-protocol changes. It compiles engines and renders generated clips, so it takes longer than pure unit tests. Upload tests mock the network and require no real API keys.
- CI runs the suite on Linux and macOS with Python 3.10 and 3.13. Native checks use ASan/UBSan on Linux and UBSan plus libc++ hardening on macOS.
- Follow `CONTRIBUTING.md` for `pre-commit install` and the gitleaks hook. CI also scans Git history for secrets. Never claim a scan ran unless it did.
- For documentation-only work, check paths, commands and metadata consistency; rerun media tests only if useful to establish the baseline or validate a behavioral claim.
- Generate test footage with FFmpeg using fictitious teams and players. Never add real match footage, source stills, club logos or keys to tests or commits.

## Architecture contracts

- The workflow is `inspect -> contact sheets -> play.json -> render -> MP4 + .check.json`. `auto` automates plan creation and directory iteration.
- Keep the JSON contract synchronized across `timeline.py`, `references/timeline.md`, `SKILL.md`, examples and tests whenever fields or semantics change.
- `timeline.tracks()` emits a positional ASCII protocol consumed by both engines. Change its writer and all affected readers together. Arcade reads extra screen tracks after the shared scene data. Preserve `_` token encoding for spaces and empty labels.
- Event and animation time uses 25 ticks per second; screen tracks use milliseconds; source timestamps use seconds. Keep these conversions explicit. Sprites replay changes pitch time while text uses video time.
- Field coordinates normalize attacks toward the right. Screen tracks remain in the unmirrored source picture and are remapped around detected black bars. Do not mix these spaces.
- Sprites and all overlay text use an effective 180 x 320 art grid. The arcade picture uses 270 x 480. Arcade emits 540 x 960 raw frames; sprites emits 180 x 320. FFmpeg produces 1080 x 1920 using nearest-neighbor scaling.
- Arcade supports narrative-only moments. Sprites requires events describing an attacking move. A source has at most one final shot/outcome sequence in the event model.
- Preserve original input files, prior renders, source hashes, technical validation and exclusive output creation. New behavior must not silently overwrite an output or report.
- `--sound source` preserves encoded source audio unless `--aac` was explicitly selected. Keep duration, offset and encoded-audio hash checks. Silent sources remain silent with source-audio mode.

## Coding and tests

- Keep edits focused; avoid unrelated reformatting of the compact existing Python/C++. Use readable names and explicit control flow in new code.
- Validate untrusted plan types, finite numeric bounds, ordering, text lengths and counts before native processing. Raise actionable errors with `require()`/`ValueError`, not assertions for runtime validation.
- Invoke subprocesses with argument lists, not a shell. Close pipes and clean up child processes and temporary directories on failure.
- New tests should exercise observable behavior or an actual regression: invalid plans, timing, output pixels, source-audio identity, retry recovery or network isolation. Avoid assertions that merely duplicate implementation.
- Test both styles when shared C++ drawing, timeline serialization or frame timing changes. Native parser changes need malformed/truncated input coverage and the existing memory checks.
- Do not use historical patch generators from sibling experimental folders as a build system. Engines are compiled from the shipped C++ source in a temporary job directory for each render.

## Network and secrets

- Only unattended planning should make model calls. Preserve explicit upload/charge approval, HTTPS for remote endpoints, local-only HTTP, custom-host opt-in and redirect refusal.
- Each named provider reads only its own `RETRO_CLIPS_<PROVIDER>_KEY`; custom endpoints read `RETRO_CLIPS_CUSTOM_KEY`. Never forward a different provider's key or put a key in arguments, saved replies or diagnostics.
- Provider entries are configured endpoints, not proof that every model supports images. Keep tests mocked; use real credentials or billable integration checks only with authorization. Verify current provider documentation before changing endpoints or recommending model IDs.
- Keep FFmpeg input format/protocol restrictions and size, duration, resolution and shape limits. Add limits rather than trusting filenames or model output.
- Treat model replies as JSON data, never executable code. Keep recoverable replies for manual correction without logging secrets.

## Product and release discipline

- Defaults in code are arcade, game audio, and optional scoreboard/power overlays off. The assistant workflow defaults to a guessing game. These are separate technical and editorial choices; explicit user requests can override them.
- Change a particular video's narrative, timing, appearance and replay through its plan, not hard-coded engine edits. Inferred sprite movement must not be described as exact tracking.
- Preserve visible credits and watermarks. Use supplied/authorized media; do not fetch protected music or highlights. Follow the active host's music-generation rules for any new music work.
- Technical reports do not establish visual fidelity, factual accuracy, listening quality or publishing approval. Report those reviews separately.
- New sports belong beside `football`; share code when two sports need it. Keep public branding sport-neutral without claiming unsupported sports work.
- Update `CHANGELOG.md` for user-visible changes. On a release, reconcile plugin version and release notes; do not silently publish or push.
- For multi-file work, search for available Ruflo tools as requested by the workspace owner. If unavailable, state that and proceed locally. An explicit `/graphify` request uses the graphify skill integration when available.
