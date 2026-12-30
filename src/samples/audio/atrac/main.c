/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * ATRAC3 and ATRAC3plus finite playback example.
 */

#include <pspuser.h>
#include <pspdebug.h>
#include <pspatrac3.h>
#include <pspaudio.h>
#include <pspctrl.h>
#include <psputility.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("AtracSample", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(-1024);

#define MAX_FILE_SIZE (8 * 1024 * 1024)
#define MAX_SAMPLES 2048
#define CHANNELS 2
#define VOLUME (PSP_AUDIO_VOLUME_MAX / 2)

static u16 decoded[MAX_SAMPLES * CHANNELS] __attribute__((aligned(64)));
static u16 output[2][MAX_SAMPLES * CHANNELS] __attribute__((aligned(64)));
static volatile int stop_requested;

/* Keep normal PSP screen output and stdout (useful for emulator logs). */
#define LOG(...) do { printf(__VA_ARGS__); pspDebugScreenPrintf(__VA_ARGS__); } while (0)

static int exit_callback(int arg1, int arg2, void *common)
{
    stop_requested = 1;
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    int cb = sceKernelCreateCallback("Exit callback", exit_callback, NULL);
    if (cb >= 0) {
        sceKernelRegisterExitCallback(cb);
        sceKernelSleepThreadCB();
    }
    return 0;
}

static int should_stop(void)
{
    SceCtrlData pad;
    if (sceCtrlPeekBufferPositive(&pad, 1) > 0 && (pad.Buttons & PSP_CTRL_CROSS))
        stop_requested = 1;
    return stop_requested;
}

static u16 read_le16(const u8 *p)
{
    return p[0] | ((u16)p[1] << 8);
}

static u32 read_le32(const u8 *p)
{
    return p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

/* This sample uses the PSP's normal 44.1 kHz stereo output channel. */
static int check_wave(const u8 *data, size_t size)
{
    if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4))
        return 0;

    const size_t riff_size = read_le32(data + 4);
    if (riff_size < 4 || riff_size > size - 8)
        return 0;

    size_t pos = 12;
    const size_t end = riff_size + 8;
    int found_fmt = 0, found_data = 0;
    while (pos + 8 <= end) {
        const u8 *chunk = data + pos;
        const size_t length = read_le32(chunk + 4);
        pos += 8;
        if (length > end - pos)
            return 0;
        if (!memcmp(chunk, "fmt ", 4)) {
            if (length < 16 || read_le16(data + pos + 2) != CHANNELS ||
                read_le32(data + pos + 4) != 44100)
                return 0;
            const u16 format = read_le16(data + pos);
            if (format != 0x0270 && format != 0xfffe)
                return 0;
            found_fmt = 1;
        } else if (!memcmp(chunk, "data", 4)) {
            if (length == 0)
                return 0;
            found_data = 1;
        }
        pos += length;
        if (length & 1) {
            if (pos == end)
                return 0;
            ++pos;
        }
    }
    return found_fmt && found_data && pos == end;
}

static u8 *load_file(const char *name, size_t *size)
{
    FILE *file = fopen(name, "rb");
    u8 *data = NULL;
    if (!file)
        return NULL;

    if (fseek(file, 0, SEEK_END) != 0)
        goto done;
    long length = ftell(file);
    if (length <= 0 || length > MAX_FILE_SIZE || fseek(file, 0, SEEK_SET) != 0)
        goto done;

    data = memalign(64, (size_t)length);
    if (!data)
        goto done;
    if (fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        data = NULL;
    } else {
        *size = (size_t)length;
    }
done:
    fclose(file);
    return data;
}

static int drain_channel(int channel)
{
    /* At most one block remains after the last blocking output call. */
    for (int i = 0; i < 2000; ++i) {
        int rest = sceAudioGetChannelRestLen(channel);
        if (rest <= 0)
            return rest;
        sceKernelDelayThread(1000);
    }
    return -1;
}

static int play_file(const char *name, int expected_max)
{
    size_t size = 0;
    u8 *data = load_file(name, &size);
    int id = -1, channel = -1, result = -1;
    int ret, max_samples, end_sample, loop_start, loop_end;
    u32 channels;
    int pending = 0, buffer = 0, submitted = 0, end = 0, empty_frames = 0;

    LOG("\n%s\n", name);
    if (!data || !check_wave(data, size)) {
        LOG("Cannot read a 44.1 kHz stereo AT3 file.\n");
        goto cleanup;
    }

    /* The decoder recognizes the codec from its RIFF/WAVE header. */
    id = sceAtracSetDataAndGetID(data, (SceSize)size);
    if (id < 0) {
        LOG("sceAtracSetDataAndGetID: 0x%08X\n", (unsigned)id);
        goto cleanup;
    }
    ret = sceAtracGetMaxSample(id, &max_samples);
    if (ret < 0) {
        LOG("sceAtracGetMaxSample: 0x%08X\n", (unsigned)ret);
        goto cleanup;
    }
    if (max_samples != expected_max || max_samples > MAX_SAMPLES) {
        LOG("Expected %d samples/frame, got %d.\n", expected_max, max_samples);
        goto cleanup;
    }
    ret = sceAtracGetChannel(id, &channels);
    if (ret < 0 || channels != CHANNELS) {
        LOG("Expected stereo ATRAC input.\n");
        goto cleanup;
    }

    /* A file without loop metadata is already non-looping. */
    ret = sceAtracGetSoundSample(id, &end_sample, &loop_start, &loop_end);
    if (ret < 0) {
        LOG("sceAtracGetSoundSample: 0x%08X\n", (unsigned)ret);
        goto cleanup;
    }
    if (loop_start >= 0 && loop_end > loop_start) {
        ret = sceAtracSetLoopNum(id, 0);
        if (ret < 0) {
            LOG("sceAtracSetLoopNum: 0x%08X\n", (unsigned)ret);
            goto cleanup;
        }
    }

    channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, max_samples,
                                PSP_AUDIO_FORMAT_STEREO);
    if (channel < 0) {
        LOG("sceAudioChReserve: 0x%08X\n", (unsigned)channel);
        goto cleanup;
    }

    LOG("Decoding %d-sample frames (X cancels).\n", max_samples);
    while (!end && !should_stop()) {
        int samples = 0, remains = 0;
        ret = sceAtracDecodeData(id, decoded, &samples, &end, &remains);
        if (ret == (int)PSP_ATRAC_ERROR_ALLDATA_WAS_DECODED) {
            end = 1;
            break;
        }
        if (ret < 0) {
            LOG("sceAtracDecodeData: 0x%08X\n", (unsigned)ret);
            goto cleanup;
        }
        if (samples < 0 || samples > max_samples) {
            LOG("Invalid decoded sample count: %d.\n", samples);
            goto cleanup;
        }
        if (samples == 0 && !end) {
            if (++empty_frames > 4) {
                LOG("Decoder stopped making progress.\n");
                goto cleanup;
            }
        } else {
            empty_frames = 0;
        }

        /* Pack partial decoded frames into full hardware output blocks.
         * Alternating buffers keeps queued PCM untouched during playback. */
        for (int read = 0; read < samples;) {
            int copy = samples - read;
            if (copy > max_samples - pending)
                copy = max_samples - pending;
            memcpy(output[buffer] + pending * CHANNELS,
                   decoded + read * CHANNELS, copy * CHANNELS * sizeof(u16));
            pending += copy;
            read += copy;
            if (pending == max_samples) {
                ret = sceAudioOutputBlocking(channel, VOLUME, output[buffer]);
                if (ret < 0) {
                    LOG("sceAudioOutputBlocking: 0x%08X\n", (unsigned)ret);
                    goto cleanup;
                }
                submitted += pending;
                pending = 0;
                buffer ^= 1;
            }
        }
    }

    if (stop_requested) {
        LOG("Cancelled.\n");
        result = 1;
        goto cleanup;
    }
    /* Do not discard the last short frame, or play stale buffer contents. */
    if (pending > 0) {
        memset(output[buffer] + pending * CHANNELS, 0,
               (max_samples - pending) * CHANNELS * sizeof(u16));
        ret = sceAudioOutputBlocking(channel, VOLUME, output[buffer]);
        if (ret < 0) {
            LOG("Final sceAudioOutputBlocking: 0x%08X\n", (unsigned)ret);
            goto cleanup;
        }
        submitted += pending;
    }
    if (submitted <= 0) {
        LOG("No audio decoded.\n");
        goto cleanup;
    }

    LOG("Decoded and queued %d samples/channel.\n", submitted);
    result = 0;

cleanup:
    if (channel >= 0) {
        ret = drain_channel(channel);
        if (ret < 0) {
            LOG("Audio drain failed: 0x%08X\n", (unsigned)ret);
            result = -1;
        }
        ret = sceAudioChRelease(channel);
        if (ret < 0) {
            LOG("sceAudioChRelease: 0x%08X\n", (unsigned)ret);
            result = -1;
        }
    }
    if (id >= 0) {
        ret = sceAtracReleaseAtracID(id);
        if (ret < 0) {
            LOG("sceAtracReleaseAtracID: 0x%08X\n", (unsigned)ret);
            result = -1;
        }
    }
    free(data);
    if (result == 0)
        LOG("Playback complete.\n");
    return result;
}

static int load_module(int module, int *owned)
{
    int ret = sceUtilityLoadModule(module);
    if (ret >= 0) {
        *owned = 1;
        return 0;
    }
    if (ret == (int)SCE_ERROR_MODULE_ALREADY_LOADED)
        return 0;
    LOG("Load module 0x%X failed: 0x%08X\n", module, (unsigned)ret);
    return -1;
}

int main(int argc, char *argv[])
{
    int avcodec = 0, atrac = 0, result = -1, ret;
    pspDebugScreenInit();
    LOG("ATRAC3 / ATRAC3plus playback sample\n");

    int thid = sceKernelCreateThread("callback", callback_thread, 0x11, 0x1000, 0, NULL);
    if (thid >= 0)
        sceKernelStartThread(thid, 0, NULL);

    if (load_module(PSP_MODULE_AV_AVCODEC, &avcodec) < 0 ||
        load_module(PSP_MODULE_AV_ATRAC3PLUS, &atrac) < 0)
        goto cleanup;

    result = play_file("atrac3.at3", 1024);
    if (result == 0 && !should_stop())
        result = play_file("atrac3plus.at3", 2048);

cleanup:
    if (atrac) {
        ret = sceUtilityUnloadModule(PSP_MODULE_AV_ATRAC3PLUS);
        if (ret < 0) {
            LOG("Unload ATRAC module: 0x%08X\n", (unsigned)ret);
            result = -1;
        }
    }
    if (avcodec) {
        ret = sceUtilityUnloadModule(PSP_MODULE_AV_AVCODEC);
        if (ret < 0) {
            LOG("Unload AVCODEC module: 0x%08X\n", (unsigned)ret);
            result = -1;
        }
    }
    LOG("\nResult: %s\n", result == 0 ? "OK" : result == 1 ? "Cancelled" : "Error");
    if (!stop_requested)
        sceKernelDelayThread(2000000);
    sceKernelExitGame();
    return result;
}
