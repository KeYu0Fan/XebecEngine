#ifndef DIAG_LOG_H
/* 日志 */
#define DIAG_LOG_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN


/* 初始化日志 获取额外传递信息 */
PORT_API bool_t diag_log_init(qty_t channel);
/* 销毁日志 */
PORT_API void diag_log_del(void);

/* 设置日志是否异步输出 */
PORT_API bool_t diag_log_set_async(qty_t dir);

/* 输出日志 格式化 默认异步入队 */
PORT_API void diag_log_printf(qty_t priority, const char* fmt, object_t* value, qty_t count);


EXTERN_C_END
#endif
