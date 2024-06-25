
#include "Common/File/VFS/VFS.h"
#include "Common/File/VFS/DirectoryReader.h"
#include "Common/System/NativeApp.h"
#include "Common/Input/InputState.h"
#include "Core/Config.h"
#include "manager/plugin_manager.h"

#include "ppsspp/Common/GPU/Vulkan/VulkanContext.h"
#include "ppsspp/ohos/OHOSVulkanContext.h"
#include "napi/native_api.h"
#include "test-vulkan.h"
#include "ppsspp/ohos/app-ohos.h"

static std::mutex renderLock;
static std::mutex frameCommandLock;
static  OHOSVulkanContext* graphicsContext;

static test::HelloTriangleApplication app;
static bool  renderer_inited = false;


static napi_value Add(napi_env env, napi_callback_info i) {
    if(renderer_inited)
        return nullptr;
    g_Config.bRenderMultiThreading = false;
    graphicsContext->InitFromRenderThread((void *)PluginRender::window, 399, 333, 1, 0);
    VulkanContext *g_Vulkan = (VulkanContext *)graphicsContext->GetAPIContext();
    bool  exitRenderLoop  =false;
    graphicsContext->ThreadStart();
    renderer_inited = true;
 
    Draw::DrawContext* draw = graphicsContext->GetDrawContext();
    if (!exitRenderLoop) {
        if (!NativeInitGraphics(graphicsContext)) {
            ERROR_LOG(G3D, "Failed to initialize graphics.");
            // Gonna be in a weird state here..
        }
        app.run(*g_Vulkan, *draw);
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
        

    napi_value sum;
    napi_create_double(env, 1 + 1, &sum);

    return sum;
}
// XComponent在创建Suface时的回调函数

// static void ProcessFrameCommands(JNIEnv *env) {
//     while (!frameCommands.empty()) {
//         FrameCommand frameCmd;
//         frameCmd = frameCommands.front();
//         frameCommands.pop();
//
//         INFO_LOG(SYSTEM, "frameCommand '%s' '%s'", frameCmd.command.c_str(), frameCmd.params.c_str());
//
//         jstring cmd = env->NewStringUTF(frameCmd.command.c_str());
//         jstring param = env->NewStringUTF(frameCmd.params.c_str());
//         env->CallVoidMethod(nativeActivity, postCommand, cmd, param);
//         env->DeleteLocalRef(cmd);
//         env->DeleteLocalRef(param);
//     }
// }
void touchHandle(float x, float y, int code, int pointerId){
    TouchInput touch;
    touch.id = pointerId;
    touch.x = x * g_display.dpi_scale_x;
    touch.y = y * g_display.dpi_scale_y;
    touch.flags = code;
    NativeTouch(touch);
}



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
