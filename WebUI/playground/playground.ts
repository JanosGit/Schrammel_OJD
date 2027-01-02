/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2027  Janos Buttgereit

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

import { parameterNames, type MockBackend } from './mock/MockBackend';
import { messages, parseScenario, presetLists, saveResults, type Scenario } from './mock/scenarios';
import './playground.css';

const pluginWindow = document.querySelector<HTMLIFrameElement>('#plugin-window')!;
const heightSlider = document.querySelector<HTMLInputElement>('#height')!;
const highlight = document.querySelector<HTMLSelectElement>('#highlight')!;
const automation = document.querySelector<HTMLInputElement>('#automation')!;

/** The settings are kept in the address, so they survive a reload and can be shared as a link. */
const scenario = parseScenario(location.search);
let height = Number(new URLSearchParams(location.search).get('height'));
let heightAtResizeStart = 0;

function loadPluginWindow(): void {
  pluginWindow.src = `/?${new URLSearchParams({ ...scenario })}`;
}

function updateAddress(): void {
  history.replaceState(null, '', `?${new URLSearchParams({ ...scenario, height: String(height) })}`);
}

/** Reads a value from window-size.css. */
function windowSizeProperty(name: string): number {
  return parseFloat(getComputedStyle(document.documentElement).getPropertyValue(name));
}

/** Applies the same limits and aspect ratio as OJDWebEditor::checkBounds. */
function setWindowHeight(newHeight: number): void {
  const presetBarHeight = windowSizeProperty('--preset-bar-height');
  const minHeight = presetBarHeight + windowSizeProperty('--content-min-height');

  height = Math.max(minHeight, Math.round(newHeight) || 0);
  const width = Math.round((height - presetBarHeight) * windowSizeProperty('--content-aspect-ratio'));

  pluginWindow.style.width = `${width}px`;
  pluginWindow.style.height = `${height}px`;
  heightSlider.min = String(minHeight);
  heightSlider.value = String(height);
  document.getElementById('height-output')!.textContent = `${height} px (${width} px wide)`;
  updateAddress();
}

function setupScenarioSelect(key: keyof Scenario, choices: Record<string, { label: string }>): void {
  const select = document.querySelector<HTMLSelectElement>(`#${key}`)!;
  select.append(...Object.entries(choices).map(([value, { label }]) => new Option(label, value)));
  select.value = scenario[key];

  select.addEventListener('change', () => {
    scenario[key] = select.value;
    updateAddress();
    loadPluginWindow();
  });
}

function getMock(): MockBackend | undefined {
  return pluginWindow.contentWindow?.ojdMock;
}

setupScenarioSelect('message', messages);
setupScenarioSelect('presets', presetLists);
setupScenarioSelect('save', saveResults);

highlight.append(new Option('None', '-1'), ...parameterNames.map((name, i) => new Option(name, String(i))));
highlight.addEventListener('change', () => getMock()?.setHighlightedParameter(Number(highlight.value)));
automation.addEventListener('change', () => getMock()?.setAutomationEnabled(automation.checked));
heightSlider.addEventListener('input', () => setWindowHeight(Number(heightSlider.value)));
document.getElementById('reload')!.addEventListener('click', loadPluginWindow);

// Each time the page is loaded it has a new mock, which doesn't know the current settings yet
pluginWindow.addEventListener('load', () => {
  const mock = getMock();
  if (mock === undefined) return;

  mock.onResize = (type, heightFactor) => {
    if (type === 'started') heightAtResizeStart = height;
    else setWindowHeight(heightAtResizeStart * heightFactor);
  };
  mock.setHighlightedParameter(Number(highlight.value));
  mock.setAutomationEnabled(automation.checked);
});

// Saving window-size.css updates the styles without reloading the playground
import.meta.hot?.on('vite:afterUpdate', () => setWindowHeight(height));

setWindowHeight(height);
loadPluginWindow();
