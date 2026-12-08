arena 优势/劣势区间测试
========================

目标
----
观察 arena 在不同段大小、对象大小、释放模式下的：
  - 元数据/段尾开销
  - 分配速度
  - 单独释放后的空洞复用能力

测试文件
--------
  arena_bench.c   测试源码
  result.txt      当前机器上的运行结果

构建
----
Windows / MSVC:
  cl /nologo /W4 /utf-8 /std:c11 /I <repo> arena_bench.c ^
     <repo>\core\struct\arena.c <repo>\core\mem.c /Fe:arena_bench.exe

Linux / gcc:
  gcc -std=c11 -O2 -I <repo> arena_bench.c \
      <repo>/core/struct/arena.c <repo>/core/mem.c -o arena_bench

运行:
  arena_bench.exe > result.txt

口径
----
- cap = 16MB 级别的 arena，实际 cap 含段头/arena 头；
- overhead = (cap - payload) / cap；
- payload = allocs * align8(obj)；
- tail = 分配失败后 arena_remain(inner=1)，即当前段尾剩余；
- churn：先填满，每隔 free_every 个释放一个，再尝试分配同样数量；
- ns/alloc 是 CPU 高精度计时，绝对值随机器变化，看相对趋势。

优势区间
--------
小对象、顺序分配、批量释放：

  seg     obj    overhead   ns/alloc
  4KB     16     1.16%      4.59
  64KB    16     0.07%      4.40
  256KB   16     0.02%      4.36

段越大，arena 头/段头占比越低，分配速度接近 bump 的极限。

中间区间
--------
  seg     obj    overhead   ns/alloc
  4KB     1KB    1.16%      5.32
  64KB    1KB    0.07%      4.45

对象仍远小于段，arena 表现稳定。

劣势区间
--------
1. 对象接近段大小 -> 段尾浪费：

  seg     obj     overhead   tail    ns/alloc
  4KB     3000    27.61%     1096    7.84
  64KB    60000   8.51%      5536    8.20

2. 单独释放 -> bump 不能复用空洞：

  seg     obj    allocs   freed   reused   fail
  4KB     64     262144   131072  0        131072
  64KB    64     262144   131072  0        131072
  64KB    1KB    16384    8192    0        8192

free 之后 remain_delta 为 0，说明释放的节点没有变成可分配空间；
只有整个段 life 归零，段才会真正回收。

结论
----
- arena 的优势：小对象、批量生命周期、无单独 free；段越大，元数据占比越低。
- arena 的劣势：对象接近段大小（段尾浪费），或随机单独释放（空洞不可复用）。
- “段越大越省”只对元数据成立；段尾浪费和碎片会反向增长，需要按对象大小选段。