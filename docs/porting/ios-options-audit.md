# iOS options audit

Static audit of every setting on the Options screen, done without a device. Method:
1. `Tools/optionsmenu_layout.py selfcheck` (every catalog row has its widget in `OptionsMenuClassic.wnd` and its label in `Patch.str`): 89 rows agree.
2. For each of the 89 catalog rows, the GlobalData field it reads and writes was searched for a consumer outside the catalog, the menu, `GlobalData` and `GameLOD`. Rows read by key before GlobalData exists (`DetailedModels`, `HDTextures`, read by `Win32BIGFileSystem` through `getEarlyOptionBool`) and `GraphicsQuality` (read by `GameLOD`) have one; every row has a live reader.
3. Each consumer line was evaluated under the iOS preprocessor configuration (`__APPLE__`, `ZH_PLATFORM_IOS`; no `_WIN32`, `__linux__`, `ZH_MODERN_WATER`) to find options whose every reader is compiled out.
4. Consumers that call Direct3D 11 queries (`Direct3D11_Present_Is_Enabled()` is `false` on the posix runtime) were read by hand.

Result: all 89 options are wired to a setting, to Options.ini and to the menu. Nine have no reader when built for iOS; four more are read only through a Direct3D 11 call. Upstream already hides or greys most of them; the rest were greyed here (`OptionsMenu.cpp`, guarded):

| Option | State on iOS | Why |
|---|---|---|
| SunShafts | greyed (this branch) | Direct3D 11 only (consumer compiled out off Windows) |
| GroundFoliage | greyed (this branch) | Direct3D 11 only (`W3DGrassBuffer::available`) |
| Weather | greyed (this branch) | `W3DSnow` draws it on Windows and Linux only |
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

Everything else is `APPLY_LIVE`, `APPLY_NEXT_MAP`, `APPLY_RESTART` or `APPLY_SHELL_REBUILD` as the catalog says and has a reader that compiles on iOS.

## Changes
- `OptionsMenu.cpp`: Sun Shafts and Ground Foliage greyed off Windows; Weather and Chroma Lighting greyed on Apple; Window Mode and Fullscreen Scaling greyed on iOS. A greyed row keeps what it shows (upstream's rule: Defaults, Classic Graphics and the quality slider only move enabled rows), so a saved value is never overwritten.

## Needs a device
These are enabled and read through code that compiles on iOS, but whether they draw depends on the GPU path: Atmosphere, Map Light (upstream greys them for `RenderPost::EnvironmentAvailable()` on Linux only), Heat Haze (`RenderPost::DistortionAvailable()`), Ambient Occlusion, Internal HDR, Cloud Style, Bloom, MSAA, VSync (iOS presents on the display link; an immediate mode is not available), Anisotropy, Texture Filter, Smoke, Shadow Quality (Ray Traced is hidden off Windows). Toggle each in a match and look for an effect; one that does nothing wants either a greyed row like the above or a capability query.
