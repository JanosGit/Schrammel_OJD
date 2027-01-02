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

import { MockBackend } from './MockBackend';
import { parseScenario } from './scenarios';

declare global {
  interface Window {
    /** Only exists while the page is connected to the mock. The playground uses it to control the mock. */
    ojdMock?: MockBackend;
  }
}

// vite.config.ts adds this script to the page on the dev server only, and runs it before main.ts. A debug build of the
// plugin can load the page from the dev server too. In this case JUCE has already created the real connection.
if (window.__JUCE__ === undefined) {
  window.ojdMock = new MockBackend(parseScenario(location.search));
  window.__JUCE__ = window.ojdMock.createJuceGlobal();

  // The plugin opens links in the default browser instead of leaving the page, see OJDWebEditor::SinglePageBrowser
  document.addEventListener('click', (e) => {
    const link = (e.target as Element).closest<HTMLAnchorElement>('a[href]');
    if (link === null) return;

    e.preventDefault();
    window.open(link.href, '_blank', 'noopener');
  });
}
