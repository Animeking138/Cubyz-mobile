#define VK_USE_PLATFORM_ANDROID_KHR

#include <android/log.h>
#include <android_native_app_glue.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_android.h>

#include <algorithm>
#include <cstring>
#include <vector>

#define LOG_TAG "CubyzVulkanProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

VkInstance g_instance = VK_NULL_HANDLE;
VkSurfaceKHR g_surface = VK_NULL_HANDLE;

bool hasExtension(const std::vector<VkExtensionProperties>& extensions,
                  const char* name) {
    return std::any_of(extensions.begin(), extensions.end(),
        [name](const VkExtensionProperties& ext) {
            return std::strcmp(ext.extensionName, name) == 0;
        });
}

void destroyVulkan() {
    if (g_instance != VK_NULL_HANDLE && g_surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(g_instance, g_surface, nullptr);
        g_surface = VK_NULL_HANDLE;
    }
    if (g_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
    }
}

bool createVulkanProbe(ANativeWindow* window) {
    destroyVulkan();

    const char* instanceExtensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
    };

    VkApplicationInfo appInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    appInfo.pApplicationName = "Cubyz Mobile Vulkan Probe";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "Cubyz";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &appInfo;
    instanceInfo.enabledExtensionCount = 2;
    instanceInfo.ppEnabledExtensionNames = instanceExtensions;

    VkResult result = vkCreateInstance(&instanceInfo, nullptr, &g_instance);
    if (result != VK_SUCCESS) {
        LOGE("vkCreateInstance failed: %d", result);
        return false;
    }
    LOGI("Vulkan instance created (requested API 1.1)");

    VkAndroidSurfaceCreateInfoKHR surfaceInfo{
        VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    surfaceInfo.window = window;

    result = vkCreateAndroidSurfaceKHR(g_instance, &surfaceInfo, nullptr,
                                       &g_surface);
    if (result != VK_SUCCESS) {
        LOGE("vkCreateAndroidSurfaceKHR failed: %d", result);
        destroyVulkan();
        return false;
    }
    LOGI("Android Vulkan surface created");

    uint32_t deviceCount = 0;
    result = vkEnumeratePhysicalDevices(g_instance, &deviceCount, nullptr);
    if (result != VK_SUCCESS || deviceCount == 0) {
        LOGE("No Vulkan physical devices found (result=%d, count=%u)",
             result, deviceCount);
        destroyVulkan();
        return false;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    result = vkEnumeratePhysicalDevices(g_instance, &deviceCount, devices.data());
    if (result != VK_SUCCESS) {
        LOGE("vkEnumeratePhysicalDevices failed: %d", result);
        destroyVulkan();
        return false;
    }

    for (VkPhysicalDevice device : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);

        LOGI("GPU: %s", properties.deviceName);
        LOGI("Vulkan API: %u.%u.%u",
             VK_VERSION_MAJOR(properties.apiVersion),
             VK_VERSION_MINOR(properties.apiVersion),
             VK_VERSION_PATCH(properties.apiVersion));
        LOGI("Vulkan 1.3 core commands available: %s",
             properties.apiVersion >= VK_API_VERSION_1_3 ? "yes" : "no");
        LOGI("Driver version: %u, vendor=0x%04x, device=0x%04x",
             properties.driverVersion, properties.vendorID, properties.deviceID);

        uint32_t extensionCount = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr,
                                              &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        if (extensionCount > 0) {
            vkEnumerateDeviceExtensionProperties(device, nullptr,
                                                  &extensionCount, extensions.data());
        }

        const char* requiredExtensions[] = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            "VK_KHR_push_descriptor",
            "VK_KHR_dynamic_rendering",
            "VK_KHR_synchronization2"
        };

        for (const char* name : requiredExtensions) {
            LOGI("Extension %-36s %s", name,
                 hasExtension(extensions, name) ? "AVAILABLE" : "missing");
        }

        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queueCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, queues.data());

        for (uint32_t i = 0; i < queueCount; ++i) {
            VkBool32 canPresent = VK_FALSE;
            const VkResult presentResult = vkGetPhysicalDeviceSurfaceSupportKHR(
                device, i, g_surface, &canPresent);
            LOGI("Queue %u: graphics=%s compute=%s present=%s (query=%d)",
                 i,
                 (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) ? "yes" : "no",
                 (queues[i].queueFlags & VK_QUEUE_COMPUTE_BIT) ? "yes" : "no",
                 canPresent ? "yes" : "no", presentResult);
        }

        uint32_t formatCount = 0;
        const VkResult formatResult = vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, g_surface, &formatCount, nullptr);
        LOGI("Surface formats: result=%d count=%u", formatResult, formatCount);

        VkSurfaceCapabilitiesKHR capabilities{};
        const VkResult capsResult = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            device, g_surface, &capabilities);
        if (capsResult == VK_SUCCESS) {
            LOGI("Surface image count: min=%u max=%u; extent min=%ux%u max=%ux%u",
                 capabilities.minImageCount, capabilities.maxImageCount,
                 capabilities.minImageExtent.width,
                 capabilities.minImageExtent.height,
                 capabilities.maxImageExtent.width,
                 capabilities.maxImageExtent.height);
        } else {
            LOGW("Surface capabilities query failed: %d", capsResult);
        }
    }

    LOGI("POC-00 complete: inspect this log before selecting a renderer path.");
    return true;
}

void handleCommand(android_app* app, int32_t command) {
    switch (command) {
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr) {
                LOGI("APP_CMD_INIT_WINDOW");
                createVulkanProbe(app->window);
            }
            break;
        case APP_CMD_TERM_WINDOW:
            LOGI("APP_CMD_TERM_WINDOW");
            destroyVulkan();
            break;
        case APP_CMD_GAINED_FOCUS:
            LOGI("APP_CMD_GAINED_FOCUS");
            break;
        case APP_CMD_LOST_FOCUS:
            LOGI("APP_CMD_LOST_FOCUS");
            break;
        default:
            break;
    }
}

} // namespace

void android_main(android_app* app) {
    app->onAppCmd = handleCommand;
    LOGI("Cubyz Mobile POC-00 started");

    while (!app->destroyRequested) {
        android_poll_source* source = nullptr;
        const int timeout = (app->window == nullptr) ? -1 : 16;
        const int result = ALooper_pollOnce(timeout, nullptr, nullptr,
                                            reinterpret_cast<void**>(&source));
        if (result >= 0 && source != nullptr) {
            source->process(app, source);
        }
    }

    destroyVulkan();
    LOGI("Cubyz Mobile POC-00 stopped");
}
