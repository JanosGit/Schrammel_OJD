# Schrammel OJD – guide for coding agents

Guitar overdrive pedal plugin (VST3, AU, AAX) for macOS, Windows and Linux. The DSP and plugin code is C++23 with JUCE,
the UI is a TypeScript web page shown in a `juce::WebBrowserComponent`.

## Required after every C++ change

Build and run the unit tests. **All of them have to pass before the work is done.** This also applies to changes in
`Source/PluginBase`, `Test` and the CMake files.

```bash
cmake -S . -B out/tests -DCMAKE_BUILD_TYPE=Debug -DOJD_BUILD_TESTS=ON -DCOPY_PLUGIN_AFTER_BUILD=FALSE
cmake --build out/tests --target OJD-Tests --parallel
ctest --test-dir out/tests --output-on-failure --no-tests=error
```

- Needs CMake, Node.js, Catch2 3 (`brew install catch2`) and the submodules (`git submodule update --init`). See
  `.github/workflows/RunTests.yml` for the setup on Linux and Windows.
- `out/` is ignored by git. Keep the folder, so that later builds are incremental.
- Don't run `ctest` with `-j`: the tests share one preset folder.
- Never weaken or remove a test just to make it pass. Add tests for new behaviour and bug fixes.
- The tests don't build the plugin targets. After changing the main `CMakeLists.txt`, build one too, e.g. `OJD-VST3_VST3`.

## Where to find things

| Path | Content |
|------|---------|
| `Source/OJDProcessor.*` | Audio processor: signal chain, filter coefficients, latency |
| `Source/OJDParameters.*` | Parameter ids, ranges, defaults and conversions |
| `Source/Waveshaper.h`, `Source/ToneStack.h` | The OJD's own DSP building blocks |
| `Source/OJDWebEditor.*` | Editor: hosts the web view and connects it to the parameters, presets and undo history |
| `Source/OJDMessageOfTheDay.*` | Decides which update or news message is shown |
| `Source/PluginBase/` | Temporary legacy code, see below |
| `WebUI/` | The UI. Read `WebUI/README.md` before changing it |
| `Test/` | Catch2 tests, one file per topic, with helpers in `TestUtils.h` |
| `CMake/` | Generates the git version info shown in the UI |
| `Deployment/` | Installer projects |
| `Ext/` | Submodules (JUCE, nlohmann json). Don't edit them |

## PluginBase is temporary

`Source/PluginBase` (mostly namespace `jb`) was ported from a discontinued library. The goal is to rewrite the plugin code step by
step until it's gone.

- Don't add new features or new dependencies on it. Put new code in `Source/` and prefer plain JUCE or the standard library.
- Replace one piece at a time, in its own change. Don't start a rewrite as a side effect of another task.
- Make sure that tests cover the current behaviour before replacing a piece, and delete the old code once it's unused.

## Things that must not break

- **Saved sessions and presets:** keep the parameter ids, ranges and meanings, the format of the plugin state and preset files,
  the preset folder, and the plugin and manufacturer codes in `CMakeLists.txt`.
- **Real-time safety:** no allocations, blocking locks, file access or logging in `processBlock`. Filter coefficients
  are calculated in `parameterChanged` and handed over with a try-lock.
- **Latency:** the value reported to the host has to match the delay of the signal chain, the bypass relies on it.

## Changes that touch several places

- **New `.cpp` file:** add it to the source lists in both `CMakeLists.txt` and `Test/CMakeLists.txt`.
- **New parameter:** `OJDParameters`, `OJDProcessor`, a relay and an attachment in `OJDWebEditor`, and a control with the
  same relay name in `WebUI/src/main.ts`. Declare relays before `webView`.
- **New web UI file that isn't bundled into the JS or CSS** (font, image): list it in `WebUI/CMakeLists.txt`.
- **Window size:** only change `WebUI/src/window-size.css`, the C++ header is generated from it.

After web UI changes, run `npm run build` in `WebUI`. It checks the SVG ids and the types. Run `npm ci` first if
`node_modules` is missing.

## Conventions

- Follow the style of the surrounding code: JUCE formatting (4 spaces, `foo (bar)`, braces on their own line), explicit
  `juce::` prefix and `#pragma once` in headers.
- New source files, including CMake and web UI files, start with the GPL header. Use the current year, not the year of the
  surrounding files. Keep the original year when moving existing code into a new file.
- CI builds the plugin with warnings as errors on all three platforms, so don't introduce new ones.
- Add changes that users notice to the `develop` section of `CHANGELOG.md`.
- Work is based on `develop`, `master` is the release branch.
- Commit messages are in the past tense and should preferably start with the affected component: `Waveshaper: Fixed …`. Only
  leave it out if no single component fits, e.g. for changes across the whole project.
