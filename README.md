[![Github All Releases](https://img.shields.io/github/downloads/janosgit/schrammel_ojd/total.svg)]() [![macOS](https://img.shields.io/github/actions/workflow/status/JanosGit/Schrammel_OJD/BuildAndSignMac.yml?branch=master&label=macOS)](https://github.com/JanosGit/Schrammel_OJD/actions/workflows/BuildAndSignMac.yml) [![Windows](https://img.shields.io/github/actions/workflow/status/JanosGit/Schrammel_OJD/BuildWindows.yml?branch=master&label=Windows)](https://github.com/JanosGit/Schrammel_OJD/actions/workflows/BuildWindows.yml) [![Linux](https://img.shields.io/github/actions/workflow/status/JanosGit/Schrammel_OJD/BuildLinux.yml?branch=master&label=Linux)](https://github.com/JanosGit/Schrammel_OJD/actions/workflows/BuildLinux.yml)

# Schrammel OJD - Model of a modern classic guitar overdrive pedal

Hi! My name is Janos, I like playing e-guitar & tweaking my guitar pedalboard as a hobby, I'm working as an audio software programmer and studied electrical engineering. Coming from this background, I thought that the (guitar/audio) world would need a good sounding, good looking & open source guitar overdrive plugin. 

So... May I introduce to you: The Schrammel OJD. Heavily inspired by the schematics of a modern classic analog pedal, digitally built with my favourite C++ framework [JUCE](https://github.com/juce-framework/JUCE).

Just add it to your FX chain before your digital amp simulation of choice and get that distortion sound that simply fits the mix perfectly.

![](Documentation/Images/OJD_Cubase.png)

## Licence
The OJD plugin and its source code is licensed under a [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html) licence. This licence applies to all parts of this repository except for 

- The external third party dependencies that can be found as git submodules in the `Ext` subdirectory and contain their own licence information. Most notably, the JUCE framework is used under the terms of the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html). All other dependencies are under permissive licences compatible with both the GPLv3 and the AGPLv3. As a consequence, the distributed OJD plugin binaries, which combine all of these parts, are subject to the terms of the AGPLv3 as well.
- The Windows installer, found in the `Deployment/Windows` subdirectory, which is licensed under a [LGPLv3](https://www.gnu.org/licenses/licenses.en.html#LGPL) licence as the distributed versions of the installer will contain the closed source Microsoft Visual C++ redistributable runtime library installer

## How to get the OJD? 🤷‍♀️🤷‍♂️

The plugin is currently in a late, mostly stable beta phase. To download the latest build, go to [my website](https://schrammel.io) and download it for free or alternatively browse the releases directly here on GitHub. Feeback is welcome, you can reach me via the contact via my website or post issues here on GitHub! 

The OJD is currently available for Mac OS and Windows as VST3 and AU (Mac OS only) plugin. An AAX version is built from source as well, using the AAX SDK that comes with JUCE.

## Code signing policy
Free code signing for the Windows version provided by [SignPath.io](https://signpath.io), certificate by [SignPath Foundation](https://signpath.org).

- Committers and reviewers: [Janos Buttgereit](https://github.com/JanosGit)
- Approvers: [Janos Buttgereit](https://github.com/JanosGit)

**Privacy:** When the plugin is loaded, it requests a small file from schrammel.io to check for update announcements and other news. The plugin does not add any personal or usage data to this request, but as with any web request, the server sees your IP address. The plugin itself does not transfer any other information to other networked systems.

On Windows, the user interface is displayed by the Microsoft Edge WebView2 Runtime, a component by Microsoft. It includes Microsoft Defender SmartScreen and collects and sends information, such as diagnostic data and crash reports, to Microsoft as described in the [Microsoft Privacy Statement](https://www.microsoft.com/privacy/privacystatement) and in Microsoft's [information on data and privacy in WebView2](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/data-privacy). Optional diagnostic data can be turned off in the Windows settings under "Diagnostics & feedback".

## Thank goes out to...
1. My long time good friend and band mate [Henning Oskamp](http://www.henningoskamp.de) for his incredible work on the user interface and website design. The plugin would not look half as good if I had tried designing it ❤️
2. My employer [sonible](https://www.sonible.com) for supporting me to work on open source projects beneath my job and for promoting this project through a [blog article](https://www.sonible.com/blog/ojd-open-source-plugin/)

## How to build the plugin from source

The OJD is a free open source plugin, there is no license key required. Beneath downloading the ready-to-use installers, you can always build it yourself from sources if you are familiar with all those software development stuff. The project is based on a CMake build script.

There are various ways to build a CMake-based project. For all of them you need CMake 3.22 or newer being installed on the system, along with suitable platform specific build tools with C++23 support – I currently use the Xcode 26 toolchain for macOS builds, Visual Studio 2026 with the clang-cl compiler for Windows and GCC 15 for Linux. For Windows builds, it's expected to use the Visual Studio 2026 generator, which needs CMake 4.2 or newer. Furthermore [Node.js](https://nodejs.org) needs to be installed to build the user interface, which is a web page shown in a web view. On Windows, the WebView2 NuGet package is needed as well, on Linux the WebKitGTK development package. See [WebUI/README.md](WebUI/README.md) for details.

### Do it all from the command line
Of course, you don't even need to open an IDE to build the plugin. You can trigger the build completely from the command line and give CMake the freedom to chose whatever it sees as the suitable default generator for your platform. On macOS and Linux type
```
cmake -DCMAKE_BUILD_TYPE=Release -B build
```
or on Windows type
```
cmake -DCMAKE_BUILD_TYPE=Release -B build -G "Visual Studio 18 2026"
```
to configure a release build in the `build` subdirectory. Then call
```
cmake --build build
```
to let CMake start the build it configured in the previous step. These are all basic CMake commands, if you are interested in more details, you'll find a lot information on the internet.

This is basically how I trigger the builds for my GitHub actions based build pipeline used to build the plugin that you download. For more details look into the platform specific `.github/workflows/Build*.yml` files.

### Run the unit tests
The unit tests for the DSP code are found in the `Test` folder. They are based on [Catch2](https://github.com/catchorg/Catch2) version 3, which needs to be installed on the system, e.g. via `brew install catch2`. They are not built by default, so enable them when configuring the build
```
cmake -DCMAKE_BUILD_TYPE=Debug -DOJD_BUILD_TESTS=ON -B build
cmake --build build --target OJD-Tests
ctest --test-dir build --output-on-failure
```

### Use a CMake capable IDE
On Windows you can directly open the CMake project in Visual Studio 2026. When doing so, Visual Studio will create a project based on the ninja build system for you automatically and you can compile and work with it just like you would do with a ususal Visual Studio solution.

For macOS, Linux and of course also for Windows you can use Jet Brains CLion IDE, which is what I use for the development of the plugin myself. Note that on Windows you should supply the -G "Visual Studio 18 2026" command in the CMake preferences in order to use the Visual Studio generator from CMake.
