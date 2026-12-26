# MIPUD

Windows x64 developer preview for procedural 3D modeling and a playable game template. [Downloads](https://github.com/usagelimit/mipud/releases) | [Roadmap](MIPUD-PLAN.md)

## Try Emberwatch

    mipud preview watchtower
    mipud play watchtower

Close the viewer to return to CMD. These commands use the built-in recipe when no local watchtower file exists. In the game, collect the floating embers and return to the door before time runs out. A/D circle the tower. W/S move inward or outward. Follow the compass to the nearest target. P pauses, R restarts and Esc closes. The clock starts on movement.

The standalone ZIP includes Emberwatch.exe and world.dat. Keep them together when extracting. No editor or account is needed. Requires Windows x64 and OpenGL.

## Make a variant

    mipud new keep.mip watchtower

Edit keep.mip in a text editor. Here is a three-story version with a blue roof, nine pickups and a 45-second timer.

    watchtower 3 42 345287
    quest 9 45

    mipud check keep
    mipud list keep
    mipud preview keep
    mipud glb keep keep.glb
    mipud play keep
    mipud build keep MyGame

Build creates a new directory with a native player and settings file. Distribute both. Play and build support exactly one watchtower with an optional quest. This release includes one game template.

## Modeling language

Run mipud agent for a compact reference. Each line creates geometry in Y-up coordinates. Colors are six hexadecimal digits. This example creates a pedestal, shaft and pointed cap.

    lathe 0 0 0 48 b69d77 1 0 1 .2 .65 .4 .5 .6
    cylinder 0 .6 0 0 3 0 .5 48 e5daba
    cone 0 3 0 0 4 0 .8 48 327375

- Lathe revolves a sequence of radius and ascending height pairs about Y. Use 3 to 256 sides.
- Cylinder and cone take start and end coordinates, radius, sides and color.
- Watchtower takes 1 to 6 levels, a seed and roof color. Quest takes 1 to 24 embers and 5 to 600 seconds. Some settings may be unwinnable.
- GLB stores named parts, flat faces and vertex colors with one rough material. The viewer lighting is separate. OBJ is geometry only. The tower is an exterior model with intersecting pieces, without a furnished interior or production collision mesh.
- Luau, compact, expand and ASCII remain box-only. The detailed asset has been checked in Blender. Roblox Studio import remains unverified.

## Installation and box tools

Open MIPUD Terminal after setup, or extract the portable ZIP and open CMD in that folder. Use fresh output names. The terminal shortcut works from the installation folder. Since 0.1.1 setup adds MIPUD to your user PATH. Close existing terminal windows and open CMD from Start to use mipud from any folder. The ZIP does not change PATH.

    mipud check station.mip
    mipud obj station.mip platform.obj
    mipud luau station.mip platform.luau

Import OBJ in a 3D editor. The Luau output is a script that creates anchored Parts under a model in Workspace when run. Review in an empty Studio test place first. Studio compatibility and rendering have not been tested. Target precision and size limits may change geometry.

## Model workshop

    mipud demo tower
    mipud new bridge.mip bridge
    mipud preview bridge.mip
    mipud info bridge.mip
    mipud list bridge.mip
    mipud expand bridge.mip rows.mip
    mipud compact rows.mip folded.mip
    mipud help

Choose tower, bridge or stairs. Preview opens a native Windows OpenGL window and holds the command until closed. Drag to orbit, scroll to zoom, right drag to pan. R resets the camera, G toggles the grid and Esc closes. For automation or text output use `mipud ascii bridge.mip`. Transform commands write a new geometry recipe without source comments or formatting. Compact groups consecutive matching boxes with exact linear offsets. File size can increase on short or irregular inputs. Keep the original.

## Agent quick reference

Write only the recipe. One row per group, Y up, center position, positive full dimensions. Optional repeat count includes the first box. Last three numbers are offsets per copy. Use simple ASCII identifiers beginning with a letter. # begins a comment. Maximum 100000 boxes. Check once, fix the reported line if needed, export locally. Never read the expanded OBJ back into chat.

    box id x y z width height depth [count dx dy dz]
    box step 0 0 0 3 .2 1 12 0 .2 1

## Reproduce

Run ./build.ps1 with PowerShell, Visual Studio C++ x64 tools, Python 3 and recent Inno Setup 6. Optional token test after building: install tiktoken and run python test.py --tokens.

Station fixture: 1073 tokens for 61 explicit MIPUD rows vs 170 for 7 recipes including the comment. Both generate identical OBJ bytes. Check response is 8 tokens. Counts use o200k_base with LF newlines. This measures source and one status message only. Full agent cost, Claude consumption and comparisons with other engines remain unmeasured.

## Update or repair

Close running MIPUD commands. Download the newest MIPUD-Setup-x64.exe from Releases and run it under the same Windows account. Choose Update to replace an older version or Repair to reinstall the same version. No uninstall is needed. Start MIPUD Terminal and run `mipud --version`. Updates are manual. An old downloaded installer does not fetch new versions.

Setup replaces the executable and README. Starting with 0.1.1 it keeps an existing station.mip and restores a missing one. Store personal work outside the installation folder. For portable use, extract into a fresh folder.

### Short names

Run `mipud new tower` then `mipud preview tower`. Short names add .mip on creation. Reads prefer the .mip file over an extensionless file. The names tower, stairs and bridge select matching templates unless you specify one explicitly. Other names default to bridge. The demo and ascii commands use visible text with optional foreground color.
