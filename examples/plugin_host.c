#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/plugin.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *plugin_path =
        argc > 1 ? argv[1] : "c79crt-plugin.dll";
    HMODULE module;
    C79CRTPluginGetApiFn get_api;
    const C79CRTPluginApi *api;
    C79CRTPluginConfig config;
    C79CRTPluginHandle handle = NULL;
    C79CRTStatus status;
    DWORD started;
    FARPROC entry;
    int announced = 0;

    module = LoadLibraryA(plugin_path);
    if (module == NULL) {
        (void)fprintf(
            stderr, "LoadLibrary failed for %s (error %lu)\n",
            plugin_path, (unsigned long)GetLastError()
        );
        return 1;
    }
    entry = GetProcAddress(module, "c79crt_plugin_get_api");
    if (entry == NULL || sizeof(get_api) != sizeof(entry)) {
        (void)fprintf(stderr, "plugin entry point not found\n");
        FreeLibrary(module);
        return 1;
    }
    memcpy(&get_api, &entry, sizeof(get_api));
    api = get_api(C79CRT_PLUGIN_ABI_VERSION);
    if (api == NULL || api->abi_version != C79CRT_PLUGIN_ABI_VERSION ||
        api->struct_size < sizeof(C79CRTPluginApi)) {
        (void)fprintf(stderr, "plugin ABI mismatch\n");
        FreeLibrary(module);
        return 1;
    }

    (void)printf(
        "Mounted %s %s (%s)\n",
        api->plugin_name, api->plugin_version, api->plugin_id
    );
    config.struct_size = sizeof(config);
    config.abi_version = C79CRT_PLUGIN_ABI_VERSION;
    config.title = "C79 CRT - Plugin Host Example";
    config.profile_id = "exidy";
    config.flags = C79CRT_PLUGIN_FLAG_HOST_CONNECTED;
    config.reserved = 0U;
    status = api->create(&config, &handle);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "plugin create failed: %d\n", (int)status);
        FreeLibrary(module);
        return 1;
    }

    started = GetTickCount();
    while (api->is_running(handle)) {
        status = api->tick(handle);
        if (status != C79CRT_STATUS_OK) {
            break;
        }
        if (!announced && GetTickCount() - started > 3000U) {
            (void)api->submit_text(
                handle,
                C79CRT_COLOR_SUCCESS,
                "HOST EVENT: PLUGIN ABI LINK ACTIVE [ OK ]",
                12U
            );
            announced = 1;
        }
        Sleep(1U);
    }

    api->destroy(handle);
    FreeLibrary(module);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
