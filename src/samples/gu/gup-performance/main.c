/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Record one callable list per frame. The GE draws the same particles in
 * every mode. Switch modes while paused to compare identical input data.
 */
#include "../common/gup-sample.h"
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("GUP performance", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define MAX_OBJECTS 4096
#define FRAMES 30
#define FORMAT (GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D)

enum { GU_UNCACHED, GUP_UNCACHED, GU_CACHED, GUP_CACHED, MODES };
static const char *names[] = {"sceGu uncached", "sceGup uncached", "sceGu cached", "sceGup cached"};

typedef struct {
	unsigned int color;
	short x, y, z, pad;
} Vertex;

// Four command words per non-indexed draw and one RET. Round up to cache lines.
static unsigned int ALIGN64 packets[MODES][4 * MAX_OBJECTS + 16];
static Vertex ALIGN64 particles[MAX_OBJECTS][2];

static ScePspFVector2 orbit[MAX_OBJECTS];

static void makeSpiral(void)
{
	for (int i = 0; i < MAX_OBJECTS; ++i) {
		float r = (i % 257) / 257.0f;
		float t = i % 5 * (2 * GU_PI / 5) + 3.5f * r + (i % 7) * 0.045f;
		orbit[i] = (ScePspFVector2){cosf(t) * r, sinf(t) * r};
	}
}

static void updateParticles(int count, float angle)
{
	static const unsigned int colors[] = {
		0xffefb848, 0xffe6ec64, 0xff976eff, 0xff80caff, 0xffe68797
	};
	// Rotate five spiral arms. Keep all geometry generation outside the timer.
	float c = cosf(angle), s = sinf(angle);
	for (int i = 0; i < count; ++i) {
		float x = orbit[i].x, y = orbit[i].y;
		int px = 239 + 195 * (c * x - s * y);
		int py = 103 + 65 * (s * x + c * y);
		int size = 2 + i % 3;
		unsigned int color = colors[i % 5];
		particles[i][0] = (Vertex){color, px, py, 0, 0};
		particles[i][1] = (Vertex){color, px + size, py + size, 0, 0};
	}
	sceKernelDcacheWritebackRange(particles, count * sizeof(particles[0]));
}

static int record(int mode, int count)
{
	void *list = packets[mode];
	int cached = mode == GU_CACHED || mode == GUP_CACHED;
	int bytes;
	if (mode == GU_UNCACHED || mode == GU_CACHED) {
		if (sceGuStart(cached ? GU_CALL_CACHED : GU_CALL, list) < 0)
			return -1;
		for (int i = 0; i < count; ++i)
			sceGuDrawArray(GU_SPRITES, FORMAT, 2, NULL, particles[i]);
		bytes = sceGuFinish();
	} else {
		SceGupContext ctx;
		if (cached)
			sceGupStart(&ctx, list, sizeof(packets[mode]));
		else
			sceGupStartUncached(&ctx, list, sizeof(packets[mode]));
		for (int i = 0; i < count; ++i)
			sceGupDrawArray(&ctx, GU_SPRITES, FORMAT, 2, NULL, particles[i]);
		sceGupPutRet(&ctx);
		bytes = sceGupEnd(&ctx);
	}
	if (cached && bytes > 0)
		sceKernelDcacheWritebackRange(list, bytes);
	return bytes;
}

typedef struct {
	unsigned int cpu, submit, fps;
} Timing;

static void overlay(const Timing times[], int mode, int count, int bytes, int paused, int automatic)
{
	textAt(2, 2, ACCENT);
	pspDebugScreenPrintf("03   LIST PERFORMANCE");
	textAt(35, 2, WHITE);
	pspDebugScreenPrintf("%4d draws   %5d bytes   %s", count, bytes, automatic ? "AUTO" : "HOLD");
	textAt(2, 22, MUTED);
	pspDebugScreenPrintf("   Mode                Record us   Submit+wait us   FPS   Saved");
	for (int i = 0; i < MODES; ++i) {
		textAt(2, 24 + i * 2, i == mode ? ACCENT : WHITE);
		pspDebugScreenPrintf("%c  %-17s", i == mode ? '>' : ' ', names[i]);
		if (!times[i].fps) {
			pspDebugScreenPrintf("         --               --    --      --");
			continue;
		}
		pspDebugScreenPrintf("%12u%17u%6u", times[i].cpu, times[i].submit, times[i].fps);
		if (i == GUP_UNCACHED || i == GUP_CACHED) {
			unsigned int base = times[i == GUP_CACHED ? GU_CACHED : GU_UNCACHED].cpu;
			if (base)
				pspDebugScreenPrintf("%7d%%", 100 - (int)((100 * times[i].cpu + base / 2) / base));
		}
	}
	textAt(2, 32, MUTED);
	pspDebugScreenPrintf("Left/Right Mode   Up/Down Count   Triangle Auto   X %s", paused ? "Resume" : "Pause");
}

int main(void)
{
	if (initDisplay() < 0)
		return 1;
	sceKernelDcacheWritebackInvalidateRange(packets, sizeof(packets));

	makeSpiral();
	int mode = GU_UNCACHED, count = 2048, paused = 0, automatic = 1;
	float angle = 0;
	Timing times[MODES] = {0};
	unsigned int cpu = 0, submit = 0, start = 0;
	int frames = 0, warmup = 1;
	while (running()) {
		unsigned int buttons = pressedButtons();
		int oldCount = count;
		if (buttons & PSP_CTRL_CROSS) paused ^= 1;
		if (buttons & PSP_CTRL_TRIANGLE) automatic ^= 1;
		if (buttons & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) {
			mode = (mode + (buttons & PSP_CTRL_LEFT ? MODES - 1 : 1)) % MODES;
			automatic = 0;
			frames = 0;
		}
		if ((buttons & PSP_CTRL_UP) && count < MAX_OBJECTS) count *= 2;
		if ((buttons & PSP_CTRL_DOWN) && count > 128) count /= 2;
		if (oldCount != count || (buttons & PSP_CTRL_CROSS)) {
			memset(times, 0, sizeof(times));
			frames = 0;
		}
		if (!frames) {
			cpu = submit = 0;
			start = sceKernelGetSystemTimeLow();
		}
		updateParticles(count, angle);

		// Record includes cache writeback. Submit+wait includes the direct
		// list, clear and GE completion. Only FPS includes the VBlank wait.
		unsigned int begin = sceKernelGetSystemTimeLow();
		int bytes = record(mode, count);
		unsigned int recorded = sceKernelGetSystemTimeLow();
		if (bytes != (4 * count + 1) * (int)sizeof(unsigned int))
			return quitSample(1);
		if (sceGuStart(GU_DIRECT, direct) < 0)
			return quitSample(2);
		sceGuClear(GU_COLOR_BUFFER_BIT);
		int result = sceGuCallList(packets[mode]);
		if (finishFrame() < 0 || result < 0)
			return quitSample(3);
		cpu += recorded - begin;
		submit += sceKernelGetSystemTimeLow() - recorded;

		overlay(times, mode, count, bytes, paused, automatic);
		presentFrame();
		if (!paused) angle += 0.014f;
		// The first frame starts partway through a refresh interval.
		if (warmup) {
			warmup = 0;
			continue;
		}
		if (++frames == FRAMES) {
			unsigned int elapsed = sceKernelGetSystemTimeLow() - start;
			times[mode] = (Timing){cpu / FRAMES, submit / FRAMES,
			                       (FRAMES * 1000000u + elapsed / 2) / elapsed};
			frames = 0;
			if (automatic) mode = (mode + 1) % MODES;
		}
	}
	return quitSample(0);
}
