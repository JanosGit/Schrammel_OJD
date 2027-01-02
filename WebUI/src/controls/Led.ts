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

type ToggleState = ReturnType<typeof getToggleState>;

/**
 * The status LED, which shows a toggle parameter but can't be clicked.
 *
 * The lit state is drawn on top of the unlit one and faded in and out by CSS (see `.led-lit` in style.css).
 */
export class Led {
  constructor(
    private readonly state: ToggleState,
    private readonly litElement: SVGGraphicsElement,
    /** The parameter value for which the LED is lit. */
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
