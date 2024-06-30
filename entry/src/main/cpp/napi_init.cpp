
#include "manager/plugin_manager.h"

#include "napi/native_api.h"
#include "ppsspp/ohos/app-ohos.h"



static napi_value Add(napi_env env, napi_callback_info i) {
    DisplayRender(env, (void *)PluginRender::window);
    napi_value sum;
    napi_create_double(env, 1 + 1, &sum);
    return sum;
}






EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
    napi_property_descriptor desc[] = {
        {"add", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr}
    };
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    ExportApi(env, exports);
    Native_Init(env, nullptr);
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
