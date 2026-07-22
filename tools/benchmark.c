#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/crt.h"
#include "c79crt/render.h"
#include "c79crt/screen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BENCHMARK_FRAMES 600U

static int compare_ticks(const void *left, const void *right)
{
    const LONGLONG a = *(const LONGLONG *)left;
    const LONGLONG b = *(const LONGLONG *)right;
    return a < b ? -1 : a > b ? 1 : 0;
}

int main(int argc, char **argv)
{
    const char *profile_name;
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 ||
                    strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-benchmark [demonstration|operator|clean]");
        return 0;
    }
    if (argc > 2) {
        (void)fputs(
            "usage: c79crt-benchmark [demonstration|operator|clean]\n",
            stderr
        );
        return 2;
    }
    profile_name = argc > 1 ? argv[1] : "demonstration";
    const C79CRTProfile *profile = c79crt_profile_find(profile_name);
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTCompositor *compositor = NULL;
    LARGE_INTEGER frequency;
    LONGLONG samples[BENCHMARK_FRAMES];
    LONGLONG render_samples[BENCHMARK_FRAMES];
    LONGLONG compose_samples[BENCHMARK_FRAMES];
    LONGLONG total = 0;
    LONGLONG render_total = 0;
    LONGLONG compose_total = 0;
    unsigned int frame;
    C79CRTStatus status;

    if (profile == NULL) {
        (void)fprintf(stderr, "unknown profile: %s\n", profile_name);
        return 2;
    }
    if (!QueryPerformanceFrequency(&frequency)) {
        return 1;
    }
    status = c79crt_screen_create(profile->columns, profile->rows, &screen);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &compositor);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_screen_write(
            screen,
            "C79CRT OFFLINE BENCHMARK 80X25 / 8X16 / CRT HISTORY",
            0U
        );
    }
    for (frame = 0U; frame < BENCHMARK_FRAMES &&
         status == C79CRT_STATUS_OK; ++frame) {
        LARGE_INTEGER start;
        LARGE_INTEGER rendered;
        LARGE_INTEGER end;
        (void)QueryPerformanceCounter(&start);
        status = c79crt_renderer_render(renderer, screen, frame & 1U);
        (void)QueryPerformanceCounter(&rendered);
        if (status == C79CRT_STATUS_OK) {
            status = c79crt_compositor_compose(
                compositor, c79crt_renderer_surface(renderer), 16U
            );
        }
        (void)QueryPerformanceCounter(&end);
        render_samples[frame] = rendered.QuadPart - start.QuadPart;
        compose_samples[frame] = end.QuadPart - rendered.QuadPart;
        samples[frame] = end.QuadPart - start.QuadPart;
        render_total += render_samples[frame];
        compose_total += compose_samples[frame];
        total += samples[frame];
    }
    if (status == C79CRT_STATUS_OK) {
        double average_ms;
        double render_average_ms;
        double compose_average_ms;
        double p99_ms;
        double render_p99_ms;
        double compose_p99_ms;
        qsort(
            samples, BENCHMARK_FRAMES, sizeof(samples[0]), compare_ticks
        );
        qsort(
            render_samples, BENCHMARK_FRAMES,
            sizeof(render_samples[0]), compare_ticks
        );
        qsort(
            compose_samples, BENCHMARK_FRAMES,
            sizeof(compose_samples[0]), compare_ticks
        );
        average_ms = (double)total * 1000.0 /
            ((double)frequency.QuadPart * BENCHMARK_FRAMES);
        render_average_ms = (double)render_total * 1000.0 /
            ((double)frequency.QuadPart * BENCHMARK_FRAMES);
        compose_average_ms = (double)compose_total * 1000.0 /
            ((double)frequency.QuadPart * BENCHMARK_FRAMES);
        p99_ms = (double)samples[(BENCHMARK_FRAMES * 99U) / 100U] *
            1000.0 / (double)frequency.QuadPart;
        render_p99_ms =
            (double)render_samples[(BENCHMARK_FRAMES * 99U) / 100U] *
            1000.0 / (double)frequency.QuadPart;
        compose_p99_ms =
            (double)compose_samples[(BENCHMARK_FRAMES * 99U) / 100U] *
            1000.0 / (double)frequency.QuadPart;
        (void)printf(
            "profile=%s frames=%u total_avg=%.3f total_p99=%.3f "
            "render_avg=%.3f render_p99=%.3f "
            "compose_avg=%.3f compose_p99=%.3f "
            "budget60=16.667 budget75=13.333\n",
            profile->name, BENCHMARK_FRAMES, average_ms, p99_ms,
            render_average_ms, render_p99_ms,
            compose_average_ms, compose_p99_ms
        );
    }
    c79crt_compositor_destroy(compositor);
    c79crt_renderer_destroy(renderer);
    c79crt_screen_destroy(screen);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
