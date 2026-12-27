/* s3eVideo: full-screen playback through the platform (sceAvPlayer on the
 * Vita, none on the harness).
 *
 * The game's player object (docs/RE_NOTES.md, "Videos") calls s3eVideoPlay
 * in its constructor and asks s3eVideoIsPlaying right after: 1 makes it
 * register a stop callback and wait, 0 makes it end and move on. The whole
 * file plays inside s3eVideoPlay, so by then the answer is always 0, whether
 * the video finished, was skipped or could not be played, and there is never
 * a callback to deliver.
 */
#include "s3e/s3e_internal.h"
#include "platform/platform.h"

#include <stdio.h>
#include <string.h>

/* The game asks for the copy it would have made in its writable folder
 * (patches.c skips the copy), so fall back to the shipped file. */
static int find_video(const char *name, char *path, size_t n)
{
    char alt[300];
    const char *base = strrchr(name, '/');
    if (sf_file_disk_path(name, path, n) == 0)
        return 0;
    snprintf(alt, sizeof(alt), "assets/video/%s", base ? base + 1 : name);
    return sf_file_disk_path(alt, path, n);
}

static int32_t sf_s3eVideoPlay(const char *name, uint32_t repeat, int32_t x, int32_t y,
                               int32_t w, int32_t h)
{
    char path[512];
    int r;
    if (!name || find_video(name, path, sizeof(path)) != 0) {
        LOGW("s3eVideoPlay(%s): not found, skipped", name ? name : "(null)");
        return S3E_RESULT_ERROR;
    }
    if (!sf_thread_is_main()) {   /* it draws: only the GL thread can */
        LOGW("s3eVideoPlay(%s): not on the main thread, skipped", name);
        return S3E_RESULT_ERROR;
    }
    LOGI("s3eVideoPlay(%s) -> %s", name, path);
    r = sf_plat_video_play(path);
    if (r != 0) {
        LOGW("s3eVideoPlay(%s): cannot be played, skipped", name);
        return S3E_RESULT_ERROR;
    }
    return S3E_RESULT_SUCCESS;
}

static int32_t sf_s3eVideoIsPlaying(void) { return 0; }
static int32_t sf_s3eVideoStop(void) { return S3E_RESULT_SUCCESS; }
static int32_t sf_s3eVideoRegister(uint32_t id, s3eCallback fn, void *ud) { return S3E_RESULT_SUCCESS; }
static int32_t sf_s3eVideoUnRegister(uint32_t id, s3eCallback fn) { return S3E_RESULT_SUCCESS; }

const sf_export sf_exports_video[] = {
    { "s3eVideoPlay", (void *)sf_s3eVideoPlay },
    { "s3eVideoIsPlaying", (void *)sf_s3eVideoIsPlaying },
    { "s3eVideoStop", (void *)sf_s3eVideoStop },
    { "s3eVideoRegister", (void *)sf_s3eVideoRegister },
    { "s3eVideoUnRegister", (void *)sf_s3eVideoUnRegister },
    { NULL, NULL }
};
