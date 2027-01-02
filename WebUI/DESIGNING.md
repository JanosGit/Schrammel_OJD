# Working on the OJD's design

The UI of the plugin is a web page, so you can work on it in a browser with HTML, CSS, SVG and TypeScript. You don't need to
build the plugin, and you don't need any C++ tools.

## Setup

You need git and the current LTS version of [Node.js](https://nodejs.org). Accept the invitation to the
repository on GitHub first, then:

```bash
git clone https://github.com/JanosGit/Schrammel_OJD.git
cd Schrammel_OJD
git switch develop
cd WebUI
npm install
npm run playground
```

This opens the playground at http://localhost:5173/playground/. Stop it with Ctrl+C. You can ignore the `Ext` folder, its
contents are only needed for the plugin.

## The playground

It shows the UI in a frame with the size of the plugin window. A mock takes the place of the plugin, so the knobs, presets,
undo and the save dialog work, but there's no sound. On the left you can choose:

- **Message:** what the plugin shows when it's opened, e.g. the welcome text or an update
- **Presets:** a few, none, many or some with very long names
- **Saving a preset:** works or fails. A name with a `/` always fails, as in the plugin.
- **Window height:** or drag the corner of the plugin window. The plugin keeps the aspect ratio.
- **Pro Tools highlight:** the glow around a control that Pro Tools has marked
- **Automation:** moves all controls, as a DAW can do while it plays

CSS changes appear as soon as you save. Other changes reload the page. The settings are part of the address, so you can send
a link like `/playground/?message=update&presets=many` to someone who runs the playground too.

## Where to find things

| What | Where |
|------|-------|
| Styles and animations | `src/style.css` |
| Front of the pedal | `src/assets/pedal.svg` |
| Back of the pedal, the settings page | `src/assets/backside.svg` |
| Markup of everything else | `index.html` |
| Behaviour of the controls | `src/controls/`, `src/*.ts` |
| Texts and presets of the mock | `playground/mock/scenarios.ts` |

[README.md](README.md) explains how the parts work together.

## What to keep in mind

- **Ids in `pedal.svg`:** the code finds the knobs and switches by their id. SVG editors like to rename or remove ids when
  exporting, `npm run build` tells you if one is missing.
- **New images and fonts** have to be listed in `WEBUI_OUTPUT_FILES` in `CMakeLists.txt`, otherwise the build fails. Import
  them from the code or CSS, and don't use a `public` folder. SVG, PNG, TTF and WOFF2 files work, other formats need a
  change in the C++ code. Make sure that their licence allows to publish them in an open source project.
- **No content from the internet:** no web fonts, CDNs or remote images. The plugin has to work offline.
- **Window size:** it's defined in `src/window-size.css`. Keep the format of that file. Mention it in the pull request if you
  change it, as the plugin has to be built again.
- **Knobs have no transition**, because they have to follow the mouse and automation without lag.
- **Browsers:** the plugin uses the web view of the operating system: WebKit, the engine of Safari, on macOS and Linux, and
  the engine of Edge on Windows. Check your changes in Safari and in Chrome or Edge. Older versions of macOS have older
  versions of WebKit, so look up new CSS features on [caniuse.com](https://caniuse.com) and add a fallback if Safari
  supports them only since recently.
- **Filters in `pedal.svg`:** Safari ignores CSS filter functions like `drop-shadow()` or `blur()` on elements inside of an SVG.
  Use an SVG `<filter>` instead, like the shadows in the graphic do.

These things need a change in the C++ code. Describe what you need in an issue or the pull request:

- new knobs, switches or other parameters
- new information from the plugin, e.g. a level meter
- a different behaviour of presets, undo or messages

## Sending your changes

`develop` and `master` only change through pull requests, so always work on your own branch.

1. Create a branch from the latest `develop`: `git switch develop && git pull && git switch -c new-knobs`
2. Commit your changes. Messages are in the past tense and start with the component: `WebUI: Changed the colour of the knobs`
3. Run `npm run build`. It finds wrong ids, type errors and files missing in the list.
4. Push the branch with `git push -u origin new-knobs` and open a pull request. Select `develop` as its base, GitHub suggests
   `master`. Screenshots help, and so does a playground link for each
   situation to look at.

GitHub builds the plugin for each pull request. To try it in a DAW, open the checks of the pull request and download the build
output. On macOS, the system might block such a build, as only the installers are notarized.

## Working with Claude Code

Start it in the `WebUI` folder. It reads the rules for this project from [AGENTS.md](AGENTS.md) and the one in the main folder.
