# PluginBase

The files in this folder come from [PluginBase](https://github.com/JanosGit/PluginBase), a JUCE module with building blocks for audio plugins. The OJD was
the only plugin that used it, so the parts it needs were moved here in December 2026 and the PluginBase repository was
discontinued. All further development happens here.

The files are based on PluginBase commit [`fe2b2fa`](https://github.com/JanosGit/PluginBase/commit/fe2b2fab017aff01068518f6b77c9c2aa4707a65). The scripts in the
`CMake` folder of this repository, which make the git version info available to the code, come from there too. Look into the
PluginBase repository for the history before the move.

## License

PluginBase was published under the MIT license. The files here are now licensed under the GPLv3 (or any later version), like
the rest of the OJD.

`MessageOfTheDay.h` contains a [contribution](https://github.com/JanosGit/PluginBase/commit/d127f0b4d127e4501eb7a988c74694d2e5408e25) by Billy Messenger, which was
made under the MIT license. This is the original license notice of PluginBase:

```
MIT License

Copyright (c) 2020 JanosGit

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
