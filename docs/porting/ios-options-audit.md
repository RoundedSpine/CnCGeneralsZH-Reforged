# iOS options audit

Static audit of every setting on the Options screen, done without a device. Method:
1. `Tools/optionsmenu_layout.py selfcheck` (every catalog row has its widget in `OptionsMenuClassic.wnd` and its label in `Patch.str`): 96 rows agree.
2. For each of the 96 catalog rows, the GlobalData field it reads and writes was searched for a consumer outside the catalog, the menu, `GlobalData` and `GameLOD`. Rows read by key before GlobalData exists (`DetailedModels`, `HDTextures`, read by `Win32BIGFileSystem` through `getEarlyOptionBool`) and `GraphicsQuality` (read by `GameLOD`) have one; every row has a live reader.
3. Each consumer line was evaluated under the iOS preprocessor configuration (`__APPLE__`, `ZH_PLATFORM_IOS`; no `_WIN32`, `__linux__`, `ZH_MODERN_WATER`) to find options whose every reader is compiled out.
4. Consumers that call Direct3D 11 queries (`Direct3D11_Present_Is_Enabled()` is `false` on the posix runtime) were read by hand.

Result: all 96 options are wired to a setting, to Options.ini and to the menu. Some have no reader when built for iOS; others are read only through a Direct3D 11 call. Upstream already hides or greys most of them; the rest were greyed here (`OptionsMenu.cpp`, guarded):

| Option | State on iOS | Why |
|---|---|---|
| SunShafts | greyed (this branch) | Direct3D 11 only (consumer compiled out off Windows); also treated as locked off Windows so the quality slider cannot move it |
| TerrainRelief | greyed off Windows (this branch) | The POSIX/D3D11 stub refuses the relief map; rebuilding it on every options rebuild is wasted work |
| GroundFoliage | enabled when SDL grass is usable | `W3DGrassBuffer::available()` returns true off Windows; the row follows the renderer, Classic and headless state |
| Weather | enabled when the native environment pass is available | `W3DSnow` now has the SDL weather path; the row checks `RenderPost::EnvironmentAvailable()` like Atmosphere and MapLight |
| ChromaLighting | greyed (this branch) | Razer service, not on Apple hosts |
| WindowMode | greyed (this branch) | iOS has one full-screen window |
| FullscreenScaling | greyed (this branch) | iOS has one full-screen window |
| MapAwareWaveHeading | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| UnderwaterClarity | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterFftResolution | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterReflection | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterReflectionDetail | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterReflectionEnabled | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterRefractionQuality | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| WaterStyle | hidden by upstream | Modern water is compiled in on Linux and Windows only (`ModernWaterBuild.h`) |
| TeamGlow | enabled only when `RenderTeamGlow::Available()` | upstream's capability check |
| WaterFoam | enabled only when `RenderWaterFoam::Available()` | upstream's capability check |
| GroundMarks | enabled only when `RenderEffects::WorldEffectsAvailable()` | upstream's capability check |
| WaterSplashes | enabled only when `RenderEffects::WorldEffectsAvailable()` | upstream's capability check |
| StructureCollapse | enabled only when `RenderEffects::WorldEffectsAvailable()` | upstream's capability check |
| Firelight | enabled only when `Display::supportsPerPixelLighting()` | upstream's capability check |
| HemiAmbient | enabled only when `Display::supportsHemisphericAmbient()` | upstream's capability check |
| AmbientOcclusion | enabled only when `RenderPost::WorldAOAvailable()` | stable iOS capability query, adapted to this branch's `RenderPost` AO path |
| Atmosphere | enabled only when `RenderPost::EnvironmentAvailable()` | the native haze producer now compiles on iOS |
| MapLight | enabled only when `RenderPost::EnvironmentAvailable()` | the native haze producer now compiles on iOS |

Everything else is `APPLY_LIVE`, `APPLY_NEXT_MAP`, `APPLY_RESTART` or `APPLY_SHELL_REBUILD` as the catalog says and has a reader that compiles on iOS.

## Changes
- `OptionsMenu.cpp`: initially Sun Shafts and Ground Foliage were greyed off Windows, and Weather and Chroma Lighting on Apple; Window Mode and Fullscreen Scaling remain greyed on iOS. The graphics fix pass below supersedes the Ground Foliage and Weather greys. Defaults, Classic Graphics and the quality slider still only move enabled rows; a saved value on a row the renderer cannot use is now normalized on Accept rather than silently preserved.
- `OptionsMenu.cpp` after the `main` v4.5.2 sync: Terrain Relief is greyed off Windows as well. Upstream's `showSunShaftsAvailable()` already disables Sun Shafts off Windows; `lookBuildLocked()` now treats that permanently greyed row as locked, so moving the quality slider cannot write a value the iOS renderer will never use. The capability greys still run before `lookBuildLocked(); lookShowViews(); lookRefreshRows();`.
- Stable `4.2_iOS` fix `43a22aab3` adapted here: Ambient Occlusion is greyed from a real device query (`RenderPost::WorldAOAvailable()`), not just from the Direct3D 11 row. The query checks sampleable R32 depth, RG32 AO targets and the RGBA8 white shroud without allocating resources. Greying happens before `lookBuildLocked()`. Opening Options logs `[GRAPHICS_CAPS]` with the native effect capabilities.
- Graphics fix pass: Ground Foliage follows `W3DGrassBuffer::available()`, Weather/Atmosphere/MapLight follow `RenderPost::EnvironmentAvailable()`, and MSAA is greyed with the unavailable tooltip because POSIX multisampling is inert. The first three rows are no longer greyed on Apple.
- Capability pass: `rendererSupportsOption()` now shares one predicate between the greys, the Look layer and Accept. A row the renderer cannot draw is normalized to the `GameData.ini` default on Accept instead of preserving an impossible saved value; POSIX MSAA goes to Off and a hidden Ray Traced value goes to High. StructureCollapse follows `RenderEffects::WorldEffectsAvailable()` and is no longer tagged Direct3D 11-only, which also stops the Look layer from re-greying an iOS-supported row.
- Diagnostics pass: `[IOS_OPTIONS]` includes the saved shadow, post and effects keys on every load and write. `[IOS_GRAPHICS] phase=active` logs the effective values once the display is ready. `[SDL_SHADOW] capture_ready` and `receivers_ready` log accepted sun-map sizes once each, and `receivers_mapped` reports the first per-scene receiver counts after the map was used. `[IOS_SHADOW_STATE]` reports the capture decision; `[IOS_AO_STATE]` reports begin/world/final AO decisions; `[IOS_DEPTH_FORMAT]` reports the selected depth format and capabilities; `[IOS_POST_SAMPLES]` reports the post chain's actual sample count and formats. All fire only on state changes. Backend failures keep their existing unconditional lines.

## Source-branch sync history with `main` (v4.5.2)
- `origin/main` `07b153931` merged into `main-ios-ipa` `01e037ba4` (merge base `0be466cae4ceba8b1d50863f6c63aed1ccef6ce1`) with `-Xours` only for the two files below.
- Three conflicts: the fingerprint manifest was regenerated from the merged tracked tree; `DisconnectMenu.cpp` took upstream wholesale (its only iOS edits were `%lld` `snprintf` casts in code upstream rewrote); `OptionsMenu.cpp` kept the iOS greys ahead of the new upstream `lookBuildLocked(); lookShowViews(); lookRefreshRows();` call and gained the two fixes above.
- Verified on `integrate-main-into-stable-ios`: `optionsmenu_layout.py selfcheck` (96 rows / 126 settings), `test_ios_network_permissions.py`, `test_ios_symbols.py`, and `fingerprint-manifest.sh --check` (6250 files). C++ helpers, shader/GPU tests and the IPA build were not run here: this host lacks a C++ toolchain and iOS requires macOS/Xcode; run them through the macOS Actions workflow.

## Needs a device
These are enabled and read through code that compiles on iOS, but whether they draw depends on the GPU path: Atmosphere, Map Light, Heat Haze (`RenderPost::DistortionAvailable()`), Internal HDR, Cloud Style, Bloom, VSync (iOS presents on the display link; an immediate mode is not available), Anisotropy, Texture Filter, Smoke, Shadow Quality (Ray Traced is hidden off Windows). Ambient Occlusion has its own capability query; Atmosphere, Map Light and Weather share the environment query. MSAA is greyed because POSIX multisampling is inert. Toggle each in a match and look for an effect; one that does nothing wants either a greyed row like the above or a capability query.
