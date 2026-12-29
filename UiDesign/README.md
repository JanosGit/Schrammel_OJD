# UI Design

`OJD v2.xd` is the Adobe XD project the plugin's graphics come from: `WebUI/src/assets/pedal.svg` is generated from it with
the script described below, `WebUI/src/assets/backside.svg` was exported by Adobe XD.

## Exporting SVG without Adobe XD

Adobe XD is in maintenance mode. `xd2svg.py` converts the artboard to SVG without it. It needs only Python 3:
an `.xd` file is a zip archive, and the artboard is stored as JSON inside it.

Every XD layer becomes an SVG element with an `id` derived from the layer name, e.g. `Bypass_On` or
`Knopf_LP`. If a name occurs more than once, the parent's id is prefixed, e.g. `Bypass_On__Knopf_Bypass`.
The original name is kept in `data-name` where it differs from the id.

Shadows and blurs are translated the same way XD's own SVG export does it. Converting the whole artboard gives
an image that matches XD's `preview.png` within 0.1 / 255 per pixel on average, rendered by librsvg.

```bash
# Show the layer tree, including which layers are hidden
python3 UiDesign/xd2svg.py "UiDesign/OJD v2.xd" --list

# The pedal in its default state (LP, bypass off), cropped to the pedal including its shadow
python3 UiDesign/xd2svg.py "UiDesign/OJD v2.xd" -o pedal.svg --crop --root Pedal \
    --show "Pedal_Housing/*" --show "Poti_*" --show LED_WhiteState \
    --show LP --show Knopf_LP --hide HP --show "Bypass_Off/Knopf_Bypass"
```

The layer visibility saved in `OJD v2.xd` is the designer's last working state, not a usable pedal: the knob
labels, the potentiometers and the LP state are hidden, and the backside (`Rückseite`) covers the pedal. Use
`--show` and `--hide` to pick the layers, as above. `--keep-hidden` writes hidden layers with `display="none"`
instead of leaving them out, so a web UI can switch between states such as `Bypass_On` and `Bypass_Off`. The web UI's
`WebUI/src/assets/pedal.svg` is generated that way, see `WebUI/README.md` for its command. See `--help` for all
options.

Not supported, because the OJD design doesn't use them: text layers, images, symbols and background blur. The
converter prints a warning if it meets one of them.
