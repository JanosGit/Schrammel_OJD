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

import { defineConfig } from 'vite';

// The plugin embeds the build output into BinaryData (see WebUI/CMakeLists.txt), which needs a file list that
// is known when CMake configures. So the output file names are fixed instead of carrying a content hash:
// dist/index.html, dist/assets/index.js, dist/assets/index.css, the
// font and the images.
export default defineConfig({
  // Relative asset URLs, so the page works when it's served from juce://juce.backend/ as well as from disk
  base: './',

  build: {
    target: 'es2020',
    // Every file of the output has to be listed in WebUI/CMakeLists.txt, so don't split off small assets
    assetsInlineLimit: 0,
    modulePreload: false,
    rollupOptions: {
      output: {
        entryFileNames: 'assets/[name].js',
        chunkFileNames: 'assets/[name].js',
        assetFileNames: 'assets/[name][extname]',
      },
    },
  },

  server: {
    // Debug builds of the plugin with OJD_WEB_UI_DEV_SERVER=ON load the UI from this address
    port: 5173,
    strictPort: true,
  },
});
