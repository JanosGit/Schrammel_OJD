; The version is defined in the top level CMakeLists.txt, the CI build passes it on to the installer
#ifndef OJDVersion
  #error Pass the version on the command line, e.g. iscc /DOJDVersion=0.9.9 "OJD Installer.iss"
#endif

[Setup]
AppName=OJD
AppVersion={#OJDVersion}
DefaultDirName={commoncf64}
DefaultGroupName=OJD
OutputBaseFilename="Install OJD" 
DisableDirPage=yes

[Files]
Source: "VST3\OJD.vst3"; DestDir: "{commoncf64}\VST3"; Flags: recursesubdirs
;Source: "AAX\OJD.aaxplugin\*"; DestDir: "{app}\Avid\Audio\Plug-Ins\OJD.aaxplugin"; Flags: recursesubdirs
Source: "vc_redist.x64.exe"; DestDir: {tmp}; Flags: deleteafterinstall

[Run]
Filename: {tmp}\vc_redist.x64.exe; Parameters: "/install /passive /norestart"; StatusMsg: Installing VC++ Redistributables...
