#ifndef CORE_CONFIG_H
#define CORE_CONFIG_H


/* core */
#define CONFIG_CORE_MEM         1/* 内存操作 */
#define CONFIG_CORE_FORMAT      1/* 格式 */
#define CONFIG_CORE_ERROR       1/* 错误码 */

/* as */
#define CONFIG_AS_INI           1/* ini */
#define CONFIG_AS_JSON          1/* json */

/* diag */
#define CONFIG_DIAG_DIAG        1/* 诊断 */

/* math */

 
/* mory */
#define CONFIG_MORY_MORY         1/* 内存分配器 */

/* resmgr */


/* struct */
#define CONFIG_STRUCT_STRING     1/* 字符串 */
#define CONFIG_STRUCT_ARRAY      1/* 数组 */
#define CONFIG_STRUCT_LIST       1/* 链表 */
#define CONFIG_STRUCT_HASH       1/* 哈希 */
#define CONFIG_STRUCT_BUFFER     1/* 缓冲区 */
#define CONFIG_STRUCT_VAR        1/* 泛型变量 */
#define CONFIG_STRUCT_LIFE       1/* 生命周期 */
#define CONFIG_STRUCT_ARENA      1/* 内存管理arena */
#define CONFIG_STRUCT_REALM      0/* 内存管理realm */

/* system */
#define CONFIG_SYSTEM_THREAD     1/* 线程 */
#define CONFIG_SYSTEM_PIPE       1/* 管道 */
#define CONFIG_SYSTEM_PROCESS    1/* 进程 */
#define CONFIG_SYSTEM_MMAP       1/* 内存 */
#define CONFIG_SYSTEM_CMD        1/* 命令行 */
#define CONFIG_SYSTEM_INFO       1/* 系统信息 */
#define CONFIG_SYSTEM_ENV        1/* 环境变量 */
#define CONFIG_SYSTEM_TIME       1/* 时间 */
#define CONFIG_SYSTEM_DYNLIB     1/* 加载 */
#define CONFIG_SYSTEM_FILE       1/* 文件 */
#define CONFIG_SYSTEM_NET        1/* 网络 */
#define CONFIG_SYSTEM_PRIV       1/* 特权 */
#define CONFIG_SYSTEM_CONSOLE    1/* 控制台 */


#endif