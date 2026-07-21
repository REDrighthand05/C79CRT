#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/plugin.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    HMODULE module;
    FARPROC entry;
    C79CRTPluginGetApiFn get_api;
    const C79CRTPluginApi *v1;
    const C79CRTPluginApiV2 *v2;
    if (argc != 2) {
        (void)fprintf(stderr, "usage: lab-dll PATH-TO-PLUGIN\n");
        return 2;
    }
    module = LoadLibraryA(argv[1]);
    if (module == NULL) {
        return 1;
    }
    entry = GetProcAddress(module, "c79crt_plugin_get_api");
    if (entry == NULL || sizeof(entry) != sizeof(get_api)) {
        FreeLibrary(module);
        return 1;
    }
    memcpy(&get_api, &entry, sizeof(get_api));
    v1 = get_api(C79CRT_PLUGIN_ABI_V1);
    v2 = (const C79CRTPluginApiV2 *)get_api(C79CRT_PLUGIN_ABI_V2);
    if (v1 == NULL || v2 == NULL || v1->create == NULL ||
        v2->create_v2 == NULL) {
        FreeLibrary(module);
        return 1;
    }
    (void)printf(
        "loaded %s; ABI v1 size=%u, ABI v2 size=%u\n",
        v1->plugin_name, v1->struct_size, v2->v1.struct_size
    );
    FreeLibrary(module);
    (void)puts("unloaded only after all handles are absent");
    return 0;
}
