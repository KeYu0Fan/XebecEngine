core 核心层
===========
定位: 引擎的地基; 只向下依赖 platform/typedef/comdef/config, 不依赖上层.

能力
----
math      向量/矩阵/四元数/几何/工具
struct    array/buffer/hash/list/string/var/life/arena/realm
system    线程/文件/时间/mmap/进程/网络/控制台/cmd/env/info/pipe/priv/dynlib
format    dtos/utos/ftos/mtos + stod/stou/stof/stom + format_printf
error     errorcode.h 枚举 + error.c/h 转字符串
as/ini    加载/保存/检查/查找/插入/删除/修改; 无转义
as/json   空壳, 方案未定
diag      relay(sync/async/filter/batch/timer) + log + debug(面包屑/crash)
mory      malloc 注入壳; 统计/后端未接
mem       小端、按平台对齐能力分流的 mem_* 实现
resmgr    空壳

边界
----
- core 不持有 main/窗口循环/资源目录; 由宿主工程链接.
- diag 只做机制: relay 分发, log 薄封装, debug 失败上下文;
  性能/内存统计归 editor/profiler.
- 低层不隐藏分配; 需要内存时由调用方/resmgr 注入.
- 大端不支持; 非对齐合成分支待 ARM 验证.

状态
----
- core/状态.txt      模块完成度/风险
- core/结构.txt      目录与文件
- core/依赖.txt      内部依赖
- 测试: Windows MSVC / Linux gcc 全 PASS; 详见 ../../test/README.txt.
- 设计: ../../design/core(双 buffer/realm), ../../design/参考(约定).
