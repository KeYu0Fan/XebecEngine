#include <stdio.h>
#include <string.h>
#include "core/errorcode.h"
#include "core/diag/relay.h"
#include "core/mory/mory.h"
#include "core/system/time.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

struct sink_ctx
{
	int count;
	int last_len;
	char last[64];
};

static void sink_cb(void* user, const char* data, qty_t len)
{
	struct sink_ctx* ctx = (struct sink_ctx*)user;
	ctx->count++;
	ctx->last_len = (int)len;
	if (len >= sizeof(ctx->last)) len = sizeof(ctx->last) - 1;
	memcpy(ctx->last, data, (size_t)len);
	ctx->last[len] = '\0';
}

static void reset_ctx(struct sink_ctx* ctx)
{
	memset(ctx, 0, sizeof(*ctx));
}

int main(void)
{
	struct sink_ctx a;
	struct sink_ctx b;
	diag_relay_fn fn = 0;
	void* user = 0;
	mory_init(0, 0, 0, 0);

	/* 参数错误 */
	CHECK(diag_relay_init(0, 4, 1024, 0) == ERROR_PARAMETER);
	CHECK(diag_relay_init(2, 0, 1024, 0) == ERROR_PARAMETER);
	CHECK(diag_relay_init(2, 4, 16, 0) == ERROR_PARAMETER);
	CHECK(diag_relay_init(2, 4, 1024, 0) == ERROR_NULL);
	CHECK(diag_relay_init(2, 4, 1024, 0) == ERROR_UNFULFILL);

	reset_ctx(&a);
	reset_ctx(&b);
	CHECK(diag_relay_add(0, sink_cb, &a));
	CHECK(diag_relay_add(1, sink_cb, &b));
	CHECK(diag_relay_get(0, &fn, &user));
	CHECK(fn == sink_cb && user == &a);
	CHECK(!diag_relay_add(2, sink_cb, &a));
	CHECK(!diag_relay_add(0, 0, &a));
	CHECK(!diag_relay_get(2, &fn, &user));
	CHECK(!diag_relay_channel(4, 1));
	CHECK(!diag_relay_set_channel(2, 0, 1));
	CHECK(!diag_relay_set_channel(0, 4, 1));
	CHECK(!diag_relay_set_priority(2, 1));
	CHECK(!diag_relay_batch(0));
	CHECK(!diag_relay_batch(257));
	CHECK(diag_relay_batch(256));
	CHECK(diag_relay_batch(32));

	/* 同步基本输出 */
	diag_relay_out(0, 1, "a", 1);
	CHECK(a.count == 1 && b.count == 1);
	CHECK(strcmp(a.last, "a") == 0 && strcmp(b.last, "a") == 0);

	/* 全局 channel */
	CHECK(diag_relay_channel(0, 0));
	diag_relay_out(0, 1, "x", 1);
	CHECK(a.count == 1 && b.count == 1);
	diag_relay_out(1, 1, "y", 1);
	CHECK(a.count == 2 && b.count == 2);
	CHECK(diag_relay_channel(0, 1));

	/* 私人 channel */
	CHECK(diag_relay_set_channel(1, 1, 0));
	diag_relay_out(1, 1, "z", 1);
	CHECK(a.count == 3 && b.count == 2);
	CHECK(diag_relay_set_channel(1, 1, 1));

	/* 全局 priority: 0 只绕过优先级 */
	CHECK(diag_relay_priority(10));
	diag_relay_out(1, 11, "p11", 3);
	CHECK(a.count == 3 && b.count == 2);
	diag_relay_out(1, 10, "p10", 3);
	CHECK(a.count == 4 && b.count == 3);
	diag_relay_out(1, 0, "p0", 2);
	CHECK(a.count == 5 && b.count == 4);
	CHECK(diag_relay_priority((qty_t)-1));

	/* 私人 priority */
	CHECK(diag_relay_set_priority(1, 5));
	diag_relay_out(1, 6, "q6", 2);
	CHECK(a.count == 6 && b.count == 4);
	CHECK(diag_relay_set_priority(1, (qty_t)-1));

	/* fout 绕过所有过滤 */
	CHECK(diag_relay_channel(1, 0));
	CHECK(diag_relay_set_channel(0, 1, 0));
	CHECK(diag_relay_set_channel(1, 1, 0));
	CHECK(diag_relay_priority(0));
	diag_relay_fout("f", 1);
	CHECK(a.count == 7 && b.count == 5);
	CHECK(diag_relay_channel(1, 1));
	CHECK(diag_relay_set_channel(0, 1, 1));
	CHECK(diag_relay_set_channel(1, 1, 1));
	CHECK(diag_relay_priority((qty_t)-1));

	/* sub/get/add */
	CHECK(diag_relay_sub(1));
	CHECK(!diag_relay_get(1, &fn, &user));
	diag_relay_out(1, 1, "n", 1);
	CHECK(a.count == 8 && b.count == 5);
	CHECK(diag_relay_add(1, sink_cb, &b));
	diag_relay_out(1, 1, "r", 1);
	CHECK(a.count == 9 && b.count == 6);

	diag_relay_clean();

	/* 异步 + flush */
	CHECK(diag_relay_init(2, 4, 1024, 0) == ERROR_NULL);
	reset_ctx(&a);
	reset_ctx(&b);
	CHECK(diag_relay_add(0, sink_cb, &a));
	CHECK(diag_relay_add(1, sink_cb, &b));

	reset_ctx(&a);
	reset_ctx(&b);
	diag_relay_aout(1, 1, "b1", 2);
	CHECK(a.count == 0 && b.count == 0);
	diag_relay_flush();
	CHECK(a.count == 1 && b.count == 1);
	CHECK(strcmp(a.last, "b1") == 0 && strcmp(b.last, "b1") == 0);

	/* aout 只入队, channel 过滤在 flush 时生效 */
	reset_ctx(&a);
	reset_ctx(&b);
	CHECK(diag_relay_channel(1, 0));
	diag_relay_aout(1, 1, "f1", 2);
	CHECK(diag_relay_channel(1, 1));
	diag_relay_flush();
	CHECK(a.count == 1 && b.count == 1);
	diag_relay_aout(1, 1, "f2", 2);
	CHECK(diag_relay_channel(1, 0));
	diag_relay_flush();
	CHECK(a.count == 1 && b.count == 1);
	CHECK(diag_relay_channel(1, 1));

	/* batch=1 时 flush 仍按快照逐条走完 */
	CHECK(diag_relay_batch(1));
	reset_ctx(&a);
	reset_ctx(&b);
	diag_relay_aout(1, 1, "1", 1);
	diag_relay_aout(1, 1, "2", 1);
	diag_relay_aout(1, 1, "3", 1);
	diag_relay_flush();
	CHECK(a.count == 3 && b.count == 3);
	CHECK(diag_relay_batch(32));

	/* clean 前最后输出 */
	reset_ctx(&a);
	reset_ctx(&b);
	diag_relay_aout(1, 1, "last", 4);
	diag_relay_clean();
	CHECK(a.count == 1 && b.count == 1);
	CHECK(strcmp(a.last, "last") == 0 && strcmp(b.last, "last") == 0);

	/* 小 buffer 满时整条丢弃 */
	CHECK(diag_relay_init(1, 1, 64, 0) == ERROR_NULL);
	reset_ctx(&a);
	CHECK(diag_relay_add(0, sink_cb, &a));
	{
		char payload[20];
		memset(payload, 'x', sizeof(payload));
		diag_relay_aout(0, 1, payload, sizeof(payload));
		diag_relay_aout(0, 1, payload, sizeof(payload));
	}
	diag_relay_flush();
	CHECK(a.count == 1);
	CHECK(a.last_len == 20);
	diag_relay_clean();

	/* system_timer 定时 flush */
	CHECK(diag_relay_init(1, 1, 1024, 20) == ERROR_NULL);
	reset_ctx(&a);
	CHECK(diag_relay_add(0, sink_cb, &a));
	diag_relay_aout(0, 1, "w", 1);
	system_sleep_ms(100);
	CHECK(a.count >= 1);
	diag_relay_clean();

	if (failures)
	{
		printf("relay tests: FAIL (%d)\n", failures);
		return 1;
	}
	printf("relay tests: PASS\n");
	return 0;
}
