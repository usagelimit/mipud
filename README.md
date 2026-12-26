# MIPUD

Windows x64 developer preview. A tiny native compiler for repeated box geometry. [Downloads](https://github.com/usagelimit/mipud/releases) | [Roadmap](MIPUD-PLAN.md)

Open MIPUD Terminal after setup, or extract the portable ZIP and open CMD in that folder. Use fresh output names. The terminal shortcut works from the installation folder. Setup does not modify global PATH.

    mipud check station.mip
    mipud obj station.mip platform.obj
    mipud luau station.mip platform.luau

Import OBJ in a 3D editor. The Luau output is a script that creates anchored Parts under a model in Workspace when run. Review in an empty Studio test place first. Studio compatibility and rendering have not been tested. Target precision and size limits may change geometry.

## Agent quick reference

Write only the recipe. One row per group, Y up, center position, positive full dimensions. Optional repeat count includes the first box. Last three numbers are offsets per copy. Use simple ASCII identifiers beginning with a letter. # begins a comment. Maximum 100000 boxes. Check once, fix the reported line if needed, export locally. Never read the expanded OBJ back into chat.

    box id x y z width height depth [count dx dy dz]
    box step 0 0 0 3 .2 1 12 0 .2 1

## Reproduce

Run ./build.ps1 with PowerShell, Visual Studio C++ x64 tools, Python 3 and recent Inno Setup 6. Optional token test after building: install tiktoken and run python test.py --tokens.

Station fixture: 1073 tokens for 61 explicit MIPUD rows vs 170 for 7 recipes including the comment. Both generate identical OBJ bytes. Check response is 8 tokens. Counts use o200k_base with LF newlines. This measures source and one status message only. Full agent cost, Claude consumption and comparisons with other engines remain unmeasured.
