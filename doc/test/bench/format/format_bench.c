/*
 * format 性能基准：Xebec format_printf vs CRT snprintf
 *
 * 用例覆盖 int/i64/hex/f32/f64/string/mixed；
 * 浮点输出格式不完全相同（Xebec 最短往返，snprintf "%f" 六位小数），
 * 这里比的是耗时，不是字符串一致性。
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <string.h>
#include "core/format.h"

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

typedef qty_t (*xfn_t)(char* buff, qty_t size, void* user);
typedef int (*pfn_t)(char* buff, size_t size, void* user);

struct bench_case
{
	const char* name;
	qty_t n;
	xfn_t xfn;
	pfn_t pfn;
	void* user;
};

static s32_t v_int = 42;
static s64_t v_i64 = -1234567890123LL;
static u64_t v_u64 = 0xDEADBEEFCAFEBABEULL;
static f32_t v_f32 = 1.5f;
static f64_t v_f64 = 0.1;
static const char* v_str = "hello";
static object_t o_int;
static object_t o_i64;
static object_t o_u64;
static object_t o_f32;
static object_t o_f64;
static object_t o_str;
static object_t o_mix[3];

static qty_t x_int(char* b, qty_t n, void* u) { return format_printf(b, n, "%d", (object_t*)u, 1); }
static qty_t x_i64(char* b, qty_t n, void* u) { return format_printf(b, n, "%lld", (object_t*)u, 1); }
static qty_t x_hex(char* b, qty_t n, void* u) { return format_printf(b, n, "%llx", (object_t*)u, 1); }
static qty_t x_f32(char* b, qty_t n, void* u) { return format_printf(b, n, "%f", (object_t*)u, 1); }
static qty_t x_f32_fixed(char* b, qty_t n, void* u) { return format_printf(b, n, "%.3f", (object_t*)u, 1); }
static qty_t x_f64(char* b, qty_t n, void* u) { return format_printf(b, n, "%lf", (object_t*)u, 1); }
static qty_t x_str(char* b, qty_t n, void* u) { return format_printf(b, n, "%s", (object_t*)u, 1); }
static qty_t x_mix(char* b, qty_t n, void* u) { return format_printf(b, n, "%d %s %f", (object_t*)u, 3); }
static qty_t x_mix_fixed(char* b, qty_t n, void* u) { return format_printf(b, n, "%d %s %.3f", (object_t*)u, 3); }

static int p_int(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%d", v_int); }
static int p_i64(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%lld", v_i64); }
static int p_hex(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%llx", v_u64); }
static int p_f32(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%f", (double)v_f32); }
static int p_f32_fixed(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%.3f", (double)v_f32); }
static int p_f64(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%f", v_f64); }
static int p_str(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%s", v_str); }
static int p_mix(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%d %s %f", v_int, v_str, (double)v_f32); }
static int p_mix_fixed(char* b, size_t n, void* u) { (void)u; return snprintf(b, n, "%d %s %.3f", v_int, v_str, (double)v_f32); }

static void run_case(const struct bench_case* c)
{
	char buf[256];
	qty_t i = 0;
	double t0 = 0, t1 = 0;
	double x_ns = 0, p_ns = 0;
	for (i = 0; i < 1000; i++) g_sink += c->xfn(buf, sizeof(buf), c->user);
	t0 = now_ns();
	for (i = 0; i < c->n; i++) g_sink += c->xfn(buf, sizeof(buf), c->user);
	t1 = now_ns();
	x_ns = (t1 - t0) / (double)c->n;
	for (i = 0; i < 1000; i++) g_sink += (qty_t)c->pfn(buf, sizeof(buf), c->user);
	t0 = now_ns();
	for (i = 0; i < c->n; i++) g_sink += (qty_t)c->pfn(buf, sizeof(buf), c->user);
	t1 = now_ns();
	p_ns = (t1 - t0) / (double)c->n;
	printf("%s,n=%llu,xebec=%.2f,printf=%.2f,ratio=%.2f\n",
		c->name,
		(unsigned long long)c->n,
		x_ns,
		p_ns,
		x_ns / p_ns);
}

int main(void)
{
	struct bench_case cases[] = {
		{ "int", 1000000, x_int, p_int, &o_int },
		{ "i64", 1000000, x_i64, p_i64, &o_i64 },
		{ "u64_hex", 1000000, x_hex, p_hex, &o_u64 },
		{ "f32", 200000, x_f32, p_f32, &o_f32 },
		{ "f32_fixed", 500000, x_f32_fixed, p_f32_fixed, &o_f32 },
		{ "f64", 200000, x_f64, p_f64, &o_f64 },
		{ "string", 1000000, x_str, p_str, &o_str },
		{ "mixed", 200000, x_mix, p_mix, o_mix },
		{ "mixed_fixed", 500000, x_mix_fixed, p_mix_fixed, o_mix },
	};
	size_t i = 0;
	o_int.s32 = v_int;
	o_i64.s64 = v_i64;
	o_u64.u64 = v_u64;
	o_f32.f32 = v_f32;
	o_f64.f64 = v_f64;
	o_str.string = (char*)v_str;
	o_mix[0].s32 = v_int;
	o_mix[1].string = (char*)v_str;
	o_mix[2].f32 = v_f32;
	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) run_case(&cases[i]);
	printf("checksum=%llu\n", (unsigned long long)g_sink);
	return 0;
}
