/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2026  Janos Buttgereit

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software Foundation,
Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA

 */

import type { getToggleState } from '@juce-framework/webview';
import { parameterIndexAttribute } from './ParameterIndex';

type ToggleState = ReturnType<typeof getToggleState>;

export interface SlideSwitchElements {
  /** The element that reacts to clicks, usually the group containing everything below. */
  clickArea: SVGGElement;
  /** The background of the state the knob is drawn in, in pedal.svg. */
  background: SVGGraphicsElement;
  /** The background of the other state, drawn on top of `background`. */
  alternateBackground: SVGGraphicsElement;
  /** The sliding knob, at its position for the `background` state. */
  knob: SVGGElement;
  /** How far the knob moves right in the alternate state, in SVG units. */
  travel: number;
}

/**
 * A two-state slide switch connected to a WebToggleButtonRelay on the C++ side.
 *
 * The state is shown by setting a CSS class on the click area; style.css defines what that class does and how
 * long the transition takes. That split is a bit like a juce::Button whose LookAndFeel animates between states:
 * the code only says which state we're in, the stylesheet decides what it looks like.
 */
export class SlideSwitch {
  constructor(
    private readonly state: ToggleState,
    private readonly elements: SlideSwitchElements,
    /** The parameter value that corresponds to the alternate background. */
    private readonly alternateValue: boolean,
  ) {
    const { clickArea, background, alternateBackground, knob, travel } = elements;

    clickArea.classList.add('slide-switch');
    background.classList.add('slide-switch-background');
    alternateBackground.classList.add('slide-switch-alternate-background');

    // The knob is wrapped in a group that's moved by CSS. The CSS transform property would replace the knob's own
    // transform attribute, which positions it, so it can't be applied to the knob itself.
    const slider = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    slider.classList.add('slide-switch-knob');
    knob.replaceWith(slider);
    slider.append(knob);

    // A CSS custom property ("variable"), read by style.css
    clickArea.style.setProperty('--travel', `${travel}px`);

    clickArea.addEventListener('click', () => this.toggle());

    state.valueChangedEvent.addListener(() => this.update());
    state.propertiesChangedEvent.addListener(() =>
      clickArea.setAttribute(parameterIndexAttribute, String(state.properties.parameterIndex)),
    );

    this.update();
  }

  private toggle(): void {
    this.state.setValue(!this.state.getValue());

    // Outside the plugin, e.g. in a browser on the Vite dev server, there's no C++ side that sends the new value
    // back. Notify all listeners of this state (this switch and e.g. the LED) right away instead.
    this.state.valueChangedEvent.callListeners();
  }

  private update(): void {
    const isAlternate = this.state.getValue() === this.alternateValue;
    this.elements.clickArea.classList.toggle('alternate', isAlternate);
  }
}
