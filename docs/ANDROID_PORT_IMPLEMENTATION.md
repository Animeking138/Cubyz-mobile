# Cubyz Android port: implementation notes

Status: implementation investigation; no playable Android build yet.

## Target and constraints

- First target: Android arm64-v8a, with the Galaxy Tab A7 as the first device.
- Keep upstream `PixelGuys/Cubyz` untouched.
- Work in this fork's default branch.
- The existing `android-poc` project is a Vulkan diagnostic only. It is not the game and must not be presented as a game build.

## Confirmed source blockers

### Build and native dependencies

- Cubyz requires Zig 0.17.0.
- `build.zig` selects prebuilt `cubyz_deps_<arch>_<os>` packages. The checked-in `build.zig.zon` lists desktop packages only; there is no `aarch64-linux-android` package.
- `linkLibraries` currently treats non-Windows/non-macOS/non-Linux targets as unsupported.
- `src/c.h` imports FreeType, HarfBuzz, GLAD, Vulkan, GLFW, VMA, stb, cgltf, mbedTLS, miniaudio, glslang and tinyfiledialogs. An Android build therefore needs an Android-compatible dependency build, not just a different executable target.

### Window and input

- `src/graphics/Window.zig` is tightly coupled to GLFW: initialization, callbacks, polling, cursor capture, clipboard, monitor/fullscreen APIs, gamepad polling and window sizing.
- `src/graphics/vulkan.zig` asks GLFW for Vulkan instance extensions, creates the surface through `glfwCreateWindowSurface`, and queries framebuffer size through GLFW.
- The OpenGL fallback requests desktop OpenGL 4.6 and is not a viable Android fallback.
- The main loop in `src/main.zig` checks GLFW's close flag and polls events. Android pause/resume and surface recreation must be integrated into this loop.

## Backend direction: SDL3

Use SDL3 as the Android platform layer, retaining Cubyz's existing Vulkan renderer.

Reasons:
- GLFW's officially documented supported platforms are desktop Windows, macOS and Unix-like desktop systems; Android is not among them.
- SDL3 documents an Android Activity/JNI integration, Android lifecycle events, touch and keyboard input, and Android packaging.
- SDL3 provides Vulkan instance-extension discovery and Vulkan surface creation for an SDL window.

Expected mapping:
- GLFW window creation / event polling -> SDL window and event queue.
- GLFW key, character, mouse, scroll and gamepad events -> SDL events translated into Cubyz's existing input callbacks/state.
- GLFW Vulkan extension discovery / surface creation -> SDL Vulkan extension discovery / surface creation.
- GLFW framebuffer dimensions -> SDL window pixel dimensions.
- Cursor grab, clipboard, fullscreen and monitor APIs -> Android-appropriate behavior or explicit no-op/unsupported behavior.
- Android pause/resume, low-memory and surface loss -> explicit renderer lifecycle handling.

This is a backend migration, not a simple library substitution. Preserve the desktop GLFW backend and compile the SDL backend only for Android.

## Required implementation sequence

1. Add a platform selection layer so desktop builds continue using GLFW and Android builds use SDL3.
2. Build the native dependency set for Android arm64-v8a. Do not reuse Linux ARM64 archives.
3. Port Vulkan instance setup, Android surface creation, device/queue selection, swapchain recreation and renderer lifecycle.
4. Translate SDL input events into Cubyz's input model; add touch controls and Android text input.
5. Replace desktop filesystem assumptions with app-private Android storage and package the required game assets.
6. Integrate SDL's Android Activity project with the Zig shared native library and build a real APK in CI.
7. Validate installation, startup, rendering, world creation, input, audio, pause/resume and save/load on the target tablet.

## Validation rule

An APK is not considered a game build until it starts Cubyz's actual Zig engine, loads the real game assets, renders the game, and accepts gameplay input. The Vulkan probe does not satisfy this criterion.
