#include "relay.h"
#include "core/config.h"
#if COM_USE(CONFIG_DIAG_DIAG)


#include "core/errorcode.h"
#include "core/mem.h"
#include "core/mory/mory.h"
#include "core/struct/buffer.h"
#include "core/system/thread.h"
#include "core/system/time.h"


#define DIAG_RELAY_BATCH_MAX 256

/* 异步记录头: data 前依次放 channel/priority/size, 方便整条丢弃和读取 */
struct diag_relay_record
{
	qty_t channel;
	qty_t priority;
	qty_t size;
};
struct diag_relay_sink
{
	diag_relay_fn fn;
	void* user;
	qty_t priority;
};
struct diag_relay_item
{
	qty_t channel;
	qty_t priority;
	qty_t size;
	qty_t offset;
};
struct diag_relay
{
	bool_t init;
	qty_t sink_count;
	qty_t channel_count;
	qty_t buffer_size;
	qty_t time_ms;
	qty_t batch;
	qty_t priority;

	struct diag_relay_sink* sink;
	char* channel;
	char* channels;
	char* stage;
	struct diag_relay_item* item;

	struct buffer ring;
	char* ring_mem;

	system_mutex_t mutex;
	struct system_timer_t* timer;
};

PORT_HIDE static struct diag_relay RELAY = { 0 };

PORT_HIDE static bool_t diag_relay_pass(qty_t dst, qty_t channel, qty_t priority)
{
	struct diag_relay_sink* sink = &RELAY.sink[dst];
	if (RELAY.channel[channel] == 0) return 0;
	if (RELAY.channels[dst * RELAY.channel_count + channel] == 0) return 0;
	if (priority != 0)
	{
		if (priority > RELAY.priority) return 0;
		if (priority > sink->priority) return 0;
	}
	return 1;
}
/* 同步派发: 直接遍历 sink; sink 自己保证写入安全 */
PORT_HIDE static void diag_relay_out_impl(qty_t channel, qty_t priority, const char* data, qty_t len, bool_t force)
{
	qty_t i = 0;
	if (RELAY.init == 0 || data == 0 || len == 0) return;
	if (force == 0 && channel >= RELAY.channel_count) return;
	for (i = 0; i < RELAY.sink_count; i++)
	{
		if (RELAY.sink[i].fn == 0) continue;
		if (force == 0 && diag_relay_pass(i, channel, priority) == 0) continue;
		RELAY.sink[i].fn(RELAY.sink[i].user, data, len);
	}
}
/* 异步入队: 空间不够时丢整条; 记录头 + data 用 buffer 环形写入 */
PORT_HIDE static void diag_relay_aout_impl(qty_t channel, qty_t priority, const char* data, qty_t len)
{
	struct diag_relay_record rec;
	qty_t need = 0;
	if (RELAY.init == 0 || data == 0 || len == 0) return;
	if (channel >= RELAY.channel_count) return;
	need = sizeof(struct diag_relay_record) + len;
	if (need > RELAY.buffer_size) return;
	rec.channel = channel;
	rec.priority = priority;
	rec.size = len;
	system_mutex_lock(&RELAY.mutex);
	if (buffer_wsize(&RELAY.ring) < need)
	{
		system_mutex_unlock(&RELAY.mutex);
		return;
	}
	if (!buffer_write(&RELAY.ring, (const char*)&rec, sizeof(rec)))
	{
		system_mutex_unlock(&RELAY.mutex);
		return;
	}
	if (!buffer_write(&RELAY.ring, data, len))
	{
		system_mutex_unlock(&RELAY.mutex);
		return;
	}
	system_mutex_unlock(&RELAY.mutex);
}
/* 异步出队: 持锁从 buffer 读记录, 拷到预分配 stage, 再逐个 sink 调用 */
PORT_HIDE static void diag_relay_flush_impl(void)
{
	if (RELAY.init == 0) return;
	system_mutex_lock(&RELAY.mutex);
	for (;;)
	{
		qty_t count = 0;
		qty_t offset = 0;
		qty_t i = 0;
		if (buffer_rsize(&RELAY.ring) == 0) break;
		while (count < RELAY.batch && buffer_rsize(&RELAY.ring) >= sizeof(struct diag_relay_record))
		{
			struct diag_relay_record rec;
			if (buffer_read(&RELAY.ring, (char*)&rec, sizeof(rec)) != sizeof(rec)) break;
			if (rec.size == 0 || rec.size > RELAY.buffer_size) break;
			if (buffer_rsize(&RELAY.ring) < rec.size) break;
			if (offset + rec.size > RELAY.buffer_size) break;
			if (buffer_read(&RELAY.ring, RELAY.stage + offset, rec.size) != rec.size) break;
			RELAY.item[count].channel = rec.channel;
			RELAY.item[count].priority = rec.priority;
			RELAY.item[count].size = rec.size;
			RELAY.item[count].offset = offset;
			offset += rec.size;
			count++;
		}
		if (count == 0)
		{
			buffer_clear(&RELAY.ring);
			break;
		}
		for (i = 0; i < count; i++)
		{
			qty_t dst = 0;
			for (dst = 0; dst < RELAY.sink_count; dst++)
			{
				if (RELAY.sink[dst].fn == 0) continue;
				if (RELAY.item[i].channel >= RELAY.channel_count) continue;
				if (diag_relay_pass(dst, RELAY.item[i].channel, RELAY.item[i].priority) == 0) continue;
				RELAY.sink[dst].fn(RELAY.sink[dst].user, RELAY.stage + RELAY.item[i].offset, RELAY.item[i].size);
			}
		}
	}
	system_mutex_unlock(&RELAY.mutex);
}
PORT_HIDE static void PLATFORM_CALL diag_relay_timer(void* arg)
{
	(void)arg;
	diag_relay_flush();
}
PORT_HIDE static void diag_relay_free(void)
{
	mory_del(RELAY.sink);
	mory_del(RELAY.channel);
	mory_del(RELAY.channels);
	mory_del(RELAY.stage);
	mory_del(RELAY.item);
	mory_del(RELAY.ring_mem);
	RELAY.sink = 0;
	RELAY.channel = 0;
	RELAY.channels = 0;
	RELAY.stage = 0;
	RELAY.item = 0;
	RELAY.ring_mem = 0;
}

/* 初始化转发 sink目的地数量 channel频道数量 buffer缓冲区字节数 time_ms异步输出触发时间 */
PORT_API err_t diag_relay_init(qty_t sink, qty_t channel, qty_t buffer, qty_t time_ms)
{
	qty_t i = 0;
	qty_t max = ~(qty_t)0;
	if (RELAY.init) return ERROR_UNFULFILL;
	if (sink == 0 || channel == 0 || buffer < sizeof(struct diag_relay_record) + sizeof(qty_t))
		return ERROR_PARAMETER;
	if (sink > max / sizeof(struct diag_relay_sink)) return ERROR_PARAMETER;
	if (sink > max / channel) return ERROR_PARAMETER;
	RELAY.sink_count = sink;
	RELAY.channel_count = channel;
	RELAY.buffer_size = buffer;
	RELAY.time_ms = time_ms;
	RELAY.batch = 32;
	RELAY.priority = max;
	RELAY.timer = 0;
	RELAY.sink = (struct diag_relay_sink*)mory_new(sizeof(struct diag_relay_sink) * sink);
	RELAY.channel = (char*)mory_new(channel);
	RELAY.channels = (char*)mory_new(sink * channel);
	RELAY.stage = (char*)mory_new(buffer);
	RELAY.item = (struct diag_relay_item*)mory_new(sizeof(struct diag_relay_item) * DIAG_RELAY_BATCH_MAX);
	RELAY.ring_mem = (char*)mory_new(buffer);
	if (RELAY.sink == 0 || RELAY.channel == 0 || RELAY.channels == 0 ||
		RELAY.stage == 0 || RELAY.item == 0 || RELAY.ring_mem == 0)
	{
		diag_relay_free();
		return ERROR_MEMORY_LACK;
	}
	buffer_init(&RELAY.ring, 0);
	if (!buffer_ext(&RELAY.ring, 0, RELAY.ring_mem, buffer))
	{
		diag_relay_free();
		return ERROR_UNFULFILL;
	}
	mem_set(RELAY.channel, 1, channel);
	mem_set(RELAY.channels, 1, sink * channel);
	for (i = 0; i < sink; i++)
	{
		RELAY.sink[i].fn = 0;
		RELAY.sink[i].user = 0;
		RELAY.sink[i].priority = max;
	}
	if (system_mutex_init(&RELAY.mutex) == 0)
	{
		diag_relay_free();
		return ERROR_UNFULFILL;
	}
	RELAY.init = 1;
	if (time_ms)
	{
		RELAY.timer = system_timer_new(time_ms, 0, 0, diag_relay_timer, 0);
		if (RELAY.timer == 0 || system_timer_run(RELAY.timer) == 0)
		{
			if (RELAY.timer)
			{
				system_timer_del(RELAY.timer);
				RELAY.timer = 0;
			}
			RELAY.init = 0;
			system_mutex_del(&RELAY.mutex);
			diag_relay_free();
			return ERROR_UNFULFILL;
		}
	}
	return ERROR_NULL;
}
/* 清理转发 清理前会立即触发最后一次输出 */
PORT_API void diag_relay_clean(void)
{
	if (RELAY.init == 0) return;
	if (RELAY.timer)
	{
		system_timer_del(RELAY.timer);
		RELAY.timer = 0;
	}
	diag_relay_flush();
	RELAY.init = 0;
	system_mutex_del(&RELAY.mutex);
	diag_relay_free();
}

/* 设置全局频道过滤 设置某个频道是否转发 默认全开启 */
PORT_API bool_t diag_relay_channel(qty_t channel, qty_t dir)
{
	if (RELAY.init == 0 || channel >= RELAY.channel_count) return 0;
	RELAY.channel[channel] = dir ? 1 : 0;
	return 1;
}
/* 设置全局优先级过滤 { 0,(qty_t)-1 } 数值越小优先级越高 默认无过滤(qty_t)-1 0是特殊无法被优先级过滤 */
PORT_API bool_t diag_relay_priority(qty_t priority)
{
	if (RELAY.init == 0) return 0;
	RELAY.priority = priority;
	return 1;
}
/* 设置一次异步输出条目数量 最多256条 默认32 不能为0 */
PORT_API bool_t diag_relay_batch(qty_t batch)
{
	if (RELAY.init == 0 || batch == 0 || batch > DIAG_RELAY_BATCH_MAX) return 0;
	RELAY.batch = batch;
	return 1;
}

/* 添加一个转发目的地 */
PORT_API bool_t diag_relay_add(qty_t dst, diag_relay_fn fn, void* user)
{
	if (RELAY.init == 0 || dst >= RELAY.sink_count || fn == 0) return 0;
	system_mutex_lock(&RELAY.mutex);
	RELAY.sink[dst].fn = fn;
	RELAY.sink[dst].user = user;
	RELAY.sink[dst].priority = ~(qty_t)0;
	mem_set(RELAY.channels + dst * RELAY.channel_count, 1, RELAY.channel_count);
	system_mutex_unlock(&RELAY.mutex);
	return 1;
}
/* 删除一个转发目的地 */
PORT_API bool_t diag_relay_sub(qty_t dst)
{
	if (RELAY.init == 0 || dst >= RELAY.sink_count) return 0;
	system_mutex_lock(&RELAY.mutex);
	RELAY.sink[dst].fn = 0;
	RELAY.sink[dst].user = 0;
	RELAY.sink[dst].priority = ~(qty_t)0;
	mem_set(RELAY.channels + dst * RELAY.channel_count, 1, RELAY.channel_count);
	system_mutex_unlock(&RELAY.mutex);
	return 1;
}
/* 设置目的地的私人频道过滤 默认全开启 */
PORT_API bool_t diag_relay_set_channel(qty_t dst, qty_t channel, qty_t dir)
{
	if (RELAY.init == 0 || dst >= RELAY.sink_count || channel >= RELAY.channel_count) return 0;
	RELAY.channels[dst * RELAY.channel_count + channel] = dir ? 1 : 0;
	return 1;
}
/* 设置目的地的私人优先级过滤 默认(qty_t)-1 */
PORT_API bool_t diag_relay_set_priority(qty_t dst, qty_t priority)
{
	if (RELAY.init == 0 || dst >= RELAY.sink_count) return 0;
	RELAY.sink[dst].priority = priority;
	return 1;
}
/* 获取目的地的信息 */
PORT_API bool_t diag_relay_get(qty_t dst, diag_relay_fn* fn, void** user)
{
	if (RELAY.init == 0 || dst >= RELAY.sink_count || RELAY.sink[dst].fn == 0) return 0;
	if (fn) *fn = RELAY.sink[dst].fn;
	if (user) *user = RELAY.sink[dst].user;
	return 1;
}

/* 同步输出 */
PORT_API void diag_relay_out(qty_t channel, qty_t priority, const char* data, qty_t len)
{
	diag_relay_out_impl(channel, priority, data, len, 0);
}
/* 异步输出 */
PORT_API void diag_relay_aout(qty_t channel, qty_t priority, const char* data, qty_t len)
{
	diag_relay_aout_impl(channel, priority, data, len);
}
/* 强制输出 无视过滤 推送所有目的地 */
PORT_API void diag_relay_fout(const char* data, qty_t len)
{
	diag_relay_out_impl(0, 0, data, len, 1);
}
/* 使异步输出立即触发一次 */
PORT_API void diag_relay_flush(void)
{
	diag_relay_flush_impl();
}


#else


PORT_API err_t diag_relay_init(qty_t sink, qty_t channel, qty_t buffer, qty_t time_ms) { ; }
PORT_API void diag_relay_clean(void) { ; }
PORT_API bool_t diag_relay_channel(qty_t channel, qty_t dir) { ; }
PORT_API bool_t diag_relay_priority(qty_t priority) { ; }
PORT_API bool_t diag_relay_batch(qty_t batch) { ; }
PORT_API bool_t diag_relay_add(qty_t dst, diag_relay_fn fn, void* user) { ; }
PORT_API bool_t diag_relay_sub(qty_t dst) { ; }
PORT_API bool_t diag_relay_set_channel(qty_t dst, qty_t channel, qty_t dir) { ; }
PORT_API bool_t diag_relay_set_priority(qty_t dst, qty_t priority) { ; }
PORT_API bool_t diag_relay_get(qty_t dst, diag_relay_fn* fn, void** user) { ; }
PORT_API void diag_relay_out(qty_t channel, qty_t priority, const char* data, qty_t len) { ; }
PORT_API void diag_relay_aout(qty_t channel, qty_t priority, const char* data, qty_t len) { ; }
PORT_API void diag_relay_fout(const char* data, qty_t len) { ; }
PORT_API void diag_relay_flush(void) { ; }


#endif
