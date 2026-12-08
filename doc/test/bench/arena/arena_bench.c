/*
 * arena 优势/劣势区间测试
 *
 * 优势：小对象、顺序分配、批量释放。
 * 劣势：对象接近段大小（段尾浪费）、随机单独释放（bump 不能复用空洞）。
 *
 * 构建（Windows/MSVC）：
 *   cl /nologo /W4 /utf-8 /std:c11 /I <repo> arena_bench.c ^
 *      <repo>\core\struct\arena.c <repo>\core\mem.c /Fe:arena_bench.exe
 *
 * 构建（Linux/gcc）：
 *   gcc -std=c11 -O2 -I <repo> arena_bench.c <repo>/core/struct/arena.c \
 *       <repo>/core/mem.c -o arena_bench
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include "core/struct/arena.h"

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

#define ARENA_CAP (16u * 1024u * 1024u)

static qty_t align8(qty_t n)
{
	return (n + sizeof(qty_t) - 1) & ~(qty_t)(sizeof(qty_t) - 1);
}

static struct arena* make_arena(qty_t seg, void** out_mem)
{
	qty_t count = ARENA_CAP / seg;
	if (count == 0) return 0;
	qty_t total = arena_size(seg, count);
	void* mem = malloc((size_t)total);
	if (mem == 0) return 0;
	struct arena* arena = arena_init(mem, total, seg);
	if (arena == 0) { free(mem); return 0; }
	*out_mem = mem;
	return arena;
}

static void bench_bump(qty_t seg, qty_t obj)
{
	void* mem = 0;
	struct arena* arena = make_arena(seg, &mem);
	if (arena == 0)
	{
		printf("bump,%llu,%llu,FAIL\n",
			(unsigned long long)seg, (unsigned long long)obj);
		return;
	}

	qty_t n = 0;
	double t0 = now_ns();
	while (arena_new(arena, obj)) n++;
	double t1 = now_ns();

	qty_t cap = arena_cap(arena);
	qty_t remain = arena_remain(arena, 1);
	qty_t payload = n * align8(obj);
	qty_t segments = arena_curt(arena) / seg;
	double ns_per = n ? (t1 - t0) / (double)n : 0.0;
	double overhead = cap ? 100.0 * (double)(cap - payload) / (double)cap : 0.0;

	printf("bump,%llu,%llu,%llu,%.2f,%llu,%llu,%.2f,%llu,%llu\n",
		(unsigned long long)seg,
		(unsigned long long)obj,
		(unsigned long long)n,
		ns_per,
		(unsigned long long)payload,
		(unsigned long long)cap,
		overhead,
		(unsigned long long)segments,
		(unsigned long long)remain);

	free(mem);
}

static void bench_churn(qty_t seg, qty_t obj, qty_t free_every)
{
	void* mem = 0;
	struct arena* arena = make_arena(seg, &mem);
	if (arena == 0)
	{
		printf("churn,%llu,%llu,FAIL\n",
			(unsigned long long)seg, (unsigned long long)obj);
		return;
	}

	qty_t max = ARENA_CAP / obj + 16;
	void** ptrs = (void**)malloc((size_t)max * sizeof(void*));
	if (ptrs == 0)
	{
		free(mem);
		printf("churn,%llu,%llu,NO_MEM\n",
			(unsigned long long)seg, (unsigned long long)obj);
		return;
	}

	qty_t n = 0;
	while (n < max)
	{
		void* p = arena_new(arena, obj);
		if (p == 0) break;
		ptrs[n++] = p;
	}

	qty_t live_before = arena_live(arena);
	qty_t remain_before = arena_remain(arena, 1);

	qty_t freed = 0;
	for (qty_t i = 0; i < n; i += free_every)
	{
		arena_del(arena, ptrs[i]);
		freed++;
	}

	qty_t live_after = arena_live(arena);
	qty_t remain_after = arena_remain(arena, 1);

	qty_t reused = 0;
	for (qty_t i = 0; i < freed; i++)
	{
		if (arena_new(arena, obj)) reused++;
	}

	printf("churn,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
		(unsigned long long)seg,
		(unsigned long long)obj,
		(unsigned long long)n,
		(unsigned long long)freed,
		(unsigned long long)reused,
		(unsigned long long)(freed - reused),
		(unsigned long long)live_before,
		(unsigned long long)live_after,
		(unsigned long long)(remain_before - remain_after));

	free(ptrs);
	free(mem);
}

int main(void)
{
	printf("arena benchmark, cap=%llu bytes\n",
		(unsigned long long)ARENA_CAP);
	printf("bump: seg,obj,allocs,ns/alloc,payload,cap,overhead%%,segments,tail\n");

	/* 优势：小对象 + 大段 */
	bench_bump(4096, 16);
	bench_bump(4096, 64);
	bench_bump(65536, 16);
	bench_bump(262144, 16);

	/* 中间：中等对象 */
	bench_bump(4096, 1024);
	bench_bump(65536, 1024);

	/* 劣势：对象接近段大小，段尾浪费 */
	bench_bump(4096, 3000);
	bench_bump(65536, 60000);

	printf("churn: seg,obj,allocs,freed,reused,fail,live_before,live_after,remain_delta\n");
	/* 劣势：单独释放，arena 不能复用空洞 */
	bench_churn(4096, 64, 2);
	bench_churn(65536, 64, 2);
	bench_churn(65536, 1024, 2);

	return 0;
}