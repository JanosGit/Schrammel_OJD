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
 * OJDWebEditor forwards AudioProcessorEditor::setControlHighlight as a 'controlHighlight' event, and style.css draws
 * it.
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
