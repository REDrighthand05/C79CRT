#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/plugin.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    HMODULE module;
    C79CRTPluginGetApiFn get_api;
    const C79CRTPluginApi *api;
    const C79CRTPluginApiV2 *api_v2;
    FARPROC entry;

    if (argc != 2) {
        (void)fprintf(stderr, "FAIL: plugin path required\n");
        return 1;
    }
    module = LoadLibraryA(argv[1]);
    if (module == NULL) {
        (void)fprintf(stderr, "FAIL: LoadLibrary error %lu\n",
            (unsigned long)GetLastError());
        return 1;
    }
    entry = GetProcAddress(module, "c79crt_plugin_get_api");
    if (entry == NULL || sizeof(get_api) != sizeof(entry)) {
        (void)fprintf(stderr, "FAIL: missing entry point\n");
        FreeLibrary(module);
        return 1;
    }
    memcpy(&get_api, &entry, sizeof(get_api));
    api = get_api(C79CRT_PLUGIN_ABI_VERSION);
    if (api == NULL ||
        api->abi_version != C79CRT_PLUGIN_ABI_VERSION ||
        api->struct_size < sizeof(C79CRTPluginApi) ||
        strcmp(api->plugin_id, "com.redrighthand05.c79crt") != 0) {
        (void)fprintf(stderr, "FAIL: ABI contract\n");
        FreeLibrary(module);
        return 1;
    }
    api_v2 = (const C79CRTPluginApiV2 *)get_api(C79CRT_PLUGIN_ABI_V2);
    if (api_v2 == NULL || api_v2->v1.abi_version != C79CRT_PLUGIN_ABI_V2 ||
        api_v2->v1.struct_size < sizeof(C79CRTPluginApiV2) ||
        api_v2->create_v2 == NULL || api_v2->submit_status == NULL ||
        api_v2->submit_progress == NULL || api_v2->submit_alert == NULL ||
        api_v2->request_prompt == NULL ||
        api_v2->poll_input_event == NULL ||
        api_v2->query_capabilities == NULL ||
        get_api(C79CRT_PLUGIN_ABI_LATEST + 1U) != NULL) {
        (void)fprintf(stderr, "FAIL: ABI v2 contract\n");
        FreeLibrary(module);
        return 1;
    }
    (void)printf(
        "PASS: loaded %s %s ABI %u\n",
        api->plugin_name, api->plugin_version, api->abi_version
    );
    FreeLibrary(module);
    return 0;
}
