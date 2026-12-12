# UI Design

`OJD v2.xd` is the Adobe XD project the plugin's graphics in `BinaryResources/Graphics` were exported from.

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
