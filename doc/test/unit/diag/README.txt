diag 单元测试
==============

文件
----
test_relay.c       relay 同步/异步/过滤/batch/timer
test_log_debug.c   log 同步/异步格式化; debug init/msg/dump/printf/环形覆盖

覆盖
----
relay:
- init 参数错误、重复 init、add/sub/get、batch 边界；
- 同步 out、全局/私人 channel、全局/私人 priority、priority 0、fout；
- 异步 aout、flush 时过滤、batch=1、clean 前最后输出；
- 小 buffer 满时整条丢弃；
- system_timer 定时 flush。

log:
- init/del/set_async；
- 带 object_t 参数的 format_printf；
- 同步 out 与异步 aout + flush。

debug:
- init 参数错误、重复 init；
- 面包屑 msg/dump、debug_printf；
- 固定环覆盖最旧、dump 顺序；
- crash: 父进程用 system_process_spawn 启动 cmd/sh 子进程执行 crash 用例，
  子进程被 system_process_kill_self 结束，父进程验证退出码/信号。

运行
----
  powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\run.ps1
  sh doc/test/run.sh

当前结果
--------
Windows MSVC x64 /W4: relay tests: PASS, log/debug tests: PASS
Linux Ubuntu 7.0 / gcc 15.2: relay tests: PASS, log/debug tests: PASS
