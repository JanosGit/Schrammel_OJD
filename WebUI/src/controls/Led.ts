import type { getToggleState } from '@juce-framework/webview';

type ToggleState = ReturnType<typeof getToggleState>;

/**
 * The status LED. It shows a toggle parameter but can't be clicked. The lit state is drawn on top of the unlit
 * one and faded in and out by CSS (see `.led-lit` in style.css).
 */
export class Led {
  constructor(
    private readonly state: ToggleState,
    private readonly litElement: SVGGraphicsElement,
    /** The parameter value for which the LED is lit */
    private readonly litValue: boolean,
  ) {
    litElement.classList.add('led-lit');
    state.valueChangedEvent.addListener(() => this.update());
    this.update();
  }

  private update(): void {
    this.litElement.classList.toggle('on', this.state.getValue() === this.litValue);
  }
}
