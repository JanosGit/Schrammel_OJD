# Windows installer

This folder contains a script for an Inno Setup based installer project. To successfully install on Windows machines, we need to make sure that the Visual C++ Runtime library is installed. This can be handled by the `VC_redist.x64.exe` which is available for free [from Microsoft](https://www.microsoft.com/en-US/download/details.aspx?id=48145). In order to build the compiler, you need to place `VC_redist.x64.exe` manually in the `Bin` subfolder of this repository.

Legal Note: While the plugin itself and the rest of this project is licensed under a GPL v3 license if not stated differently in any subfolder, the Windows installer is licensed under a LGPL v3 license. I do this, as the GPL v3 license does allow dynamically linking against system libraries such as the Visual C++ runtime but does not allow shipping such libraries along with the product.

## Building the installer

The version number has to be passed on the command line: `iscc /DOJDVersion=0.9.9 "OJD Installer.iss"`. The CI build reads it from the top level `CMakeLists.txt`.

## Code signing

The Windows binaries are signed via [SignPath](https://signpath.io) by the `BuildWindows.yml` GitHub workflow. This takes two signing requests: Inno Setup installers cannot be unpacked by SignPath, so the plugin binaries are signed first, then packed into the installer, which is signed afterwards. Pushes to master use the `release-signing` policy and wait for a manual approval of each request. Pull requests from this repository use the `test-signing` policy.

The workflow needs

- the repository secret `SIGNPATH_API_TOKEN`
- the repository variables `SIGNPATH_ORGANIZATION_ID` and `SIGNPATH_PROJECT_SLUG`
- two artifact configurations in the SignPath project with the slugs `plugin` and `installer`. Their content is kept in the `signpath` subfolder. SignPath does not read these files, so changes have to be copied to SignPath manually.
