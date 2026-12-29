import { ControlParameterIndexUpdater } from '@juce-framework/webview';

/**
 * Elements carrying this attribute tell the host which parameter is under the mouse. Pro Tools uses that for
 * its automation shortcuts and highlight boxes, see AudioProcessorEditor::getControlParameterIndex. The C++ side
 * receives it through a WebControlParameterIndexReceiver.
 */
export const parameterIndexAttribute = 'data-parameter-index';

/** Starts reporting the parameter under the mouse to the C++ side */
export function trackControlParameterIndex(): void {
  const updater = new ControlParameterIndexUpdater(parameterIndexAttribute);
  document.addEventListener('mousemove', (e) => updater.handleMouseMove(e));
}

interface ControlHighlight {
  parameterIndex: number;
  isHighlighted: boolean;
  colour: string;
}

/**
 * Pro Tools can highlight the control of a parameter, e.g. while its automation lane is shown. OJDWebEditor
 * forwards AudioProcessorEditor::setControlHighlight as a 'controlHighlight' event, and style.css draws it.
 */
export function showControlHighlights(): void {
  window.__JUCE__.backend.addEventListener('controlHighlight', (payload) => {
    const { parameterIndex, isHighlighted, colour } = payload as ControlHighlight;
    const control = document.querySelector<SVGElement>(`[${parameterIndexAttribute}="${parameterIndex}"]`);

    if (control === null) return;

    control.classList.toggle('automation-highlight', isHighlighted);
    control.style.setProperty('--highlight-colour', colour);
  });
}
