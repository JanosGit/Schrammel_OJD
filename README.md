[![Github All Releases](https://img.shields.io/github/downloads/janosgit/schrammel_ojd/total.svg)]() ![Build](https://github.com/janosgit/schrammel_ojd/workflows/Build/badge.svg)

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

**Privacy:** When the plugin is loaded, it requests a small file from schrammel.io to check for update announcements and other news. The plugin does not add any personal or usage data to this request, but as with any web request, the server sees your IP address. Besides that, the plugin does not transfer any information to other networked systems.

## Thank goes out to...
1. My long time good friend and band mate [Henning Oskamp](http://www.henningoskamp.de) for his incredible work on the user interface and website design. The plugin would not look half as good if I had tried designing it ❤️
2. My employer [sonible](https://www.sonible.com) for supporting me to work on open source projects beneath my job and for promoting this project through a [blog article](https://www.sonible.com/blog/ojd-open-source-plugin/)
3. [JetBrains](https://www.jetbrains.com/?from=schrammel_ojd), a company that builds IDEs that are superior to any other option that I tried out there. I'm very thankful that they support this project with a free license for their CMake IDE Clion!

<a href="https://www.jetbrains.com/?from=schrammel_ojd"><img src="Documentation/Images/icon_CLion.svg" width="15%">

## How to build the plugin from source

The OJD is a free open source plugin, there is no license key required. Beneath downloading the ready-to-use installers, you can always build it yourself from sources if you are familiar with all those software development stuff. The project is based on a CMake build script.

There are various ways to build a CMake-based project. For all of them you need CMake being installed on the system, along with suitable platform specific build tools – I currently use the XCode 13.1 toolchain for macOS builds and Visual Studio 2019 with the clang-cl compiler for Windows. For Windows builds, it's expected to use the Visual Studio 2019 generator. Furthermore Rust build tools need to be installed to build the resvg rendering engine which is included as submodule into this project.

### Do it all from the command line
Of course, you don't even need to open an IDE to build the plugin. You can trigger the build completely from the command line and give CMake the freedom to chose whatever it sees as the suitable default generator for your platform. On macOS and Linux type
```
cmake -DCMAKE_BUILD_TYPE=Release -B build
```
or on Windows type
```
cmake -DCMAKE_BUILD_TYPE=Release -B build -G "Visual Studio 16 2019"
```
to configure a release build in the `build` subdirectory. Then call
```
cmake --build build
```
to let CMake start the build it configured in the previous step. These are all basic CMake commands, if you are interested in more details, you'll find a lot information on the internet. In theory, it's possible to also generate IDE projects that way, but last time I tried it, Xcode had troubles with compiling the resvg rust target and I'm not planing trying to fix that. 

This is basically how I trigger the builds for my GitHub actions based build pipeline used to build the plugin that you download. For more details look into the `.github/workflows/build.yml` file.

### Use a CMake capable IDE
On Windows you can directly open the CMake project in Visual Studio 2019. When doing so, Visual Studio will create a project based on the ninja build system for you automatically and you can compile and work with it just like you would do with a ususal Visual Studio solution.

For macOS, Linux and of course also for Windows you can use Jet Brains CLion IDE, which is what I use for the development of the plugin myself. Note that on Windows you should supply the -G "Visual Studio 16 2019" command in the CMake preferences in order to use the Visual Studio generator from CMake.

## Changelog

0.9.9
- macOS version is now really built as universal binary for Apple Silicon compatibility. The previous 0.9.8 installer
  still only contained an Intel build, which was a mistake. Sorry for that!
- Added a Linux build. It's untested so far, but if you want to try it out, you can download it from the releases page. 
  Feedback is welcome!
- Added an unsigned AAX build. It will only load in Pro Tools developer builds for now, so it's excluded from the installer.
- macOS minimum deployment target is now 10.12 after updating a few dependencies to newer versions.
- Positioning of the bypass LED and knobs have been slightly improved

0.9.8
- macOS version is now built as universal binary for native M1 compatibility
- Changed default parameters to compensate volume drop when first loading the plugin
- Avoid possible audio glitches when modulating parameters fast
- Make stereo processing possible
- Added an info page with version and update info

0.9.7
- Updated Resvg4JUCE dependency to fix crashes reported for older macOS Deployment targets

0.9.6
- Fixed an issue where resizing the plugin window could break the UI layout
- Completely new UI assets
- Added message of the day functionality
- Now using third party SVG rendering library resvg instead of JUCE SVG rendering implementation
- Windows installer now installs VC redistributable