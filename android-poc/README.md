# Cubyz Mobile Android Vulkan POC

This is a small native Android application used to inspect Vulkan support on the target device before adapting Cubyz's renderer.

It is **not the game** and it does not render a frame yet. POC-00 validates the Android NativeActivity lifecycle, Vulkan instance creation, Android surface creation, physical-device discovery, presentation queues and surface capabilities.

## Target

- ABI: `arm64-v8a`
- Minimum Android: API 26
- Initial test device: Samsung Galaxy Tab A7 (Android 12)
- NDK: 27.2.12479018
- CMake: 3.22.1
- Android Gradle Plugin: 8.7.3
- Gradle: 8.9
- Java: 17

## Build locally

From this directory:

```sh
gradle --no-daemon assembleDebug
```

APK output:

```
app/build/outputs/apk/debug/app-debug.apk
```

Install using Android Debug Bridge:

```sh
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell monkey -p org.cubyz.mobile.poc 1
```

## Capture diagnostics

After launching the app, capture the Vulkan probe output:

```sh
adb logcat -c
adb shell monkey -p org.cubyz.mobile.poc 1
adb logcat -d -s CubyzVulkanProbe:I
```

Share the complete output. It should include the GPU name, Vulkan API version, driver identifiers, renderer-related extensions, graphics/compute/present queue support and surface capabilities.

## Automated build

The repository workflow `.github/workflows/android-poc.yml` builds the arm64 debug APK and uploads it as the artifact:

`cubyz-mobile-vulkan-probe-arm64`

Open the repository's Actions tab, select **Android Vulkan POC**, and download the artifact from a successful run.

## What this test does not prove

A successful Vulkan surface probe does not prove that Cubyz's renderer is compatible. POC-01 must create a swapchain and present a frame. Only after that should we decide whether the current Vulkan 1.3 renderer can be adapted for the Tab A7 or needs a fallback path.
