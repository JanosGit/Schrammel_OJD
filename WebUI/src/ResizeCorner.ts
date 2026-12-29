/**
 * The corner at the bottom right that resizes the plugin window, the equivalent of juce::ResizableCornerComponent.
 *
 * JUCE's own corner can't be used: the web view is a native view, which always covers JUCE components. Most hosts let
 * the user resize a VST3 by dragging the window border, but for an AU the corner is the only way.
 *
 * The page can't resize the window itself, so it tells OJDWebEditor how far the corner was dragged. The size limits
 * and the aspect ratio are applied there.
 */
export function setupResizeCorner(): void {
  const corner = document.getElementById('resize-corner')!;
  const { backend } = window.__JUCE__;

  let start = { x: 0, y: 0, width: 0, height: 0 };

  corner.addEventListener('pointerdown', (e) => {
    if (e.button !== 0) return;

    // Without this, the page would stop receiving mouse events once the mouse leaves the corner
    corner.setPointerCapture(e.pointerId);

    // Positions on the screen, as those relative to the page could change while the window is resized
    start = { x: e.screenX, y: e.screenY, width: window.innerWidth, height: window.innerHeight };
    backend.emitEvent('resizeStarted', {});
  });

  corner.addEventListener('pointermove', (e) => {
    if (!corner.hasPointerCapture(e.pointerId)) return;

    // Relative to the size at the start of the drag, because a CSS pixel is not always as large as a JUCE pixel
    backend.emitEvent('resizeDragged', {
      width: (start.width + e.screenX - start.x) / start.width,
      height: (start.height + e.screenY - start.y) / start.height,
    });
  });
}
