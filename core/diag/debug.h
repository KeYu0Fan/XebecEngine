#ifndef DIAG_DEBUG_H
/* 调试 */
#define DIAG_DEBUG_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN

/* 初始化调试 获取额外传输信息和面包屑初始化信息 */
PORT_API bool_t diag_debug_init(qty_t channel, qty_t entry, qty_t len);
/* 销毁调试 */
PORT_API void diag_debug_del(void);

/* 记录一条面包屑 遗弃最旧的信息 */
PORT_API void diag_debug_msg(qty_t seq, qty_t thread, const char* msg);
/* 输出面包屑 */
PORT_API void diag_debug_dump(void);
/* 崩溃 立即触发 输出面包屑 强制推送 */
PORT_API void diag_debug_crash(const char* reason);
/* 输出调试错误 同步 */
PORT_API void diag_debug_printf(const char* fmt, object_t* value, qty_t count);


EXTERN_C_END
#endif
