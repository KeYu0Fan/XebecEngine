/*
 * diag relay 压力测试
 *
 * 4 个线程并发 aout/flush, 2 个 sink 回调并发接收.
 * 验证:
 *   - 并发 aout/flush 不崩溃/不死锁
 *   - sink 收到的数据长度和数据完整性
 *   - clean/flush 后没有遗留回调错误
 *
 * 构建:
 *   cl /nologo /W4 /utf-8 /std:c11 /I D:\Xebec
 *      relay_stress.c core\diag\relay.c core\mory\mory.c core\mem.c
 *      core\struct\buffer.c core\system\*.c /Fe:relay_stress.exe
 */
#include <stdio.h>
#include <string.h>
#include "core/errorcode.h"
#include "core/diag/relay.h"
#include "core/mory/mory.h"
#include "core/system/thread.h"

#define WORKERS 4
#define ITERS 30000
#define PAYLOAD 32

struct sink_ctx
{
	system_mutex_t lock;
	qty_t count;
	qty_t bad;
};

struct worker_arg
{
	int id;
};

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void sink_cb(void* user, const char* data, qty_t len)
{
	struct sink_ctx* ctx = (struct sink_ctx*)user;
	system_mutex_lock(&ctx->lock);
	ctx->count++;
	if (len != PAYLOAD || data[0] != data[PAYLOAD - 1])
		ctx->bad++;
	system_mutex_unlock(&ctx->lock);
}

static system_thread_main_ret PLATFORM_CALL producer(void* arg)
{
	struct worker_arg* worker = (struct worker_arg*)arg;
	char data[PAYLOAD];
	qty_t i;

	memset(data, (char)(0x40 + worker->id), sizeof(data));
	for (i = 0; i < ITERS; i++)
	{
		diag_relay_aout((qty_t)worker->id, (qty_t)worker->id, data, PAYLOAD);
		if ((i & 1023u) == 0)
			diag_relay_flush();
	}
	return 0;
}

int main(void)
{
	struct sink_ctx sinks[2];
	system_thread_t threads[WORKERS];
	struct worker_arg args[WORKERS];
	int i;

	mory_init(0, 0, 0, 0);
	memset(sinks, 0, sizeof(sinks));
	CHECK(system_mutex_init(&sinks[0].lock));
	CHECK(system_mutex_init(&sinks[1].lock));

	CHECK(diag_relay_init(2, 8, 4u * 1024u * 1024u, 0) == ERROR_NULL);
	CHECK(diag_relay_add(0, sink_cb, &sinks[0]));
	CHECK(diag_relay_add(1, sink_cb, &sinks[1]));
	CHECK(diag_relay_batch(64));

	for (i = 0; i < WORKERS; i++)
	{
		args[i].id = i;
		threads[i] = system_thread_new(producer, &args[i]);
		CHECK(threads[i] != 0);
	}
	for (i = 0; i < WORKERS; i++)
	{
		if (threads[i]) CHECK(system_thread_join(threads[i], 0));
	}

	diag_relay_flush();
	CHECK(sinks[0].count > 0);
	CHECK(sinks[1].count > 0);
	CHECK(sinks[0].bad == 0);
	CHECK(sinks[1].bad == 0);

	diag_relay_clean();
	CHECK(system_mutex_del(&sinks[0].lock));
	CHECK(system_mutex_del(&sinks[1].lock));

	if (failures)
	{
		printf("diag stress: FAIL (%d)\n", failures);
		return 1;
	}
	printf("diag stress: PASS count=%llu/%llu\n",
		(unsigned long long)sinks[0].count,
		(unsigned long long)sinks[1].count);
	return 0;
}
