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

import { ControlParameterIndexUpdater } from '@juce-framework/webview';

/**
 * Elements carrying this attribute tell the host which parameter is under the mouse.
 *
 * Pro Tools uses that for its automation shortcuts and highlight boxes, see
 * AudioProcessorEditor::getControlParameterIndex. The C++ side receives it through a WebControlParameterIndexReceiver.
 */
export const parameterIndexAttribute = 'data-parameter-index';

/** Starts reporting the parameter under the mouse to the C++ side. */
export function trackControlParameterIndex(): void {
  const updater = new ControlParameterIndexUpdater(parameterIndexAttribute);
  document.addEventListener('mousemove', (e) => updater.handleMouseMove(e));
}

export interface ControlHighlight {
  parameterIndex: number;
  isHighlighted: boolean;
  colour: string;
}

/**
 * Shows which control is highlighted by Pro Tools, e.g. while the automation lane of its parameter is shown.
 *
 * OJDWebEditor forwards AudioProcessorEditor::setControlHighlight as a 'controlHighlight' event.
 */
export function showControlHighlights(): void {
  window.__JUCE__.backend.addEventListener('controlHighlight', (payload) => {
    const { parameterIndex, isHighlighted, colour } = payload as ControlHighlight;
    const control = document.querySelector<SVGElement>(`[${parameterIndexAttribute}="${parameterIndex}"]`);

    if (control === null) return;

    control.style.filter = isHighlighted ? `url(#${updateGlowFilter(control, parameterIndex, colour)})` : '';
  });
}

/**
 * Creates or updates the SVG filter that draws a glow around a control, and returns its id.
 *
 * The CSS function drop-shadow() would be simpler, but WebKit, i.e. the web view on macOS and Linux, ignores it for elements
 * inside of an SVG. Each control has its own filter, as their colours can be different.
 */
function updateGlowFilter(control: SVGElement, parameterIndex: number, colour: string): string {
  const id = `automation-highlight-${parameterIndex}`;
  let filter = document.getElementById(id);

  if (filter === null) {
    // The filter area is larger than the control, to have space for the glow. The first step removes everything that's
    // less than about 2/3 opaque, otherwise the glow would follow the translucent frame around the HP/LP switch. The glow
    // is drawn on top of the control, but without the part that would cover it.
    control.ownerSVGElement!.insertAdjacentHTML(
      'beforeend',
      `<filter id="${id}" x="-20%" y="-20%" width="140%" height="140%" color-interpolation-filters="sRGB">
        <feComponentTransfer result="shape"><feFuncA type="linear" slope="8" intercept="-5" /></feComponentTransfer>
        <feDropShadow dx="0" dy="0" stdDeviation="2" />
        <feDropShadow dx="0" dy="0" stdDeviation="4" />
        <feComposite in2="shape" operator="out" result="glow" />
        <feMerge><feMergeNode in="SourceGraphic" /><feMergeNode in="glow" /></feMerge>
      </filter>`,
    );
    filter = document.getElementById(id)!;
  }

  for (const shadow of filter.querySelectorAll('feDropShadow')) shadow.setAttribute('flood-color', colour);
  return id;
}
