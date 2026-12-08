/*
 * relay 可用性/性能基准
 *
 * 测同步 out、过滤、fout、异步 aout 入队、aout+flush、批量 flush。
 *
 * 构建（Windows/MSVC）:
 *   cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> diag_bench.c ^
 *      <repo>\core\diag\relay.c <repo>\core\mory\mory.c <repo>\core\mem.c ^
 *      <repo>\core\system\*.c /Fe:diag_bench.exe
 *
 * 构建（Linux/gcc）:
 *   gcc -std=c11 -O2 -I <repo> diag_bench.c \
 *      <repo>/core/diag/relay.c <repo>/core/mory/mory.c <repo>/core/mem.c \
 *      <repo>/core/system/*.c -pthread -ldl -lm -lcap -o diag_bench
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <string.h>
#include "core/errorcode.h"
#include "core/diag/relay.h"
#include "core/mory/mory.h"

#if defined(_WIN32)
#include <windows.h>
static double now_ns(void)
{
	LARGE_INTEGER f, c;
	QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&c);
	return (double)c.QuadPart * 1e9 / (double)f.QuadPart;
}
#else
#include <time.h>
static double now_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
#endif

static qty_t g_sink = 0;
static char g_data[4096];

static void sink_cb(void* user, const char* data, qty_t len)
{
	(void)user;
	g_sink += len + (unsigned char)data[0];
}

static int setup(qty_t sinks, qty_t buffer)
{
	qty_t i = 0;
	if (diag_relay_init(sinks, 8, buffer, 0) != ERROR_NULL) return 0;
	for (i = 0; i < sinks; i++)
	{
		if (!diag_relay_add(i, sink_cb, 0))
		{
			diag_relay_clean();
			return 0;
		}
	}
	return 1;
}

static qty_t pow2_ceil(qty_t n)
{
	qty_t p = 1;
	while (p < n) p <<= 1;
	return p;
}

static void report(const char* name, qty_t n, double ns, qty_t payload, qty_t sinks)
{
	printf("%s,payload=%llu,sinks=%llu,n=%llu,ns/op=%.2f,checksum=%llu\n",
		name,
		(unsigned long long)payload,
		(unsigned long long)sinks,
		(unsigned long long)n,
		ns,
		(unsigned long long)g_sink);
}

static void bench_out(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	double t0 = 0, t1 = 0;
	if (!setup(sinks, 1024 * 1024)) { printf("out,FAIL\n"); return; }
	g_sink = 0;
	for (i = 0; i < 1000; i++) diag_relay_out(1, 1, g_data, payload);
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++) diag_relay_out(1, 1, g_data, payload);
	t1 = now_ns();
	report("out", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

static void bench_out_filtered(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	double t0 = 0, t1 = 0;
	if (!setup(sinks, 1024 * 1024)) { printf("out_off,FAIL\n"); return; }
	diag_relay_channel(1, 0);
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++) diag_relay_out(1, 1, g_data, payload);
	t1 = now_ns();
	report("out_filtered", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

static void bench_fout(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	double t0 = 0, t1 = 0;
	if (!setup(sinks, 1024 * 1024)) { printf("fout,FAIL\n"); return; }
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++) diag_relay_fout(g_data, payload);
	t1 = now_ns();
	report("fout", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

static void bench_aout(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	qty_t stride = sizeof(qty_t) * 3 + payload;
	qty_t buffer = pow2_ceil(n * stride + 4096);
	double t0 = 0, t1 = 0;
	if (!setup(sinks, buffer)) { printf("aout,FAIL\n"); return; }
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++) diag_relay_aout(1, 1, g_data, payload);
	t1 = now_ns();
	diag_relay_flush();
	report("aout", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

static void bench_aout_flush(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	double t0 = 0, t1 = 0;
	if (!setup(sinks, 1024 * 1024)) { printf("aout_flush,FAIL\n"); return; }
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++)
	{
		diag_relay_aout(1, 1, g_data, payload);
		diag_relay_flush();
	}
	t1 = now_ns();
	report("aout_flush", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

static void bench_aout_batch(qty_t payload, qty_t sinks, qty_t n)
{
	qty_t i = 0;
	qty_t stride = sizeof(qty_t) * 3 + payload;
	qty_t buffer = pow2_ceil(n * stride + 4096);
	double t0 = 0, t1 = 0;
	if (!setup(sinks, buffer)) { printf("aout_batch,FAIL\n"); return; }
	g_sink = 0;
	t0 = now_ns();
	for (i = 0; i < n; i++) diag_relay_aout(1, 1, g_data, payload);
	diag_relay_flush();
	t1 = now_ns();
	report("aout_batch_flush", n, (t1 - t0) / (double)n, payload, sinks);
	diag_relay_clean();
}

int main(void)
{
	memset(g_data, 'a', sizeof(g_data));
	mory_init(0, 0, 0, 0);

	bench_out(32, 1, 1000000);
	bench_out(32, 4, 1000000);
	bench_out(32, 8, 500000);
	bench_out(16, 4, 500000);
	bench_out(64, 4, 500000);
	bench_out(256, 4, 100000);
	bench_out(1024, 4, 50000);
	bench_out_filtered(32, 4, 1000000);
	bench_fout(32, 4, 1000000);

	bench_aout(16, 4, 200000);
	bench_aout(64, 4, 100000);
	bench_aout(256, 4, 50000);
	bench_aout(1024, 4, 20000);
	bench_aout_flush(64, 4, 100000);
	bench_aout_batch(64, 4, 100000);

	return 0;
}
