性能基准
========

用途:
  测吞吐/延迟/分配次数, 输出数字, 不做 pass/fail 断言.

已完成:
  arena/  arena 优势/劣势区间 (段大小、对象大小、单独释放)
          源码 arena_bench.c, 结果 result.txt
  math/   vec/mat/quat/geometry 热路径
          源码 math_bench.c, 结果 result.txt
  struct/ array/list/hash/buffer/string/life
          源码 struct_bench.c, 结果 result.txt
  diag/   relay 同步/异步/flush
          源码 diag_bench.c, 结果 result.txt
  format/ format_printf vs snprintf
          源码 format_bench.c, 结果 result.txt

计划:
  - system: 线程创建/切换, 文件读写, mmap 分配

说明:
  需要固定环境、预热、多次取中位数; 结果记录到文档, 用于回归对比.
  不放进 doc/test/run.ps1 的快速回归.