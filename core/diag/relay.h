#ifndef DIAG_RELAY_H
/* 转发
 * dir 0关闭 1开启
 * 锁: aout/flush 保护异步 ring; add/sub 保护 sink;
 *     out/get/设置函数不加锁, 调用方保证不与 add/sub/clean 并发.
 * 无重入保护 dst_fn为最终目的地 不应该循环依赖
 */
#define DIAG_RELAY_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN


typedef void(*diag_relay_fn)(void* user, const char* data, qty_t len);

/* 初始化转发 sink目的地数量 channel频道数量 buffer缓冲区字节数
 * time_ms异步自动 flush 间隔, 0 表示不创建 system_timer
 * 调用前需要先 mory_init; 内存不足返回 ERROR_MEMORY_LACK */
PORT_API err_t diag_relay_init(qty_t sink, qty_t channel, qty_t buffer, qty_t time_ms);
/* 清理转发 清理前会立即触发最后一次输出 */
PORT_API void diag_relay_clean(void);

/* 设置全局频道过滤 设置某个频道是否转发 默认全开启 */
PORT_API bool_t diag_relay_channel(qty_t channel, qty_t dir);
/* 设置全局优先级过滤 { 0,(qty_t)-1 } 数值越小优先级越高 默认无过滤(qty_t)-1 0是特殊无法被优先级过滤 */
PORT_API bool_t diag_relay_priority(qty_t priority);
/* 设置一次异步输出条目数量 最多256条 默认32 不能为0 */
PORT_API bool_t diag_relay_batch(qty_t batch);

/* 添加一个转发目的地 */
PORT_API bool_t diag_relay_add(qty_t dst, diag_relay_fn fn, void* user);
/* 删除一个转发目的地 */
PORT_API bool_t diag_relay_sub(qty_t dst);
/* 设置目的地的私人频道过滤 默认全开启 */
PORT_API bool_t diag_relay_set_channel(qty_t dst, qty_t channel, qty_t dir);
/* 设置目的地的私人优先级过滤 默认(qty_t)-1 */
PORT_API bool_t diag_relay_set_priority(qty_t dst, qty_t priority);
/* 获取目的地的信息 */
PORT_API bool_t diag_relay_get(qty_t dst, diag_relay_fn* fn, void** user);

/* 同步输出 */
PORT_API void diag_relay_out(qty_t channel, qty_t priority, const char* data, qty_t len);
/* 异步输出 记录头依次存 channel/priority/size, 满时丢整条 */
PORT_API void diag_relay_aout(qty_t channel, qty_t priority, const char* data, qty_t len);
/* 强制输出 无视过滤 推送所有目的地 */
PORT_API void diag_relay_fout(const char* data, qty_t len);
/* 使异步输出立即触发一次 */
PORT_API void diag_relay_flush(void);


EXTERN_C_END
#endif