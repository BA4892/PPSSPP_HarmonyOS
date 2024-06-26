
#include "Common/File/VFS/VFS.h"
#include "Common/File/VFS/DirectoryReader.h"
#include "Common/System/NativeApp.h"
#include "Common/Input/InputState.h"
#include "Core/Config.h"
#include "ghc/filesystem.hpp"
#include "manager/plugin_manager.h"

#include "ppsspp/Common/GPU/Vulkan/VulkanContext.h"
#include "ppsspp/ohos/OHOSVulkanContext.h"
#include "napi/native_api.h"
#include "test-vulkan.h"
#include "ppsspp/ohos/app-ohos.h"
#include "netdb.h"

static std::mutex renderLock;
static std::mutex frameCommandLock;
static  OHOSVulkanContext* graphicsContext;

static test::HelloTriangleApplication app;
static bool  renderer_inited = false;


void RenderThreadFunc(OHOSVulkanContext* graphicsContext){
    bool exitRenderLoop = false;
    if (!exitRenderLoop) {
        if (!NativeInitGraphics(graphicsContext)) {
            ERROR_LOG(G3D, "Failed to initialize graphics.");
            // Gonna be in a weird state here..
        }
        while (!exitRenderLoop) {
            {
                std::lock_guard<std::mutex> renderGuard(renderLock);
                NativeFrame(graphicsContext);
                //                 {
                //                     std::lock_guard<std::mutex> guard(frameCommandLock);
                //                     ProcessFrameCommands(env);
                //                 }
            }
        }
    }
}
struct BridgeCallbackInfo {
    OHOSVulkanContext* context;
    napi_async_work asyncWork;
    napi_deferred deferred;
    int result;
};
static napi_value Add(napi_env env, napi_callback_info i) {
    if(renderer_inited)
        return nullptr;

    addrinfo hints = {0};
    // TODO: Might be uses to lookup other values.
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_ADDRCONFIG;
    hints.ai_protocol = 0;
    hints.ai_family = AF_INET;
      

//
//     addrinfo **res = nullptr;
//     int result = getaddrinfo("baidu.com", "80", &hints, res);

    INFO_LOG(G3D, "Starting Vulkan submission thread");
    g_display.pixel_xres = 1170;
    g_display.pixel_yres = 1170;
    g_display.dp_xres = 1170;
    g_display.dp_yres = 1170;
    g_Config.bRenderMultiThreading = true;
    graphicsContext->InitFromRenderThread((void *)PluginRender::window, 399, 333, 1, 0);
    graphicsContext->ThreadStart();
    renderer_inited = true;
    napi_value resourceName;
    napi_deferred deferred;
    napi_value promise;
    napi_create_promise(env, &deferred, &promise);
    napi_create_string_latin1(env, "startConnection", NAPI_AUTO_LENGTH, &resourceName);
    BridgeCallbackInfo* bridgeCallbackInfo = new BridgeCallbackInfo{
        .context = graphicsContext,
        .deferred = deferred
    };
    napi_create_async_work(
        env, nullptr, resourceName,
        [](napi_env env, void *data) {
            BridgeCallbackInfo *info = (BridgeCallbackInfo *)data;
            RenderThreadFunc(info->context);
        },
        [](napi_env env, napi_status status, void *data) {
            BridgeCallbackInfo *info = (BridgeCallbackInfo *)data;
            napi_delete_async_work(env, info->asyncWork);
            delete info;
            napi_value result;
            napi_create_int32(env, info->result, &result);
            napi_resolve_deferred(env, info->deferred, result);
        },
        (void *)bridgeCallbackInfo, &bridgeCallbackInfo->asyncWork);
    // 将异步工作排队，等待 Node.js 事件循环处理
    napi_queue_async_work(env, bridgeCallbackInfo->asyncWork);
    
    napi_value sum;
    napi_create_double(env, 1 + 1, &sum);

    return sum;
}

void touchHandle(float x, float y, int code, int pointerId){
    TouchInput touch;
    touch.id = pointerId;
    touch.x = x * g_display.dpi_scale_x;
    touch.y = y * g_display.dpi_scale_y;
    touch.flags = code;
    NativeTouch(touch);
}

namespace fs = std::filesystem;

EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
    

    napi_property_descriptor desc[] = {{"add", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr}};
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    std::vector<const char *> args;
    args.push_back("ppsspp");

    g_VFS.Register("", new DirectoryReader(Path("/data/storage/el1/bundle/entry/resources/resfile/assets")));
    NativeInit(1, &args[0], "/data/storage/el2/base/haps/entry/files", "/data/storage/el1/bundle/entry/resources/resfile", "/data/storage/el2/base/haps/entry/cache");
    OHOSVulkanContext *ctx = new OHOSVulkanContext();
    
 
    if (!ctx->InitAPI()) {
        INFO_LOG(SYSTEM, "Failed to initialize Vulkan, switching to OpenGL");
    } else {
        graphicsContext = ctx;
    }
    app.init();

//     try {
//         // 创建目标目录（如果不存在）
//         fs::rename("/data/storage/el1/bundle/entry/resources/resfile/iso/PSP_Sangokushi.iso",
//                    "data/storage/el2/base/haps/entry/files/PSP_Sangokushi.iso");
//         INFO_LOG(G3D, "文件移动成功");
//     } catch (fs::filesystem_error &e) {
//         INFO_LOG(G3D, "文件移动失败");
//     }
//  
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
