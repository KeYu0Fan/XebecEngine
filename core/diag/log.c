#include "log.h"
#if COM_USE(CONFIG_DIAG_DIAG)


#include "core/format.h"
#include "core/struct/string.h"
#include "core/diag/relay.h"

PORT_HIDE static bool_t INIT = 0;
PORT_HIDE static bool_t ASYNC = 1;
PORT_HIDE static qty_t CHANNEL = 0;

/* 初始化日志 获取额外传递信息 */
PORT_API bool_t diag_log_init(qty_t channel)
{
	if (INIT) return 0;
	CHANNEL = channel;
	INIT = 1;
	return 1;
}
/* 销毁日志 */
PORT_API void diag_log_del(void)
{
	INIT = 0;
}

/* 设置日志是否异步输出 */
PORT_API bool_t diag_log_set_async(qty_t dir)
{
	ASYNC = dir ? 1 : 0;
	return 1;
}

/* 输出日志 格式化 默认异步入队 */
PORT_API void diag_log_printf(qty_t priority, const char* fmt, object_t* value, qty_t count)
{
	COM_RETURN(INIT == 0 || fmt == 0, );
	if (value && count)
	{
		char src[COM_MEM_STACK];
		qty_t len = format_printf(src, COM_MEM_STACK, fmt, value, count);
		if (len == (qty_t)-1) return;
		if (len >= COM_MEM_STACK) len = COM_MEM_STACK - 1;
		if (ASYNC)
			diag_relay_aout(CHANNEL, priority, src, len);
		else
			diag_relay_out(CHANNEL, priority, src, len);
	}
	else
	{
		qty_t len = str_len(fmt, (qty_t)-1);
		if (ASYNC)
			diag_relay_aout(CHANNEL, priority, fmt, len);
		else
			diag_relay_out(CHANNEL, priority, fmt, len);
	}
}


#else


PORT_API bool_t diag_log_init(qty_t channel) { ; }
PORT_API void diag_log_del(void) { ; }
PORT_API bool_t diag_log_set_async(qty_t dir) { ; }
PORT_API void diag_log_printf(qty_t priority, const char* fmt, object_t* value, qty_t count) { ; }


#endif