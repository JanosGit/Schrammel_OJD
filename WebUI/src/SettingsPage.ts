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

import backsideUrl from './assets/backside.svg';
import settingsIconUrl from './assets/grommet-icons/settings-option.svg';
import { currentView, showView } from './Views';

/** The object created by OJDWebEditor::getPluginInfo(). */
interface PluginInfo {
  version: string;
  commit: string;
  branch: string;
  buildDate: string;
}

/**
 * Returns the info passed to WebBrowserComponent::Options::withInitialisationData.
 *
 * It's there before the page loads, so unlike a native function call there's no need to wait for it. JUCE wraps each
 * value into an array. Without the plugin, e.g. on the Vite dev server, it doesn't exist.
 */
function getPluginInfo(): PluginInfo | undefined {
  const data = window.__JUCE__.initialisationData as unknown as { pluginInfo?: PluginInfo[] };
  return data.pluginInfo?.[0];
}

/** Fills the settings page, the backside of the pedal, and connects the button that shows and hides it. */
export function setupSettingsPage(): void {
  // These graphics don't need to be changed from code, so plain images are enough, unlike for the pedal
  document.querySelector<HTMLImageElement>('#backside')!.src = backsideUrl;
  document.querySelector<HTMLImageElement>('#settings-icon')!.src = settingsIconUrl;

  const info = getPluginInfo();
  document.getElementById('info-version')!.textContent = info?.version ?? '–';
  document.getElementById('info-commit')!.textContent = info?.commit ?? '–';
  document.getElementById('info-branch')!.textContent = info?.branch ?? '';
  document.getElementById('info-build-date')!.textContent = info?.buildDate ?? '–';
  document.getElementById('info-branch-line')!.hidden = !info?.branch;

  document.getElementById('settings-button')!.addEventListener('click', () => {
    showView(currentView() === 'pedal' ? 'settings' : 'pedal');
  });
}
