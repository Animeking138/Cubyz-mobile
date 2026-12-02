# Cubyz Mobile: Android Port Audit

Status: initial source audit; implementation has not yet been merged into the game engine.

## Target

- First device: Samsung Galaxy Tab A7 SM-T505N
- OS: Android 12
- ABI: `arm64-v8a`
- GPU: Qualcomm Adreno 610
- Memory: 3 GB RAM
- Project name: Cubyz Mobile
- Upstream: https://github.com/PixelGuys/Cubyz
- License: GPL-3.0

## Current upstream architecture

The current upstream tree is a Zig game with a custom renderer and platform layer. Relevant files:

- `build.zig`, `build.zig.zon`: build and dependency configuration
- `src/main.zig`: application initialization and main loop
- `src/graphics/Window.zig`: window, event, input and presentation integration
- `src/graphics/vulkan.zig`: Vulkan instance/device/surface/swapchain setup
- `src/graphics/CommandBuffer.zig`: Vulkan command recording
- `src/c.h`: C dependency declarations
- `src/utils/file_monitor.zig`: platform-specific file monitoring
- `src/settings.zig`: persisted configuration

The source tree currently has no Android/Gradle/NDK project or Android platform backend.

## Important renderer correction

Vulkan is now the default renderer in upstream. The recent upstream history includes the commit titled "Enable Vulkan by default" (2026-11-30). The previous OpenGL path is retained as a legacy mode.

The renderer uses Vulkan 1.3-era functionality, including:

- `vkCmdBeginRendering` / `vkCmdEndRendering`
- `vkCmdPipelineBarrier2`
- `vkCmdCopyBuffer2`
- synchronization2 and dynamic-rendering feature structures
- `VK_KHR_push_descriptor`

This means an Android port cannot assume that the existing renderer will run on every Android Vulkan implementation.

Android 12 is not itself proof of Vulkan 1.3 support. The exact tablet GPU driver, Vulkan API version, queue families, surface capabilities and device extensions must be queried on-device.

**Do not downgrade or rewrite the renderer based only on the Android version.** First run the native Vulkan surface probe in `android-poc/` on the target tablet and record its output.

## Platform dependencies to replace or adapt

| Existing desktop assumption | Android direction |
|---|---|
| GLFW window and event loop | Android NativeActivity / NDK native window |
| GLFW keyboard and mouse callbacks | Android input events; touch abstraction |
| Desktop clipboard | Android clipboard bridge |
| tinyfiledialogs | Android Storage Access Framework |
| Home-directory paths | App-private internal storage |
| Relative desktop asset paths | APK assets / app data extraction strategy |
| Linux inotify / Windows file notifications | Android-compatible file monitoring or polling |
| Desktop prebuilt libraries | Android NDK builds for arm64-v8a |

miniaudio, FreeType, HarfBuzz, Mbed TLS and shader tooling must each be checked for Android-compatible build configurations. Do not assume desktop prebuilt artifacts can be reused.

## Recommended architecture

Keep the Zig gameplay/world code as intact as possible. Introduce a narrow platform boundary for:

1. Application lifecycle and surface ownership
2. Window/swapchain creation
3. Input events
4. Clipboard and file picking
5. App storage and asset discovery
6. Audio backend initialization

The Android proof of concept is deliberately separate from the game engine. It validates the NDK, native activity, Vulkan loader, physical-device discovery and Android surface before we modify core Cubyz code.

## Proof-of-concept stages

### POC-00: Android Vulkan surface probe

Project: `android-poc/`

- Build a native arm64 Android APK.
- Start a NativeActivity.
- Create a Vulkan 1.1 instance and Android surface.
- Enumerate physical devices, API versions, queue-family presentation support, surface formats and required renderer extensions.
- Write diagnostic output to Android logcat.

This first stage is a capability probe, not a game build and not yet a rendered-frame demonstration.

### POC-01: Present a clear frame

After POC-00 runs on the Tab A7:

- Select a graphics/present queue.
- Create a swapchain using the surface's supported format and extent.
- Record a minimal render pass or dynamic-rendering command buffer, depending on the capabilities actually reported.
- Present a solid-color frame.
- Handle surface destruction/recreation and pause/resume.

### POC-02: Renderer compatibility decision

Compare the tablet's reported capabilities against Cubyz's actual Vulkan requirements. Decide whether to:
- use a supported KHR extension path,
- add a lower-feature renderer path, or
- declare the Tab A7 unsupported and target newer Android hardware.

Do not claim compatibility until the on-device probe and frame test pass.

## Current risks

1. Vulkan feature/extension mismatch with the current renderer.
2. Limited 3 GB system memory and Adreno 610 GPU budget.
3. Android lifecycle and swapchain recreation.
4. Replacing GLFW assumptions throughout the codebase.
5. Asset packaging and app-private save paths.
6. Building and packaging all native dependencies for arm64-v8a.

## Acceptance criteria for the first milestone

- [ ] CI builds the arm64-v8a debug APK.
- [ ] APK installs and launches on Android 12.
- [ ] NativeActivity obtains and releases its Android window correctly.
- [ ] Vulkan instance and Android surface creation succeed.
- [ ] Device/API/extension/queue/surface diagnostics are captured.
- [ ] No claim of full Cubyz renderer compatibility until POC-01 passes.
