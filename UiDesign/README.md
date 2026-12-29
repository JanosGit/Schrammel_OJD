# UI Design

`OJD v2.xd` is the Adobe XD project the plugin's graphics in `BinaryResources/Graphics` were exported from.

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

## Manual modifications to exported assets

Some exported SVGs were edited by hand after the export. When re-exporting an asset from the XD project,
re-apply the modification listed here, or fix the design so it's no longer needed.

### `knob.svg`

The XD export has a 110×113 canvas (`viewBox="0 0 110 113"`), but the knob circle including its stroke is only
110×110 and sits at `y = 1.5 … 111.5`. Its centre (55, 56.5) is therefore not the centre of the canvas.
`OJDLookAndFeel::drawRotarySlider` rotates the knob around the centre of its bounds, so the knob visibly wobbled
while turning.

The root element was changed so the canvas tightly encloses the circle:

```xml
<!-- Exported -->
<svg ... width="110" height="113" viewBox="0 0 110 113">

<!-- Modified -->
<svg ... width="110" height="110" viewBox="0 1.5 110 110">
```

Only the root element was changed; the shapes and the shadow filters (which use absolute `userSpaceOnUse`
coordinates) are untouched.

To make a re-export produce this result directly, the knob artboard in the XD project would need to be 110×110
with the circle centred on it.

### `ledOff.svg`

`ledOn.svg` and `ledOff.svg` are the two states of the bypass LED (`jb::SVGButton`). The LED disc is Ø 47.188 in
both, but the XD exports have different canvases because the canvas includes each state's filter margin:

| File         | Exported canvas   | Disc centre      |
|--------------|-------------------|------------------|
| `ledOn.svg`  | 68.188 × 68.188   | (34.094, 34.094), centred (10.5 glow margin on all sides) |
| `ledOff.svg` | 60.992 × 60.76    | (30.566, 27.170), ~3.2 above centre (drop shadow margin below) |

`jb::SVGButton` renders each SVG scaled to fit the component bounds individually, so the lit LED was drawn ~11%
smaller than the unlit one and its position jumped vertically when toggling bypass.

`ledOff.svg` was changed to use the same canvas and origin as `ledOn.svg`, so the disc is centred at
(34.094, 34.094) in both:

```xml
<!-- Exported -->
<svg ... width="60.992" height="60.76" viewBox="0 0 60.992 60.76">
  <g id="LED_WhiteState" transform="translate(-404.028 -101.424)">

<!-- Modified -->
<svg ... width="68.188" height="68.188" viewBox="0 0 68.188 68.188">
  <g id="LED_WhiteState" transform="translate(-400.5 -94.5)">
```

The shapes and the shadow filters are untouched; the filters use `userSpaceOnUse` coordinates relative to the
elements they are applied to, which are not affected by the outer translation.

To make a re-export produce this result directly, both LED states in the XD project would need to be exported with
identical artboards, with the disc at the same position on each.
