#include "c79crt/pipe_v3.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    C79CRTPipeV3Message source;
    C79CRTPipeV3Message decoded;
    uint8_t wire[C79CRT_PIPE_V3_HEADER_SIZE + C79CRT_PIPE_V3_TEXT_MAX];
    size_t wire_size = 0U;
    memset(&source, 0, sizeof(source));
    source.type = C79CRT_V3_TEXT;
    source.request_id = 79U;
    source.color = C79CRT_COLOR_CRITICAL;
    source.severity = C79CRT_SEVERITY_CRITICAL;
    if (c79crt_pipe_v3_message_set_text(&source, "DISPLAY ONLY") !=
            C79CRT_STATUS_OK ||
        c79crt_pipe_v3_encode(
            &source, wire, sizeof(wire), &wire_size
        ) != C79CRT_STATUS_OK ||
        c79crt_pipe_v3_decode(wire, wire_size, &decoded) !=
            C79CRT_STATUS_OK) {
        return 1;
    }
    if (decoded.type != C79CRT_V3_TEXT ||
        c79crt_pipe_v3_type_is_terminal_to_host(decoded.type) ||
        strcmp(decoded.text, "DISPLAY ONLY") != 0) {
        return 1;
    }
    (void)printf(
        "%u-byte frame: TEXT remains display-only, request=%u\n",
        (unsigned int)wire_size, decoded.request_id
    );
    return 0;
}
