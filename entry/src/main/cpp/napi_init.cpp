
#include "manager/plugin_manager.h"

#include "ppsspp/Common/GPU/Vulkan/VulkanContext.h"
#include "napi/native_api.h"
#include "test-vulkan.h"

const unsigned int LOG_PRINT_DOMAIN = 0xFF00;
static  HelloTriangleApplication app;
#include "ppsspp/ohos/OHOSVulkanContext.h"
static  OHOSVulkanContext vulkanContext{};
static napi_value Add(napi_env env, napi_callback_info i) {
    std::string errorStr;
    VulkanLoad(&errorStr);
//     vulkanContext.InitAPI();
//     vulkanContext.InitFromRenderThread((void *)PluginRender::window, 399, 333, 1, 0);
//     VulkanContext *g_Vulkan = (VulkanContext *)vulkanContext.GetAPIContext();
    VulkanContext* g_Vulkan = new VulkanContext();
    VulkanContext::CreateInfo info{};
    info.app_name = "PPSSPP";
    info.app_ver = 100;
    info.flags = VULKAN_FLAG_PRESENT_MAILBOX | VULKAN_FLAG_PRESENT_IMMEDIATE;
    if (!g_Vulkan->CreateInstanceAndDevice(info)) {
        delete g_Vulkan;
    }
    VkResult res = g_Vulkan->InitSurface(WINDOWSYSTEM_OHOS, (void *)PluginRender::window, nullptr);
    if (res != VK_SUCCESS) {
        ERROR_LOG(G3D, "g_Vulkan->InitSurface failed: '%s'", VulkanResultToString(res));
    }
    bool success = true;
    if (g_Vulkan->InitSwapchain()) {
    } else {
        success = false;
    }
    try {
        app.run(
        g_Vulkan->GetInstance(), 
        g_Vulkan->GetSurface(), 
        g_Vulkan->GetDevice(), 
        g_Vulkan->GetCurrentPhysicalDevice(), 
        g_Vulkan->GetSwapchain()
        );
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
    }


  

    napi_value sum;
    napi_create_double(env, 1 + 1, &sum);

    return sum;
}
// XComponent在创建Suface时的回调函数



EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {

    napi_property_descriptor desc[] = {{"add", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr}};
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);

    PluginManager::GetInstance()->Export(env, exports);
    // 声明一个XComponent的Callback

    return exports;
}
EXTERN_C_END

static napi_module demoModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "entry",
    .nm_priv = ((void *)0),
    .reserved = {0},
};

extern "C" __attribute__((constructor)) void RegisterEntryModule(void) { napi_module_register(&demoModule); }
