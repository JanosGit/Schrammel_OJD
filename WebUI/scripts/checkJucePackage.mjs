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

/**
 * Checks that the npm package @juce-framework/webview is the same as the copy in the JUCE submodule.
 *
 * The package is the JavaScript end of the connection to the plugin, the submodule contains the C++ end. They only fit
 * together for sure if both come from the same version of JUCE.
 *
 * Needs the JUCE submodule, so it's not part of `npm run build`. CI runs it with `npm run check-juce`.
 */
import { existsSync, readdirSync, readFileSync } from 'node:fs';

const installed = new URL('../node_modules/@juce-framework/webview/', import.meta.url);
const submodule = new URL(
  '../../Ext/JUCE/modules/juce_gui_extra/native/typescript/webview-interop/',
  import.meta.url,
);

function fail(message) {
  console.error(message);
  process.exit(1);
}

if (!existsSync(new URL('package.json', submodule))) fail('The JUCE submodule is missing: git submodule update --init');
if (!existsSync(new URL('package.json', installed))) fail('The npm packages are missing: npm ci');

const getVersion = (folder) => JSON.parse(readFileSync(new URL('package.json', folder), 'utf8')).version;
const installedVersion = getVersion(installed);
const submoduleVersion = getVersion(submodule);

if (installedVersion !== submoduleVersion)
  fail(
    `@juce-framework/webview is version ${installedVersion}, but the JUCE submodule needs ${submoduleVersion}. Run this in WebUI:\n` +
      `npm install --save-exact @juce-framework/webview@${submoduleVersion}`,
  );

// JUCE could change the files without a new version number. Line endings depend on the git settings on Windows.
const read = (folder, file) => readFileSync(new URL(`dist/${file}`, folder), 'utf8').replaceAll('\r\n', '\n');
const files = readdirSync(new URL('dist/', submodule)).filter((file) => /\.(js|d\.ts)$/.test(file));
const different = files.filter(
  (file) => !existsSync(new URL(`dist/${file}`, installed)) || read(installed, file) !== read(submodule, file),
);

if (files.length === 0) fail('The JUCE submodule has no built files in dist, does this script need an update?');

if (different.length > 0)
  fail(`@juce-framework/webview ${installedVersion} differs from the JUCE submodule: ${different.join(', ')}`);
