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

    // The dev server only serves files from this folder by default, but the font and some graphics are
    // shared with the C++ UI
    fs: { allow: ['.', '../BinaryResources'] },
  },
});
