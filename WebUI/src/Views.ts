/**
 * The editor shows one of three views. Like the ActiveView enum of the JUCE component editor, but a TypeScript union
 * type of strings instead of an enum.
 */
export type View = 'pedal' | 'settings' | 'message';

/**
 * Sets the data-view attribute of the body. All the rest, i.e. showing the view and moving the pedal aside, is done by
 * the rules for body[data-view=…] in style.css.
 */
export function showView(view: View): void {
  document.body.dataset.view = view;
}

export function currentView(): View {
  return document.body.dataset.view as View;
}
