cmake_minimum_required(VERSION 3.22.1)
project(cubyz_vulkan_probe LANGUAGES C CXX)

set(ANDROID_NATIVE_APP_GLUE
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")

add_library(native_app_glue STATIC ${ANDROID_NATIVE_APP_GLUE})
target_include_directories(native_app_glue PUBLIC
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")

add_library(cubyz_vulkan_probe SHARED main.cpp)
target_compile_features(cubyz_vulkan_probe PRIVATE cxx_std_17)
target_compile_options(cubyz_vulkan_probe PRIVATE -Wall -Wextra)

# NativeActivity locates this entry point dynamically. Force the static
# native_app_glue object into the shared library so the symbol is exported.
target_link_options(cubyz_vulkan_probe PRIVATE "-u" "ANativeActivity_onCreate")

find_library(android-lib android REQUIRED)
find_library(log-lib log REQUIRED)
find_library(vulkan-lib vulkan REQUIRED)

target_link_libraries(cubyz_vulkan_probe
    native_app_glue
    ${android-lib}
    ${log-lib}
    ${vulkan-lib})
