/*
 * realm 四线程加锁/TLS 分配/释放基准
 *
 * 组合:
 *   realm 单线程无锁
 *   realm 单线程加锁
 *   realm 四线程共享 realm + 全局锁
 *   realm 四线程共享 realm + 全局锁 + 变化大小
 *   realm 四线程 TLS(每线程一个 realm) 无锁
 *   realm 四线程 TLS + 每线程锁
 *   realm 四线程 TLS + 全局锁
 *   malloc/free 单线程无锁
 *   malloc/free 四线程无用户锁
 *   malloc/free 四线程共享锁
 *
 * 每对操作 = 一次 alloc + 一次 free; ns_per_pair / Mpair/s 都按此口径.
 * lock_mode: 0=无锁, 1=全局锁, 2=每线程锁.
 *
 * 构建 (Windows/MSVC, /O2):
 *   cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> realm_bench.c ^
 *      <repo>\core\struct\realm.c <repo>\core\system\*.c ^
 *      /Fe:realm_bench.exe /link advapi32.lib user32.lib
 *
 * 构建 (Linux/gcc):
 *   gcc -std=c11 -O2 -I <repo> realm_bench.c <repo>/core/struct/realm.c \
 *       <repo>/core/system/*.c -pthread -ldl -lm -lcap -o realm_bench
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif
#include "core/struct/realm.h"
#include "core/system/thread.h"

#define ELEM 64
#define CAP_COUNT 4096
#define TOTAL_PAIRS 4000000u
#define MAX_THREADS 8

struct realm_env
{
	void* mem;
	struct realm* realm;
	struct realm_stat stat;
	qty_t initial_free;
	/* 防止相邻 TLS realm 的 stat 共享 cache line. */
	char pad[64];
};

struct padded_lock
{
	system_mutex_t lock;
	char pad[64];
};

struct worker_arg
{
	int id;
	qty_t iters;
	qty_t failures;
	struct realm_env* env;
	system_mutex_t* lock;
};

static system_mutex_t g_lock;
static struct padded_lock g_tls_locks[MAX_THREADS];
static system_mutex_t g_start_lock;
static system_cond_t g_start_cond;
static int g_start;
static int g_use_malloc;
static int g_vary;

static double now_ns(void)
{
#if defined(_WIN32)
	LARGE_INTEGER f, c;
	QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&c);
	return (double)c.QuadPart * 1e9 / (double)f.QuadPart;
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
#endif
}

static qty_t pick_size(int id, qty_t i)
{
	if (!g_vary) return ELEM;
	return (qty_t)(64u + ((i + (qty_t)id * 37u) % 193u));
}

static int env_init(struct realm_env* env)
{
	qty_t cap = realm_size(ELEM, CAP_COUNT);
	env->mem = malloc((size_t)cap);
	env->realm = 0;
	env->initial_free = 0;
	if (!env->mem) return 0;
	memset(&env->stat, 0, sizeof(env->stat));
	env->realm = realm_init(env->mem, cap, ELEM, &env->stat);
	if (!env->realm)
	{
		free(env->mem);
		env->mem = 0;
		return 0;
	}
	env->initial_free = env->stat.free;
	return 1;
}

static int env_ok(struct realm_env* env)
{
	return env->realm &&
		env->stat.live == 0 &&
		env->stat.used == 0 &&
		env->stat.node == 1 &&
		env->stat.free == env->initial_free &&
		realm_remain(env->realm) == env->initial_free;
}

static void env_del(struct realm_env* env)
{
	if (env->mem) free(env->mem);
	env->mem = 0;
	env->realm = 0;
}

static system_thread_main_ret PLATFORM_CALL worker(void* arg)
{
	struct worker_arg* wa = (struct worker_arg*)arg;
	qty_t i;

	system_mutex_lock(&g_start_lock);
	while (!g_start) system_cond_wait(&g_start_cond, &g_start_lock);
	system_mutex_unlock(&g_start_lock);

	for (i = 0; i < wa->iters; i++)
	{
		qty_t size = pick_size(wa->id, i);
		void* p;
		if (wa->lock) system_mutex_lock(wa->lock);
		p = g_use_malloc ? malloc((size_t)size) : realm_new(wa->env->realm, size);
		if (wa->lock) system_mutex_unlock(wa->lock);
		if (!p)
		{
			wa->failures++;
			continue;
		}
		if (wa->lock) system_mutex_lock(wa->lock);
		if (g_use_malloc) free(p);
		else realm_del(wa->env->realm, p);
		if (wa->lock) system_mutex_unlock(wa->lock);
	}
	return 0;
}

static int run_bench(const char* name, int threads, int lock_mode,
	int realm_mode, int use_malloc, int vary, qty_t total)
{
	struct realm_env envs[MAX_THREADS];
	struct worker_arg args[MAX_THREADS];
	system_thread_t th[MAX_THREADS];
	qty_t per;
	qty_t failures = 0;
	int i;
	int env_count = 0;
	int final_ok = 1;
	const char* final_text = "NA";
	const char* mode_text;

	if (threads < 1 || threads > MAX_THREADS || total == 0 || total % (qty_t)threads)
	{
		printf("%s,BAD_ARGS\n", name);
		return 0;
	}
	if (lock_mode < 0 || lock_mode > 2) { printf("%s,BAD_LOCK\n", name); return 0; }
	if (!use_malloc && realm_mode == 0 && threads > 1 && lock_mode != 1)
	{
		printf("%s,UNSAFE_SHARED\n", name);
		return 0;
	}
	if (!use_malloc && realm_mode == 0 && lock_mode == 2)
	{
		printf("%s,BAD_SHARED_PRIVATE_LOCK\n", name);
		return 0;
	}

	per = total / (qty_t)threads;
	g_use_malloc = use_malloc;
	g_vary = vary;
	g_start = 0;

	if (!system_mutex_init(&g_start_lock) || !system_cond_init(&g_start_cond))
	{
		printf("%s,INIT_FAIL\n", name);
		return 0;
	}
	if (lock_mode == 1)
	{
		if (!system_mutex_init(&g_lock)) { printf("%s,LOCK_INIT_FAIL\n", name); return 0; }
	}
	else if (lock_mode == 2)
	{
		for (i = 0; i < threads; i++)
			if (!system_mutex_init(&g_tls_locks[i].lock)) { printf("%s,%d,LOCK_INIT_FAIL\n", name, i); return 0; }
	}

	memset(envs, 0, sizeof(envs));
	if (!use_malloc)
	{
		env_count = (realm_mode == 0) ? 1 : threads;
		for (i = 0; i < env_count; i++)
		{
			if (!env_init(&envs[i]))
			{
				printf("%s,REALM_INIT_FAIL\n", name);
				return 0;
			}
		}
	}

	for (i = 0; i < threads; i++)
	{
		args[i].id = i;
		args[i].iters = per;
		args[i].failures = 0;
		args[i].env = use_malloc ? 0 : &envs[(realm_mode == 0) ? 0 : i];
		args[i].lock = (lock_mode == 1) ? &g_lock :
			(lock_mode == 2) ? &g_tls_locks[i].lock : 0;
		th[i] = system_thread_new(worker, &args[i]);
		if (!th[i])
		{
			printf("%s,THREAD_FAIL\n", name);
			return 0;
		}
	}

	{
		double t0 = now_ns();
		double t1;
		system_mutex_lock(&g_start_lock);
		g_start = 1;
		system_cond_wake_all(&g_start_cond);
		system_mutex_unlock(&g_start_lock);

		for (i = 0; i < threads; i++)
		{
			system_thread_join(th[i], 0);
			failures += args[i].failures;
		}
		t1 = now_ns();

		if (!use_malloc)
		{
			for (i = 0; i < env_count; i++)
				if (!env_ok(&envs[i])) final_ok = 0;
			final_text = final_ok ? "PASS" : "FAIL";
		}
		if (failures) final_text = "FAIL";

		mode_text = use_malloc ? "malloc" : (realm_mode == 0 ? "realm_shared" : "realm_tls");
		printf("%s,threads=%d,locked=%d,mode=%s,vary=%d,total=%llu,"
			"ns_per_pair=%.2f,Mpair_per_sec=%.2f,fail=%llu,final=%s\n",
			name, threads, lock_mode, mode_text, vary,
			(unsigned long long)total,
			(t1 - t0) / (double)total,
			(double)total * 1000.0 / (t1 - t0),
			(unsigned long long)failures, final_text);
	}

	if (!use_malloc)
		for (i = 0; i < env_count; i++) env_del(&envs[i]);
	if (lock_mode == 1) system_mutex_del(&g_lock);
	else if (lock_mode == 2)
		for (i = 0; i < threads; i++) system_mutex_del(&g_tls_locks[i].lock);
	system_cond_del(&g_start_cond);
	system_mutex_del(&g_start_lock);
	return final_ok && failures == 0;
}

int main(void)
{
	int ok = 1;
	ok &= run_bench("realm_1t_nolock", 1, 0, 0, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("realm_1t_lock", 1, 1, 0, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("realm_4t_lock", 4, 1, 0, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("realm_4t_lock_vary", 4, 1, 0, 0, 1, TOTAL_PAIRS);
	ok &= run_bench("realm_tls_4t_nolock", 4, 0, 1, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("realm_tls_4t_lock", 4, 2, 1, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("realm_tls_4t_glock", 4, 1, 1, 0, 0, TOTAL_PAIRS);
	ok &= run_bench("malloc_1t_nolock", 1, 0, 0, 1, 0, TOTAL_PAIRS);
	ok &= run_bench("malloc_4t_nolock", 4, 0, 0, 1, 0, TOTAL_PAIRS);
	ok &= run_bench("malloc_4t_lock", 4, 1, 0, 1, 0, TOTAL_PAIRS);
	return ok ? 0 : 1;
}
