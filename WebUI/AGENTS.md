# OJD web UI – guide for coding agents

The rules in the `AGENTS.md` of the main folder apply here too. People who work in this folder are often web designers without
the tools to build the plugin. Read `README.md` for how the page works, and `DESIGNING.md` for the workflow and the limits of
the web view.

## Scope

- For design tasks, only change files in `WebUI`. Don't edit C++ code, `Ext/` or the CI workflows unless the user asks for it.
- If a task needs something new from the plugin, e.g. a parameter or an event, say so and describe the C++ change. Adding it only
  to the mock makes the playground work, but not the plugin.
- Changes that only touch the web UI don't need the C++ unit tests. Changes to `CMakeLists.txt` are covered by CI.

## Required after every change

```bash
npm run build
```

It has to pass. Then check the result in the playground (`npm run playground`, http://localhost:5173/playground/), in the
situations the change affects. They can be opened directly, e.g. `/playground/?message=update&presets=long&height=900`. See
`playground/mock/scenarios.ts` for all values.

## Rules

- The names of relays, events and native functions, and the data they carry, are a contract with `Source/OJDWebEditor.*`.
  Never change only one side.
- `playground/mock` imitates that contract. Update it together with the C++ code. It must never be imported from `src`, so that
  it doesn't become part of the plugin.
- No UI framework and no new runtime dependencies without asking.
- No requests to the internet. Everything has to be part of the build.
- Text from outside, like messages and preset names, is set with `textContent`, never `innerHTML`.
- New fonts and images: list them in `WEBUI_OUTPUT_FILES` in `CMakeLists.txt`. File names have to be unique across all folders.
- Keep the ids in `src/assets/pedal.svg`, and the format of `src/window-size.css`.
- CSS and JavaScript features have to work in the web views of the supported systems, not only in current versions of Chrome.
