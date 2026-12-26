# MIPUD product and release plan

Design proposal 0.1 | Windows first | No features or performance claims verified yet

## Product promise

Remove anything that can be proven redundant. Keep authored intent, image and sound quality, controls, timing, physics, accessibility, saves, networking and mod interfaces intact. If an optimization is uncertain, keep the original. If a target cannot represent a feature, stop that export with the asset name, cause and options. Never quietly substitute a cheaper effect.

## Three ways to start

- Existing game. Run a read-only audit on source assets. Get ranked savings, references and previews. Apply selected changes to a separate output folder. No engine migration.
- Model project. Describe or edit a model, inspect it from every side, test animations and export to another engine.
- New game. Install a versioned developer kit with a signed Windows installer or portable archive. Start from a playable template in the editor or terminal. Both call the same local build tools. Claude is optional. Players need neither Claude nor the kit.

## Architecture

A project contains readable .mip files, editable asset recipes, original source media, tests, target settings and a dependency lockfile. Keep generated files and disposable caches separate. Use stable asset IDs across renames. Track licensing, attribution and redistribution rights per dependency.

Parse and type-check once. Translate to an intermediate representation that records gameplay rules, units, input actions, ownership, events and asset references. Check target capabilities before generating code. Start with a small shared subset for triggers, timers, state machines and interactions. Native code and Luau extensions declare supported platforms. Never promise arbitrary C++ to Roblox conversion.

The editor, command line and local MCP server share inspect, patch, check, run, capture, test, profile and package operations. Return structured errors with source locations. Make edits reviewable and reversible. Keep credentials out of projects. Publishing, spending and production changes stay separate from builds.

## Player routes

| Target | Developer output | Player experience | Release test |
|---|---|---|---|
| Windows direct | ZIP with game.exe, required libraries, content and licenses | Extract and double-click | Fresh machine, no SDK, offline for single player, non-admin account |
| Steam | Same tested game plus depot layout, build scripts and launch settings | Install and press Play in Steam | Private branch install, update, verify files, save migration, controller and uninstall |
| Roblox | Studio assets, Luau modules, scene setup and asset ID map | Join through Roblox | Private published place, desktop and touch controls, two clients and server |
| Other engines | Model bundle with materials, rigs, animations and setup notes | Host game handles distribution | Reimport into each named engine version before claiming support |

Steam developers complete partner onboarding, create the app and supply app and depot IDs. Package all launch content, configure prerequisites and executable, upload via SteamPipe, test privately, then prepare the default branch and store page for review. Check current deadlines and disclosures before scheduling launch. Add achievements, cloud saves and invites as separate integrations. Use stable independently compressed chunks so a small edit need not rebuild a giant archive. Measure actual patch downloads.

Roblox runs the experience. Generate separate server, shared and client code with server validation of rewards and purchases. Offer a Studio plugin and optional Rojo project. Preview changes before sync, preserve hand-authored scripts and map uploaded assets to the correct owner. Check permissions and moderation status. First publish privately, then verify eligibility and audience settings before public release. Measure client join time, memory and frame time separately from local file savings.

Later targets include Linux, macOS, browser and mobile. Require real device tests, platform packaging and input support per target. Plan console work only after platform access.

## Model creation

First build editable procedural props and modular kits. Let Claude assemble shapes, curves, bevels, cutouts, UVs, materials, sockets, pivots and collision in a recipe. Use Blender in background mode as an optional authoring tool. Keep it out of player installs. Add sculpted imports, skinning, rig controls, animation clips and optional generative providers later.

Keep an editable master. Export GLB or glTF for interchange and FBX where required. Include scale, axis, material mapping, collision and animation metadata. Validate normals, seams, skin weights, bone transforms, texture channels and target limits. Compare turntables, close-ups, silhouettes and animated poses after import. Validate Roblox props separately from avatars and accessories. A passing file check alone does not certify the result.

## Optimization contract

| Candidate | Automatic only when | Otherwise |
|---|---|---|
| Duplicate content | Bytes and interpretation match, IDs and mutation semantics remain independent | Preserve both |
| Lossless packing | Decoded bytes match and streaming budget passes | Keep original layout |
| Unused assets or code | All entry points including dynamic loads, saves, mods and network events are accounted for | Retain uncertain references |
| Procedural reconstruction | Pinned generator reproduces exact required data within load and memory budgets | Ship baked data |
| Shared drawing | Visibility, ordering, material state, picking, shadows and animation remain equivalent | Keep separate draws |

No automatic decimation, texture resizing, audio transcoding with loss, frame dropping, feature removal or reduced simulation rates. Preserve original sources. Report savings separately for source, cache, shipped bytes, installed bytes, updates, RAM and VRAM. Never count moving data to a server as compression.

Record a baseline and replay deterministic input before and after each pass. Compare fixed-camera frames, motion sequences, decoded audio, gameplay events, collisions, save round trips and network state. Pin seeds, build versions, hardware and settings. For nondeterministic rendering use repeat runs and flag uncertain differences for review. Tests can catch regressions but cannot prove equivalence for every possible input. Fall back to the baseline on uncertainty. Keep a per-pass report and rollback manifest.

## First public experiment

Build a playable night railway station. Pick up a brass key, unlock a signal box, switch tracks and watch a train arrive. Use repeated lamps and benches, a unique painted sign, glass, dynamic shadows, moving parts, spatial audio and a save point. Export the lever independently for an existing Roblox game. Compare the same puzzle across platforms without claiming identical renderers.

1. Build the model exporter and audit tool. Import the lever into Studio and a second engine. Test pivot, collision and animation.
2. Build the smallest language runtime that runs the puzzle. Export a standalone Windows build. Verify it on a clean PC.
3. Generate the Roblox version. Test two players pulling the lever at once, late joins and reconnects. Verify one authoritative state change.
4. Package a private Steam build. Change one sign, measure the patch and confirm old saves still work.
5. Repeat with independent creators and an unseen game brief before advertising general savings.

## Fair comparison and launch

Run two tracks. Give Claude the same prompt and time budget in fresh sessions to measure ease of creation. Separately use identical assets, scripted cameras, gameplay tests, hardware and release settings to isolate engine overhead. Include Unreal Blueprints, editor setup time, prompt tokens, generated code and reusable libraries in separate columns. Publish failures, median results and raw builds where licenses permit.

Fivefold savings means at most 20% of baseline bytes and separately 20% of authored code under agreed counting rules. If 800 MB of a 1 GB baseline is already irreducible unique content, a 200 MB standalone build is impossible under those assumptions. Publish the attainable floor before promising a ratio.

Launch the free local auditor and model exporter first. Put a playable demo, editable recipes, benchmark reports and a short first-project tutorial on the website. Invite Roblox builders and independent PC developers to try their own projects. Track successful imports, time to first playable build, repeat use and verified regressions with opt-in reporting. Sponsor independent creator tests after outsiders can reproduce results. Publish version support, migration instructions and a bug tracker.

## Platform references

- [SteamPipe build and patch workflow](https://partner.steamgames.com/doc/sdk/uploading)
- [Steam review](https://partner.steamgames.com/doc/store/review_process)
- [Roblox Studio importer](https://create.roblox.com/docs/art/accessories/creating-rigid/importing)
- [Roblox Luau scripts](https://create.roblox.com/docs/tutorials/fundamentals/coding-1/create-a-script)
- [Roblox publishing](https://create.roblox.com/docs/production/publishing/publish-games-and-places)

## Agent budget and evaluation plan

Minimize total tokens per accepted task. Include initial instructions, tool schemas, context reads, generated code, errors, retries, test output and follow-up corrections. Track uncached input, cache reads and writes, output, elapsed time and measured provider usage separately. Never translate a local tokenizer result into Claude account limits.

1. Now: one recipe for a repeated object, local expansion, short status replies, line-level errors, no generated geometry in context.
2. Next: stable group identifiers, scoped inspect, parameter edits with expected-source revision, batched validation and undo. Return only changed groups and a short error with a pointer to full local diagnostics.
3. Add reusable components for benches, stairs, buildings and interactions. Cache compiled components by source and dependency versions. Keep generated assets outside agent searches and fetch tool schemas only on demand.
4. Test whether compact syntax actually helps. Compare explicit rows, loops and component calls including the instructions needed to learn each. Prefer readable syntax when short aliases increase errors. Measure both fresh and repeated tasks.
5. Use unseen tasks for create, edit, debug and port. Run five trials per model/effort under matched tools and context. Report all failures, median and worst successful usage, acceptance rate and total tokens divided by successes. Zero successes fails the benchmark. Require equal quality and functionality before claiming savings.

Release gate: rebuild from source, run regressions, smoke-test install and removal, record checksums. Publish previews separately from stable releases. Before stable, add signing, a clean Windows VM test and real Studio imports. Verify small edits do not force agents to regenerate files or reread entire projects.
