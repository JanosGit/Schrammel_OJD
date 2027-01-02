## Changelog

develop
- macOS minimum deployment target is now 10.13 which is required for the web browser.
- The UI is now drawn using an embedded web browser, with improved look and interactions.
- The undo and redo buttons are now disabled if there is nothing to undo or redo.
- Fixed presets with a slash in their name disappearing after a restart. Characters that are not
  allowed in file names are now rejected when saving a preset.
- Loading a session no longer creates a preset file if the preset used in the session doesn't exist.
- Fixed a renamed preset file being shown under its old name, and saved again under it, after loading it.
- Fixed the bypassed signal being a few samples earlier than the latency reported to the host.
- Fixed a short level jump when switching the bypass with block sizes above 128 samples.
- Fixed a possible crash when the plugin was removed before the server had answered the update request.
- The Windows plugin and installer are now code signed.

0.9.9
- macOS version is now really built as universal binary for Apple Silicon compatibility. The previous 0.9.8 installer
  still only contained an Intel build, which was a mistake. Sorry for that!
- Added a Linux build. It's untested so far, but if you want to try it out, you can download it from the releases page.
  Feedback is welcome!
- Added an unsigned AAX build. It will only load in Pro Tools developer builds for now, so it's excluded from the installer.
- macOS minimum deployment target is now 10.12 after updating a few dependencies to newer versions.
- Positioning of the bypass LED and knobs have been slightly improved.

0.9.8
- macOS version is now built as universal binary for native M1 compatibility.
- Changed default parameters to compensate volume drop when first loading the plugin.
- Avoid possible audio glitches when modulating parameters fast.
- Make stereo processing possible.
- Added an info page with version and update info.

0.9.7
- Updated Resvg4JUCE dependency to fix crashes reported for older macOS Deployment targets.

0.9.6
- Fixed an issue where resizing the plugin window could break the UI layout.
- Completely new UI assets.
- Added message of the day functionality.
- Now using third party SVG rendering library resvg instead of JUCE SVG rendering implementation.
- Windows installer now installs VC redistributable.