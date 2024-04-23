#include "napi/native_api.h"
#include <native_window/external_window.h>
#include <ace/xcomponent/native_interface_xcomponent.h>


#include "Common/Log.h"
#include "Common/LogReporting.h"

#include "Common/Net/Resolve.h"
#include "Common/GPU/OpenGL/GLCommon.h"
#include "Common/GPU/OpenGL/GLFeatures.h"

#include "Common/System/Display.h"
#include "Common/System/NativeApp.h"
#include "Common/System/System.h"
#include "Common/System/OSD.h"
#include "Common/System/Request.h"
#include "Common/Thread/ThreadUtil.h"
#include "Common/File/Path.h"
#include "Common/File/DirListing.h"
#include "Common/File/VFS/VFS.h"
#include "Common/File/VFS/DirectoryReader.h"
#include "Common/File/VFS/ZipFileReader.h"
#include "Common/File/AndroidStorage.h"
#include "Common/Input/InputState.h"
#include "Common/Input/KeyCodes.h"
#include "Common/Profiler/Profiler.h"
#include "Common/Math/math_util.h"
#include "Common/Data/Text/Parsers.h"
#include "Common/VR/PPSSPPVR.h"
#include "Common/GPU/Vulkan/VulkanLoader.h"

#include "Common/GraphicsContext.h"
#include "Common/StringUtils.h"
#include "Common/TimeUtil.h"
#include "Core/Config.h"
#include "Core/ConfigValues.h"
#include "Core/Loaders.h"
#include "Core/FileLoaders/LocalFileLoader.h"
#include "Core/KeyMap.h"
#include "Core/System.h"
#include "Core/HLE/sceUsbCam.h"
#include "Core/HLE/sceUsbGps.h"
#include "Common/CPUDetect.h"
#include "Common/Log.h"
#include "UI/GameInfoCache.h"


static napi_value Add(napi_env env, napi_callback_info info)
{
    size_t requireArgc = 2;
    size_t argc = 2;
    napi_value args[2] = {nullptr};

    napi_get_cb_info(env, info, &argc, args , nullptr, nullptr);

    napi_valuetype valuetype0;
    napi_typeof(env, args[0], &valuetype0);

    napi_valuetype valuetype1;
    napi_typeof(env, args[1], &valuetype1);

    double value0;
    napi_get_value_double(env, args[0], &value0);

    double value1;
    napi_get_value_double(env, args[1], &value1);

    napi_value sum;
    napi_create_double(env, value0 + value1, &sum);

    return sum;

}
static napi_value Native_Init(napi_env env, napi_callback_info info)
{
    Path apkPath("/data/storage/el2/base/haps/entry/");
    g_VFS.Register("", ZipFileReader::Create(apkPath, "assets/"));
    
    std::string user_data_path = "/data/storage/el2/base/haps/entry/files";
    std::string externalStorageDir = "";
    std::string cacheDir = "/data/storage/el2/base/haps/entry/cache";
    std::string app_name;
    std::string app_nice_name;
    std::string version;
    bool landscape;
    NativeGetAppInfo(&app_name, &app_nice_name, &landscape, &version);
    std::vector<const char *> args;
    args.push_back(app_name.c_str());
    NativeInit((int)args.size(), &args[0], user_data_path.c_str(), externalStorageDir.c_str(), cacheDir.c_str());
    
    return nullptr;

}


EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports)
{
    napi_property_descriptor desc[] = {
        { "add", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "init", nullptr, Native_Init, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "queryConfig", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "setDisplayParameters", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "backbufferResize", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "getDesiredBackbufferWidth", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "getDesiredBackbufferHeight", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr }
    };
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    napi_value exportInstance;
    napi_get_named_property(env, exports, "__NATIVE_XCOMPONENT_OBJ__", &exportInstance);
    OH_NativeXComponent *nativeXComponent = nullptr;
    if (napi_unwrap(env, exportInstance, reinterpret_cast<void **>(&nativeXComponent)) != napi_ok) {
    } else {
        char idStr[OH_XCOMPONENT_ID_LEN_MAX + 1] = {'\0'};
        uint64_t idSize = OH_XCOMPONENT_ID_LEN_MAX + 1;
        OH_NativeXComponent_GetXComponentId(nativeXComponent, idStr, &idSize);
        if (nativeXComponent != nullptr) {
            //OH_NativeXComponent_RegisterCallback(nativeXComponent, &PluginRender::m_callback);
            //OH_NativeXComponent_RegisterMouseEventCallback(nativeXComponent, &PluginRender::m_mouse_callback);
        }
    }
    return exports;
}
EXTERN_C_END

static napi_module demoModule = {
    .nm_version =1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "entry",
    .nm_priv = ((void*)0),
    .reserved = { 0 },
};

extern "C" __attribute__((constructor)) void RegisterEntryModule(void)
{
    napi_module_register(&demoModule);
}
