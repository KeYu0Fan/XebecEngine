单元测试
========

doc/test 按测试类型分层:

  unit/      功能/行为测试（快速回归）
    math/    数学
    format/  整数/浮点/十六进制双向转换 + printf 格式化
    as/      ini 测试
    struct/  数组/字符串/链表/哈希/缓冲区/var/life/arena/realm
    system/  线程/时间/文件/目录/mmap/env/dynlib/pipe/console/cmd/priv/net/info/进程
    diag/    relay 同步/异步/过滤/batch/timer; log 同步/异步; debug 面包屑/dump
  stress/    压力/并发测试（realm 随机分配、diag relay 多线程; 单独脚本）
  bench/     性能基准（arena/math/struct/realm/diag/format, 源码 + result.txt）

运行全部 unit:
  powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\run.ps1   (Windows / MSVC)
  sh doc/test/run.sh                                                    (Linux / gcc)

Linux 依赖:
  build-essential, libcap-dev (priv.c 使用 sys/capability.h)
  链接使用 -pthread -ldl -lm -lcap

脚本会:
  1. 调用 unit/core/math/run.ps1;
  2. 构建并运行 unit/core/format、unit/core/as、unit/core/struct、unit/core/system 与 unit/core/diag;
  3. 任一失败返回非零.

说明:
  as/ini 测试在 unit/core/as/test.c, 已接入 run.ps1/run.sh.
  struct 的 realm 已实现并接入测试; 详细覆盖与结果见 unit/core/core.txt.
  system 测试覆盖可稳定运行的接口; console/cmd/priv 只验证可调用与基本映射,
  net 用 127.0.0.1 回环验证映射, process 启动 cmd.exe/sh 并检查退出码.
  diag 测试覆盖 relay 与 log/debug 基础路径; crash 用子进程测试，
  避免结束测试进程.
  当前 unit/bench 均为 core; 后续层按 unit/<layer>/、bench/<layer>/ 扩展.
  stress 不参与快速回归, 使用 stress/run.ps1 单独运行; realm 200000 次压力与
  diag 并发压力均通过, 详见 stress/core/core.txt. bench 仍为独立脚本/结果记录.
新结构: unit/<layer>/... ; stress/<layer>/... ; bench/<layer>/...