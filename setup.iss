[Setup]
AppName=MIPUD
AppId=MIPUD
AppVersion={#ReleaseVersion}
VersionInfoVersion={#ReleaseVersion}.0
ChangesEnvironment=yes
UsePreviousAppDir=yes
DisableDirPage=auto
DisableReadyPage=no
AppUpdatesURL=https://github.com/usagelimit/mipud/releases
DefaultDirName={localappdata}\Programs\MIPUD
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=dist
OutputBaseFilename=MIPUD-Setup-x64
Compression=lzma2
[Files]
Source: "out\player.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "watchtower.mip"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "out\mipud.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "station.mip"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "README.md"; DestDir: "{app}"
[Icons]
Name: "{userprograms}\MIPUD Terminal"; Filename: "{cmd}"; Parameters: "/K mipud"; WorkingDir: "{app}"

[Code]
var
  ActionName, Previous: String;

function InitializeSetup(): Boolean;
var
  OldNumber, NewNumber: Int64;
begin
  Result := True;
  if not RegQueryStringValue(HKCU,
    'Software\Microsoft\Windows\CurrentVersion\Uninstall\MIPUD_is1',
    'DisplayVersion', Previous) then exit;
  if not (StrToVersion(Previous, OldNumber) and
          StrToVersion('{#ReleaseVersion}', NewNumber)) then exit;
  if OldNumber > NewNumber then begin
    SuppressibleMsgBox('MIPUD ' + Previous + ' is newer. Download the latest installer to repair it.',
      mbError, MB_OK, IDOK);
    Result := False;
    exit;
  end;
  if OldNumber = NewNumber then ActionName := 'Repair'
  else ActionName := 'Update';
  Log('MIPUD ' + ActionName + ' from ' + Previous);
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpReady) and (ActionName <> '') then begin
    WizardForm.PageNameLabel.Caption := ActionName + ' MIPUD';
    WizardForm.NextButton.Caption := ActionName;
    WizardForm.ReadyLabel.Caption :=
      'Installed: ' + Previous + '     Installer: {#ReleaseVersion}' + #13#10 +
      'Replace the program and README. Keep existing .mip files and exports.';
  end;
end;


procedure ManagePath(AddEntry: Boolean);
var
  Value, Folder, Item, Updated: String;
  Items: TArrayOfString;
  I: Integer;
  Found: Boolean;
begin
  Folder := RemoveBackslashUnlessRoot(ExpandConstant('{app}'));
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Value) then begin
    if RegValueExists(HKCU, 'Environment', 'Path') or not AddEntry then exit;
    Value := '';
  end;
  Items := StringSplit(Value, [';'], stAll);
  Updated := '';
  Found := False;
  for I := 0 to GetArrayLength(Items) - 1 do begin
    Item := Items[I];
    if CompareText(RemoveBackslashUnlessRoot(Trim(Item)), Folder) = 0 then begin
      Found := True;
      if AddEntry then exit;
    end else begin
      if Updated <> '' then Updated := Updated + ';';
      Updated := Updated + Item;
    end;
  end;
  if AddEntry then begin
    Updated := Value;
    if (Updated <> '') and (Copy(Updated, Length(Updated), 1) <> ';') then
      Updated := Updated + ';';
    Updated := Updated + Folder;
  end else if not Found then exit;
  if not RegWriteExpandStringValue(HKCU, 'Environment', 'Path', Updated) then
    SuppressibleMsgBox('Could not update your user PATH. Use MIPUD Terminal.', mbError, MB_OK, IDOK);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then ManagePath(True);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usPostUninstall then ManagePath(False);
end;
