relay 可用性/性能基准
=====================

测试内容
--------
relay 的输出路径：
  out              同步输出，N 个 sink 逐个调用
  out_filtered     channel 关闭，只走过滤检查
  fout             强制输出，绕过过滤
  aout             异步入队（只写 ring，不计 flush）
  aout_flush       每条 aout 后立即 flush（锁 + 拷 stage + 调 sink）
  aout_batch_flush 入队 N 条后一次 flush（每批 32 条）

构建
----
Windows / MSVC:
  cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> diag_bench.c ^
     <repo>\core\diag\relay.c <repo>\core\mory\mory.c <repo>\core\mem.c ^
     <repo>\core\struct\buffer.c ^
     <repo>\core\system\*.c /Fe:diag_bench.exe ^
     /link advapi32.lib user32.lib

  注: cmd 下 `*.c` 不会展开, 实际用 PowerShell 把 system/*.c 列出来.

Linux / gcc:
  gcc -std=c11 -O2 -I <repo> diag_bench.c \
      <repo>/core/diag/relay.c <repo>/core/mory/mory.c <repo>/core/mem.c \
      <repo>/core/struct/buffer.c \
      <repo>/core/system/*.c -pthread -ldl -lm -lcap -o diag_bench

运行:
  diag_bench.exe > result.txt

口径
----
- MSVC x64 /O2，单次运行；ns/op 是平均单次操作；
- relay 的 time_ms=0，不起 system_timer，只测显式 flush；
- 异步 buffer 按 n * 单条 stride 预分配，确保入队阶段不丢；
- sink 回调只做 checksum，不写文件；
- checksum 用于确认 sink 真被调用/数据长度正确；
- aout 的 ns/op 只含入队，不含最后的 flush；aout_batch_flush 含入队 + 一次 flush；
- 结果用于回归对比，不是跨平台承诺。

结果（本机单次，MSVC x64 /O2）
------------------------------
  out 32B:       sinks=1 3.17 ns, sinks=4 7.33 ns, sinks=8 13.02 ns
  out_filtered:  3.63 ns
  fout:          6.79 ns
  aout:          16B 36.47 ns, 64B 42.97 ns, 256B 64.95 ns, 1024B 147.14 ns
  aout_flush:    64B 74.12 ns
  aout_batch:    64B 74.74 ns

观察:
  - out 基本按 sink 数线性增长, 单 sink 约 3 ns;
  - aout 的固定成本约 33 ns, 1024B 时约 147 ns (~7GB/s);
  - aout_flush 64B / 4 sink 约 74 ns, 即约 13.5M 条/s;
  - aout_batch 与逐条 flush 接近, 因为基准里 batch 用了更大的 ring, cache 命中更差;
    50ms 定时 flush + 小 ring 更接近实际用法;
  - 单次运行有波动, 以 result.txt 和后续回归为准.
