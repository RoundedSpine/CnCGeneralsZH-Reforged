# iOS layer on top of upstream main

This branch is upstream `main` plus the files below, and nothing else. It builds the unsigned device IPA
(`.github/workflows/build-ios.yml`, `Tools/build-ios.sh`). When upstream moves, merge `main` into this branch and
re-check this list; do not add features here.

## Added files (iOS-only)
- `CMake/HostTools.cmake`
- `GameEngine/Include/GameClient/ScreenPan.h`
- `GameEngineDevice/Include/SdlDevice/GameClient/IOSTouch.h`
- `GameEngineDevice/Source/SdlDevice/GameClient/SdlIOSTouch.cpp`
- `Libraries/Include/Platform/IOSAudioSession.h`
- `Libraries/Include/Platform/IOSLifecycle.h`
- `Libraries/Include/Platform/IOSMemoryDiagnostics.h`
- `Libraries/Include/Platform/IOSStartup.h`
- `Libraries/Include/Platform/IOSStartupPump.h`
- `Libraries/Include/Platform/IOSWindowDiagnostics.h`
- `Platform/iOS/IOSAudioSession.mm`
- `Platform/iOS/IOSBootstrap.mm`
- `Platform/iOS/IOSLifecycle.cpp`
- `Platform/iOS/IOSMemoryDiagnostics.cpp`
- `Platform/iOS/IOSStartup.cpp`
- `Platform/iOS/IOSUserDataMigration.h`
- `Platform/iOS/IOSWindowDiagnostics.mm`
- `Platform/iOS/Info.plist.in`
- `Platform/iOS/README.md`
- `Platform/iOS/Reforged.entitlements`
- `Tests/test_ios_camera_pan.cpp`
- `Tests/test_ios_global_new.py`
- `Tests/test_ios_lifecycle.py`
- `Tests/test_ios_main_exit.py`
- `Tests/test_ios_network_permissions.py`
- `Tests/test_ios_report.py`
- `Tests/test_ios_startup_pump.cpp`
- `Tests/test_ios_symbols.py`
- `Tests/test_ios_touch.cpp`
- `Tests/test_miniaudio_recovery.py`
- `Tools/build-ios.sh`
- `Tools/ios-symbols.py`
- `Tools/make-ios-ipa.sh`
- `Tools/publish-ios-report.py`
- `Tools/sdl-shadercross-ios.patch`
- `Tools/stage-ios-fonts.sh`

## Edits to upstream files (all behind `ZH_PLATFORM_IOS` or `__APPLE__` unless noted)
- `.github/workflows/build-ios.yml` (+12/-36)
- `BuildFingerprint.manifest` (regenerated from the merged tree; see the sync note below)
- `CMakeLists.txt` (iOS ports plus the Clang legacy-warning policy; see the sync note below)
- `GameEngine/Include/GameClient/LookAtXlat.h` (+18/-1)
- `GameEngine/Include/GameClient/View.h` (+3/-0)
- `GameEngine/Source/Common/GameEngine.cpp` (+12/-0)
- `GameEngine/Source/Common/GlobalData.cpp` (iOS paths plus the iOS default `-dx11post` chain; see the stable-fix note below)
- `GameEngine/Source/Common/CommandLine.cpp` (comment only: documents the iOS default post chain)
- `GameEngine/Source/Common/System/ExecutableDirectory.cpp` (+4/-0)
- `GameEngine/Source/Common/System/GameMemory.cpp` (+3/-1)
- `GameEngine/Source/Common/UserPreferences.cpp` (+37/-4)
- `GameEngine/Source/GameClient/MessageStream/LookAtXlat.cpp` (+57/-0)
- `GameEngineDevice/Include/SdlDevice/GameClient/SdlInput.h` (+8/-0)
- `GameEngineDevice/Include/W3DDevice/GameClient/W3DView.h` (+78/-72)
- `GameEngineDevice/Source/PosixDevice/Render/SdlGpuFrame.cpp` (+19/-0)
- `GameEngineDevice/Source/PosixDevice/Render/SdlGpuFrameSmoke.cpp` (+4/-0)
- `GameEngineDevice/Source/PosixDevice/Render/SdlGpuFrameSunShadow.cpp` (+2/-0)
- `GameEngineDevice/Source/PosixDevice/Render/SdlGpuParticles.cpp` (+7/-0)
- `GameEngineDevice/Source/PosixDevice/Render/SdlGpuStorage.cpp` (+6/-0)
- `GameEngineDevice/Source/W3DDevice/GameClient/TerrainTex.cpp` (upstream's `buildRelief` uses `Render_Failed()` instead of the Win32 `FAILED` macro, so it compiles off Windows)
- `GameEngineDevice/Source/PosixDevice/Render/SdlReachOverlay.cpp` (+5/-0)
- `GameEngineDevice/Source/PosixDevice/Render/SdlPostOcclusion.h/.cpp` (stable capability query for the AO option)
- `GameEngineDevice/Source/PosixDevice/Render/PosixDevice9.h/.cpp` (`Post_World_AO_Available()` and the `RenderPost` device overload)
- `GameEngineDevice/Source/SdlDevice/Common/SdlGameEngine.cpp` (+25/-0)
- `GameEngineDevice/Source/SdlDevice/Common/SdlPanel.cpp` (+1/-1)
- `GameEngineDevice/Source/SdlDevice/GameClient/SdlInput.cpp` (+4/-0)
- `GameEngineDevice/Source/SdlDevice/GameClient/SdlMouse.cpp` (+8/-0)
- `GameEngineDevice/Source/W3DDevice/GameClient/W3DView.cpp` (+23/-0)
- `GameEngineDevice/Source/Win32Device/Common/Win32BIGFileSystem.cpp` (+5/-0)
- `Libraries/Include/Platform/RenderPost.h` (`WorldAOAvailable()` capability API)
- `Libraries/Source/WWVegas/Miles6/miniaudio/miles_miniaudio.cpp` (+130/-2)
- `Libraries/Source/WWVegas/WW3D2/dx8wrapper.cpp` (generic `RenderPost::WorldAOAvailable()` forwards to the current device)
- `Libraries/Source/WWVegas/WW3D2/glyphrasteriser.cpp` (+8/-0)
- `Main/PosixMain.cpp` (+66/-9)
- `Tools/ffmpeg-build-posix.sh` (+4/-0)
- `Tools/macos-app-licenses.txt` (+2/-0)
- `Tools/package-common.sh` (+1/-1)
- `Tools/vendor.ps1` (+2/-2)
- `Tools/vendor.sh` (+79/-3)
- `GameEngine/Source/GameClient/GUI/GUICallbacks/Menus/OptionsMenu.cpp` (greys the options that cannot work on Apple/iOS; see `ios-options-audit.md`)
- Sun shadow map on iOS (upstream turns it on for Linux only; `Begin()` returns false elsewhere, "preserve the existing macOS scene shadows"): the `__linux__` guards extended with `|| defined(ZH_PLATFORM_IOS)` in `Shadow/W3DVolumetricShadow.cpp` (10), `PosixDevice9SunShadow.cpp` (`Begin`), `W3DParticleSys.cpp` (glow after shade, 1) and `WW3D2/dx8wrapper.h` (4: the shader-constant cache must track which constants were ever sent, or a constant equal to the cache's zero start is never uploaded). Test: `Tests/test_ios_shadow_path.py`. This is the one place the layer enables an upstream feature that upstream keeps off on Apple.
- Metal texel fetches: `WW3D2/sdl3target.h` (`sample_texel_fetches`, called from `SDL3_Shader_Retarget` under `ZH_PLATFORM_IOS`) gives a texture read only with `.Load()` a sampler and reads it at the texel's centre, because SDL_shadercross puts such a texture in a class of its own where slot 0 collides with sampled texture 0 ("cannot reserve 'texture' resource location at index 0": soft particles, water foam and every program reading `SceneDepth` were refused on the device). `PosixDevice/Render/SdlHazardCloudSharedShader.cpp`: the same, written by hand into the hazard-cloud text (from the reference branch). `W3DDevice/GameClient/ParticleGpuShader.cpp`: the GPU particle draw shader's `SceneDepth` read, through the draw pass's point sampler at slot 1. Tests: `Tests/test_ios_texel_fetch.cpp`, `Tests/test_ios_particle_depth.cpp`.

## Sync with `main` (v4.5.2)
Merged `origin/main` `07b153931` into this branch at `01e037ba4` (merge base
`0be466cae4ceba8b1d50863f6c63aed1ccef6ce1`). The three conflicts were resolved as follows:
- `BuildFingerprint.manifest`: regenerated from the merged tracked tree (`--check`: 6194 files).
- `DisconnectMenu.cpp`: upstream version taken wholesale; its only iOS edits were `%lld` `snprintf` casts in functions upstream rewrote.
- `OptionsMenu.cpp`: iOS capability greys kept ahead of upstream's new `lookBuildLocked(); lookShowViews(); lookRefreshRows();` call. Two fixes added: Terrain Relief is greyed off Windows (the POSIX/D3D11 stub refuses the relief map), and `lookBuildLocked()` treats the permanently greyed Sun Shafts row as locked off Windows so the quality slider cannot move it. See `ios-options-audit.md`.
- First macOS CI run after this merge failed compiling upstream's new `TerrainTextureClass::buildRelief`: it used Win32's `FAILED` macro, which the POSIX D3D9 layer does not define. Changed the two checks to `Render_Failed()` from `Platform/RenderTypes.h`, the port's existing cross-platform helper.
- The successful device-IPA run emitted 8,887 clang warnings from inherited 2003-era sources (offsetof on non-standard-layout module data, string literals to `char *`, `switch` gaps, NULL integer ids, vendored zlib/GameSpy code, and similar patterns MSVC `/W3` accepts). `CMakeLists.txt` now disables only those 36 observed categories under Clang, leaving `-Werror=unguarded-availability-new` and all unclassified diagnostics active. No source behaviour was changed; step 4's `-Wall -Wextra` helper tests are unaffected.

## Graphics/effects fixes from `Stable_4.2_iOS`
- `f62f272d5`: iOS no longer defaults to the full-resolution FXAA and sharpening passes. The default chain is `bloom,ao`; all effects remain available through an explicit `-dx11post` chain, and the desktop default is unchanged. This avoids two full-screen sampling passes at the iOS render size without touching bloom or AO.
- `43a22aab3`: the Ambient Occlusion control now queries real device capability instead of relying on the Direct3D 11 row. This branch's `SdlPostOcclusion` exposes a no-allocation `Supported()` check, surfaced as `RenderPost::WorldAOAvailable()` and used before `lookBuildLocked()`. An unsupported effect is now normalized on Accept instead of keeping an impossible saved value, and `[GRAPHICS_CAPS]` reports what the menu found. The particle-performance diagnostics and render-scale/MetalFX chains on that branch are deliberately not carried: they are new opt-in features, not fixes, and need device validation of new shaders, layout strings and vendor patches.

- Second graphics/options patch set: `rendererSupportsOption()` is shared by the greys, the Look layer and Accept, so hidden or unsupported rows are normalized rather than silently preserved. StructureCollapse follows `RenderEffects::WorldEffectsAvailable()` instead of the stale Direct3D 11 tag. The ShadowQuality tip now states the map sizes, next-frame apply in a Reforged run and the Classic restart rule. iOS-only `[IOS_SHADOW_STATE]`, `[IOS_AO_STATE]`, `[IOS_DEPTH_FORMAT]` and `[IOS_POST_SAMPLES]` lines report effective backend decisions on state change only.

All iOS-only added files above are still present, and the build/link/packaging scripts
(`.github/workflows/build-ios.yml`, `Tools/build-ios.sh`, `Tools/make-ios-ipa.sh`) are unchanged.
Local checks passed: `optionsmenu_layout.py selfcheck` (97 catalog rows, 126 settings),
the other layout selfchecks, `test_ios_network_permissions.py`, `test_ios_symbols.py`, and
the fingerprint check. Device rendering, touch, lifecycle, audio, memory pressure and IPA
packaging still require the macOS Actions workflow.

## Not carried from Stable_working (deliberately; not needed to build or launch the IPA)
Render scale and MetalFX upscaling, the Stable_working SDL particle/heat/AO/atmosphere pipelines and their tests,
iOS shadow and water paths, the Stable_working options catalog and render-option hiding (the Stable_4.2 AO capability query above is carried), GPU memory-pressure trimming
(`Handle_Memory_Pressure`), Particle Performance diagnostics, disconnect/ping fixes, and Stable_working's gameplay changes.
Upstream's own SDL/Metal renderer is used as it is, with only the iOS foreground gate (`ZH_IOS_WaitForForeground`)
before every GPU command-buffer acquire or submit, and GPU register/unregister with the lifecycle code.
