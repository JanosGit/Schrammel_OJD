# OJD web UI

The pedal UI as a web page, shown in a `juce::WebBrowserComponent` by `Source/OJDWebEditor.cpp`. It's
written in TypeScript without a UI framework and bundled by [Vite](https://vite.dev).

If you only want to work on the design, without building the plugin, start with [DESIGNING.md](DESIGNING.md).

## Requirements

[Node.js](https://nodejs.org) (which includes npm). CMake runs `npm ci` and `npm run build` as part of the plugin
build, so you don't need to run them yourself.

## How it fits together

| Web UI                                   | JUCE equivalent                                            |
|------------------------------------------|------------------------------------------------------------|
| `index.html`                             | The editor's component tree, before any child is added     |
| `src/main.ts`                            | The editor's constructor: creates and connects the controls |
| `src/controls/RotaryKnob.ts` etc.        | Component classes                                          |
| `src/Views.ts`                           | Which view is shown: pedal, settings page or message       |
| `src/style.css`                          | LookAndFeel, including animations between states           |
| `getSliderState("drive")`                | The web end of `juce::WebSliderRelay driveRelay { "drive" }` |
| `valueChangedEvent.addListener (...)`    | `AudioProcessorParameter::Listener`                        |
| `sliderDragStarted` / `sliderDragEnded`  | `beginChangeGesture` / `endChangeGesture`                  |
| `getNativeFunction("…")` returns a Promise | Calls a C++ function, the result arrives like a `std::future` |
| `npm run dev` (Vite dev server)          | Hot reloading: saving a file updates the open UI           |

On the C++ side, each parameter has a relay (`WebSliderRelay`, `WebToggleButtonRelay`) whose name matches the
name used in `main.ts`, and a `Web…ParameterAttachment` connecting it to the parameter, like a `SliderAttachment`
connects a `juce::Slider`.

The pedal graphic is `src/assets/pedal.svg`. `main.ts` inlines it into the page, so code can address its layers by id
(`drive-knob`, `bypass-switch-knob`, …) and CSS can animate them:

- **Knobs** rotate through an SVG `transform` attribute, without a transition, so they follow drags and
  automation without lag.
- **Slide switches** have one knob, moved by a CSS transform with a transition, and two backgrounds, one for each
  state. They are drawn on top of each other and crossfaded.
- **The LED** crossfades from the unlit to the lit state.

The pedal is a box made of flat elements in 3D space, which flips around to show its backside. This only uses CSS 3D
transforms, there's no 3D model: `pedal.svg` is the front, `backside.svg` the back, and `src/PedalEdge.ts` builds the
edge from narrow strips along the rounded outline. `src/Jacks.ts` builds the jacks on the sides the same way.

The settings page and the message of the day get their content from C++ in two different ways:

- **Settings page** (`src/SettingsPage.ts`), shown on the backside of the pedal: the version info never changes, so `OJDWebEditor` passes it along when the
  page loads, through `withInitialisationData`.
- **Message of the day** (`src/MessageOfTheDay.ts`): the server's answer can arrive later, so the page calls the native
  function `getMessageOfTheDay` and waits for the result. `Source/OJDMessageOfTheDay.cpp` decides which message to show.

The preset bar (`src/PresetBar.ts`) with the undo and redo buttons only sends events for what the user does. Saving a
preset calls the native function `savePreset` instead, because it can fail, e.g. if the name contains forbidden
characters. The save dialog shows the error then. The presets and the undo history are managed in C++, by
`StateAndPresetManager` and `juce::UndoManager`. When one of them changes, `OJDWebEditor` sends an event with the new
state of the bar.

The resize corner (`src/ResizeCorner.ts`) is part of the page too, because the web view covers JUCE's own corner. It sends
events to `OJDWebEditor`, which resizes the editor.

The size of the window is defined in `src/window-size.css`. The plugin needs it before the page is loaded, so CMake reads the
values from that file and generates the header `WebUILayout.h` for `OJDWebEditor`.

## Building for the plugin

Vite writes `index.html`, `assets/index.js`, `assets/index.css` and the font and images used by the page. The names are fixed in
`vite.config.ts` because `CMakeLists.txt` embeds exactly these files into the binary data target `OJDWebUIData`. The
editor serves them to the web view through `WebBrowserComponent::Options::withResourceProvider`.

## Working on the UI

```bash
cd WebUI
npm install
npm run playground
```

This starts the Vite dev server and opens the playground, which shows the page in a frame with the size of the plugin window,
next to some controls to simulate e.g. an update message or many presets. `npm run dev` only starts the server. The page
itself is at http://localhost:5173.

In a browser there's no C++ side, so a mock takes its place. `playground/mock/MockBackend.ts` creates the `window.__JUCE__`
object and answers the events and function calls of the page like `OJDWebEditor` does. `vite.config.ts` adds it to the page on
the dev server only, it's not part of the build for the plugin. If you change the connection between the page and
`OJDWebEditor`, e.g. for a new parameter, change the mock too.

To see changes live inside a DAW, configure a debug build with `-DOJD_WEB_UI_DEV_SERVER=ON`. The plugin then
loads the UI from the dev server instead of the embedded files, and shows an empty page if the dev server isn't
running. The mock stays inactive there. Don't ship such a build.

`npm run typecheck` checks the TypeScript without building.

## Updating JUCE

The JavaScript end of JUCE's connection between page and plugin is the npm package `@juce-framework/webview`. It has to match
the C++ end in the JUCE submodule. `npm run check-juce` compares them, and prints the command to update the package if it's
outdated. CI runs this check too.

## Editing the graphics

`src/assets/pedal.svg` (the front) and `src/assets/backside.svg` (the back) are the originals: edit them directly, with a
vector graphics editor or a text editor.

`main.ts` looks up the parts of `pedal.svg` by their id, so keep the ids, or update them in `main.ts` too. Ids are
English, in lower case with hyphens, e.g. `drive-knob-pointer`. They share one namespace with the ids in `index.html`, so
the two must not overlap. The size and corner radius of the housing are repeated in `src/PedalEdge.ts`.

`npm run check-svg` finds missing, duplicate and clashing ids. It's also part of `npm run build`, so a broken id fails the
build.

An editor shows all states at once: both backgrounds of each switch, and the lit LED on top of the unlit one. That's
intended, the code only shows the current one.

The jacks aren't part of the graphics. They have to be visible from all sides, so `src/Jacks.ts` builds them.

## Platform notes

- **macOS:** the web UI needs macOS 10.13 or later, which is the deployment target set in `CMakeLists.txt`.
- **Windows:** WebView2, linked statically. The build needs the `Microsoft.Web.WebView2` NuGet package; see the
  Windows CI workflow for how to install it. End users need the WebView2 runtime, which comes with Windows 10/11.
- **Linux:** WebKitGTK (`libwebkit2gtk-4.1-dev` to build). JUCE runs the web view in a subprocess.
