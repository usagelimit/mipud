[Setup]
AppName=MIPUD
AppVersion=0.1.0
DefaultDirName={localappdata}\Programs\MIPUD
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=dist
OutputBaseFilename=MIPUD-Setup-x64
Compression=lzma2
[Files]
Source: "out\mipud.exe"; DestDir: "{app}"
Source: "station.mip"; DestDir: "{app}"
Source: "README.md"; DestDir: "{app}"
[Icons]
Name: "{userprograms}\MIPUD Terminal"; Filename: "{cmd}"; Parameters: "/K mipud"; WorkingDir: "{app}"
