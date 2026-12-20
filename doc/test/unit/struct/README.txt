struct 单元测试
===============

文件
----
test_struct.c   array/buffer/hash/list/string/var/life/arena
test_realm.c    realm 原始场景、边界、统计、合并、全局 stat

运行
----
  powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\run.ps1
  sh doc/test/run.sh

realm 覆盖
----------
- 用户原始场景（已收录，去掉 mory 依赖，使用 malloc）：
  init、cap/size/remain/stat/head、三次分配、相邻地址、free_head、
  释放、stat 统计、全部释放。
- realm_size：0 参数、对齐、最小容量。
- realm_init：空指针、空 stat、size=0、cap 不足。
- getter：realm_used/free/node/live/cap/remain。
- 全局 stat：两个 realm 共享同一 stat。
- stat 不重置：用户预置的 used/free/node/live 保留，只累加 init 部分。
- 边界：size=0、超剩余、空指针释放、双重释放、无效指针、满容量分配。
- 合并：只合并后继、只合并前驱、两侧同时合并。

结果
----
用户测试（D:\VS\test\Xebec_game\Xebec_game\test.c）：

    ERROR: 0 .
    EXIT=0

收录后的 doc 测试（MSVC x64 /W4）：

    test_original_scenario
    test_size
    test_init_invalid
    test_basic_getters
    test_global_stat_and_two_realms
    test_stat_not_reset
    test_edges
    test_coalesce_next
    test_coalesce_prev
    test_coalesce_both
    ERROR: 0 .
    EXIT=0

修复记录
--------
- 用户修复：realm_new 分配最后一个空闲块时 free_head 为 NULL 的解引用；
  realm_new 的 char* 到 realm_node* 显式转换。
- 测试编译现在无 C4133 警告。
- 原测试只保留尾部空闲块，未覆盖“分配唯一空闲块”；新增用例已覆盖。

Linux 当前未运行（本机未启动 Linux/VM）。
