#ifndef CORE_FORMAT_H
#define CORE_FORMAT_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN


/*
 * 有符号整数转十进制字符串
 * buff 输出缓冲区, bsize 容量(含 '\0')
 * value 指向 1/2/4/8 字节的整数, vsize 为字节数
 * 成功返回 1 并写入 '\0'; 缓冲区不足/参数非法返回 0
 */
PORT_API bool_t format_dtos(void* buff, qty_t bsize, const void* value, qty_t vsize);
/*
 * 无符号整数转十进制字符串
 * 参数与 format_dtos 相同, 按无符号解释
 */
PORT_API bool_t format_utos(void* buff, qty_t bsize, const void* value, qty_t vsize);
/*
 * 浮点数转最短可往返的十进制字符串
 * value 指向 4 字节 float 或 8 字节 double, vsize 为 4/8
 * 输出为 %g 风格(必要时带指数), 特殊值为 nan/inf/-inf
 * 缓冲区不足/参数非法返回 0
 */
PORT_API bool_t format_ftos(void* buff, qty_t bsize, const void* value, qty_t vsize);
/*
 * 内存字节转小写十六进制字符串
 * 输出 2*vsize 个字符, bsize 需 >= 2*vsize + 1
 * 成功返回 1 并写入 '\0'
 */
PORT_API bool_t format_mtos(void* buff, qty_t bsize, const void* value, qty_t vsize);

/*
 * 字符串还原为有符号整数
 * value 指向 1/2/4/8 字节的目标, vsize 为字节数
 * text 为输入, len 为最多读取的字节数; 遇到 '\0' 提前结束, 不要求 '\0' 存在
 * 允许可选 '+'/'-'; 要求 len 以内整段有效且不溢出
 * 成功返回 1 并写入 value; 失败返回 0, value 不变
 */
PORT_API bool_t format_stod(void* value, qty_t vsize, const char* text, qty_t len);
/*
 * 字符串还原为无符号整数
 * 参数与 format_stod 相同; 允许可选 '+', 不接受 '-'
 */
PORT_API bool_t format_stou(void* value, qty_t vsize, const char* text, qty_t len);
/*
 * 字符串还原为浮点数
 * value 指向 4/8 字节目标, vsize 为 4/8
 * 接受十进制/指数形式与 nan/inf/-inf; 要求 len 以内整段有效
 * 有效文本最长 63 字节; 小数点按当前 locale 解析
 * 失败返回 0, value 不变
 */
PORT_API bool_t format_stof(void* value, qty_t vsize, const char* text, qty_t len);
/*
 * 十六进制字符串还原为内存字节
 * 要求 len 以内恰好 2*vsize 个十六进制字符, 大小写均可
 * 成功返回 1; 失败返回 0, value 不变
 */
PORT_API bool_t format_stom(void* value, qty_t vsize, const char* text, qty_t len);
/*
 * 按 fmt 格式化到 buff
 * buff 输出缓冲区, bsize 容量(含 '\0'); buff 为 0 或 bsize 为 0 时只计算长度
 * fmt 必须 NUL 结尾; value 为 object_t 数组, count 为元素数
 * 每个元素按格式符取成员:
 *   %d/%u/%x/%X        s32/u32
 *   %lld/%llu/%llx     s64/u64
 *   %f/%lf             f32/f64
 *   %c                 s8
 *   %s                 string (char*; NULL 输出 "(null)")
 *   %%                 不消耗 value; 多余元素忽略
 * 支持 %[flags][width][.precision]spec:
 *   flags '-' 左对齐, '0' 零填充
 *   width 最小宽度, 最大 1024
 *   precision: %f/%lf 小数位, %d/%u/%x 最少位数, %s 最大字符; 最大 64
 *   %f/%lf 不带 precision 时仍输出最短往返
 * 例: object_t v[3]; v[0].s32 = 42; v[1].f32 = 1.5f; v[2].string = "x";
 *     format_printf(buf, n, "%5d %-8.3f %s", v, 3);
 * 支持 %d %u %x %X %f %s %c %% 与 ll 修饰(%lld %llu %llx %lf)
 * 宽度: d/u/x=4, ll*=8, f=4, lf=8, c=1, s=char*
 * 返回应写长度(不含 '\0'); buff 不足时截断但仍返回全长;
 * 格式错误/参数不足返回 (qty_t)-1
 */
PORT_API qty_t format_printf(char* buff, qty_t bsize, const char* fmt, object_t* value, qty_t count);


EXTERN_C_END
#endif
