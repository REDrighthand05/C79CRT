#include "c79crt/device.h"
#include "c79crt/pipe_client.h"
#include "c79crt/pipe_v3_client.h"

#include <stdio.h>

int main(void)
{
    if (c79crt_device_create(NULL, NULL) !=
            C79CRT_STATUS_INVALID_ARGUMENT ||
        c79crt_pipe_client_connect(NULL, 0U, NULL) !=
            C79CRT_STATUS_INVALID_ARGUMENT ||
        c79crt_pipe_v3_client_connect(NULL, 0U, NULL) !=
            C79CRT_STATUS_INVALID_ARGUMENT) {
        (void)fputs("FAIL: installed SDK entry-point contract\n", stderr);
        return 1;
    }
    (void)puts("PASS: device, Pipe v2, and Pipe v3 SDK symbols link");
    return 0;
}
