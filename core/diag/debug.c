#include "debug.h"
#if COM_USE(CONFIG_DIAG_DIAG)


#include "core/format.h"
#include "core/diag/relay.h"
#include "core/system/thread.h"
#include "core/system/process.h"
#include "core/mory/mory.h"
#include "core/struct/string.h"

struct debug_msg
{
	qty_t len;
	char* data;
};
struct debug_stat
{
	bool_t init;
	qty_t channel;
	qty_t entry;
	qty_t len;
	qty_t curt;
	qty_t count;
	void* ptr;
	system_mutex_t* mutex;
	struct debug_msg* msg;
};

PORT_HIDE static struct debug_stat DEBUG = { 0 };

/* 初始化调试 获取额外传输信息和面包屑初始化信息 */
PORT_API bool_t diag_debug_init(qty_t channel, qty_t entry, qty_t len)
{
	qty_t total = 0;
	qty_t per = 0;
	qty_t max = ~(qty_t)0;
	qty_t i = 0;
	char* data = 0;
	if (DEBUG.init) return 0;
	if (entry == 0 || len == 0) return 0;
	if (len > max - (qty_t)sizeof(struct debug_msg)) return 0;
	per = (qty_t)sizeof(struct debug_msg) + len;
	if (entry > (max - (qty_t)sizeof(system_mutex_t)) / per) return 0;
	total = (qty_t)sizeof(system_mutex_t) + per * entry;
	DEBUG.ptr = mory_new(total);
	if (DEBUG.ptr == 0) return 0;
	DEBUG.mutex = (system_mutex_t*)DEBUG.ptr;
	DEBUG.msg = (struct debug_msg*)((char*)DEBUG.ptr + sizeof(system_mutex_t));
	data = (char*)DEBUG.msg + sizeof(struct debug_msg) * entry;
	for (i = 0; i < entry; i++)
	{
		DEBUG.msg[i].len = 0;
		DEBUG.msg[i].data = data + i * len;
	}
	if (system_mutex_init(DEBUG.mutex) == 0)
	{
		mory_del(DEBUG.ptr);
		DEBUG.ptr = 0;
		DEBUG.mutex = 0;
		DEBUG.msg = 0;
		return 0;
	}
	DEBUG.channel = channel;
	DEBUG.entry = entry;
	DEBUG.len = len;
	DEBUG.curt = 0;
	DEBUG.count = 0;
	DEBUG.init = 1;
	return 1;
}
/* 销毁调试 */
PORT_API void diag_debug_del(void)
{
	if (DEBUG.init == 0) return;
	system_mutex_lock(DEBUG.mutex);
	DEBUG.init = 0;
	system_mutex_unlock(DEBUG.mutex);
	system_mutex_del(DEBUG.mutex);
	mory_del(DEBUG.ptr);
	DEBUG.ptr = 0;
	DEBUG.mutex = 0;
	DEBUG.msg = 0;
	DEBUG.entry = 0;
	DEBUG.len = 0;
	DEBUG.curt = 0;
	DEBUG.count = 0;
}

/* 记录一条面包屑 遗弃最旧的信息 */
PORT_API void diag_debug_msg(qty_t seq, qty_t thread, const char* msg)
{
	qty_t idx = 0;
	qty_t len = 0;
	object_t value[3] = { 0 };
	COM_RETURN(DEBUG.init == 0 || msg == 0, );
	system_mutex_lock(DEBUG.mutex);
	idx = DEBUG.curt;
	value[0].u64 = (u64_t)seq;
	value[1].u64 = (u64_t)thread;
	value[2].string = (char*)msg;
	len = format_printf(DEBUG.msg[idx].data, DEBUG.len, "[seq:%llu thread:%llu msg:%s]\n", value, 3);
	if (len == (qty_t)-1) len = 0;
	else if (len >= DEBUG.len) len = DEBUG.len - 1;
	DEBUG.msg[idx].len = len;
	DEBUG.curt = (DEBUG.curt + 1) % DEBUG.entry;
	if (DEBUG.count < DEBUG.entry) DEBUG.count++;
	system_mutex_unlock(DEBUG.mutex);
}
/* 输出面包屑 */
PORT_API void diag_debug_dump(void)
{
	qty_t start = 0;
	qty_t i = 0;
	COM_RETURN(DEBUG.init == 0, );
	system_mutex_lock(DEBUG.mutex);
	start = (DEBUG.count < DEBUG.entry) ? 0 : DEBUG.curt;
	for (i = 0; i < DEBUG.count; i++)
	{
		qty_t idx = (start + i) % DEBUG.entry;
		if (DEBUG.msg[idx].len)
			diag_relay_out(DEBUG.channel, 0, DEBUG.msg[idx].data, DEBUG.msg[idx].len);
	}
	system_mutex_unlock(DEBUG.mutex);
}
/* 崩溃 立即触发 输出面包屑 强制推送 */
PORT_API void diag_debug_crash(const char* reason)
{
	qty_t start = 0;
	qty_t i = 0;
	COM_RETURN(DEBUG.init == 0 || reason == 0, );
	system_mutex_lock(DEBUG.mutex);
	diag_relay_fout(reason, str_len(reason, (qty_t)-1));
	start = (DEBUG.count < DEBUG.entry) ? 0 : DEBUG.curt;
	for (i = 0; i < DEBUG.count; i++)
	{
		qty_t idx = (start + i) % DEBUG.entry;
		if (DEBUG.msg[idx].len)
			diag_relay_fout(DEBUG.msg[idx].data, DEBUG.msg[idx].len);
	}
	system_process_kill_self();
	system_mutex_unlock(DEBUG.mutex);
}
/* 输出调试错误 同步 */
PORT_API void diag_debug_printf(const char* fmt, object_t* value, qty_t count)
{
	char src[COM_MEM_STACK];
	qty_t len = 0;
	COM_RETURN(DEBUG.init == 0 || fmt == 0, );
	if (value && count)
	{
		len = format_printf(src, COM_MEM_STACK, fmt, value, count);
		if (len == (qty_t)-1) return;
		if (len >= COM_MEM_STACK) len = COM_MEM_STACK - 1;
		diag_relay_out(DEBUG.channel, 0, src, len);
	}
	else
	{
		len = str_len(fmt, (qty_t)-1);
		diag_relay_out(DEBUG.channel, 0, fmt, len);
	}
}


#else


PORT_API bool_t diag_debug_init(qty_t channel, qty_t entry, qty_t len) { ; }
PORT_API void diag_debug_del(void) { ; }
PORT_API void diag_debug_msg(qty_t seq, qty_t thread, const char* msg) { ; }
PORT_API void diag_debug_dump(void) { ; }
PORT_API void diag_debug_crash(const char* reason) { ; }
PORT_API void diag_debug_printf(const char* fmt, object_t* value, qty_t count) { ; }


#endif
