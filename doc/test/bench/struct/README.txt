struct 性能基准
===============

测试内容
--------
array/list/hash/buffer/string/life 的常用操作，并覆盖容器的模式差异：
  array:  内联数据(array_init) / 外部数据(array_ext) / get 复制 vs 取指针
  list:   非环(loop=0) / 环(loop=1)
  hash:   2 的幂容量(位与) / 非 2 的幂(取模)
  buffer: 2 的幂 / 非 2 的幂，cover=0 / cover=1
arena 有独立基准，var 暂不测。
realm 另有四线程加锁基准: realm_bench.c / realm_run.ps1。

构建
----
Windows / MSVC:
  cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> struct_bench.c ^
     <repo>\core\struct\array.c <repo>\core\struct\list.c ^
     <repo>\core\struct\hash.c <repo>\core\struct\buffer.c ^
     <repo>\core\struct\string.c <repo>\core\struct\life.c ^
     <repo>\core\mem.c <repo>\core\algo\sort.c ^
     /Fe:struct_bench.exe

Linux / gcc:
  gcc -std=c11 -O2 -I <repo> struct_bench.c \
      <repo>/core/struct/{array,list,hash,buffer,string,life}.c \
      <repo>/core/mem.c <repo>/core/algo/sort.c -o struct_bench

运行（5 次取中位数）:
  powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1 ^
      -Exe .\struct_bench.exe -Runs 5

输出:
  result.txt  中位数 CSV (name,median_ns,min_ns,max_ns)
  runs.txt    每次运行的原始输出

口径
----
- MSVC x64 /O2；
- 预分配内存，计时循环内不做 malloc/free；
- checksum 防止结果被优化掉；
- ns/op 是单次操作平均；表中为中位数，min/max 见 result.txt；
- `array_push_raw` 是手写内联写入，不是公开 API，用来分离函数调用/拷贝成本；
- O(n) 操作(array_remove_front、非环 list 尾插)用于展示复杂度。

结果（5 次中位数）
------------------
  array_push            n=500000   6.95 ns/op
  array_get_copy        n=500000   7.94 ns/op
  array_get_ptr         n=500000   1.83 ns/op
  array_push_raw        n=500000   0.76 ns/op
  array_remove_front    n=1000     204432.60 ns/op
  array_push_ext        n=500000   6.91 ns/op
  array_get_ext         n=500000   8.05 ns/op
  list_push_tail        n=20000    10823.98 ns/op   (非环 O(n))
  list_pop_head         n=20000    2.29 ns/op
  list_push_tail_loop   n=20000    2.14 ns/op       (环 O(1))
  list_pop_head_loop    n=20000    2.90 ns/op
  hash_insert           n=200000   7.28 ns/op
  hash_find             n=200000   5.00 ns/op
  hash_remove_half      n=100000   5.51 ns/op
  hash_insert_mod       n=200000   7.88 ns/op
  hash_find_mod         n=200000   5.00 ns/op
  hash_remove_mod       n=100000   5.76 ns/op
  buffer_push_pop       n=10000000 3.00 ns/op
  buffer_write_read     n=1000000  19.13 ns/op
  buffer_push_pop_mod   n=10000000 3.47 ns/op
  buffer_full_no_cover  n=1000000  1.35 ns/op        (拒绝)
  buffer_full_cover     n=1000000  1.82 ns/op        (覆盖)
  str_len               n=10000000 70.68 ns/op
  str_cmp               n=1000000  87.26 ns/op
  str_str               n=100000   556.39 ns/op
  life_add              n=10000000 1.15 ns/op
  life_sub              n=10000000 1.62 ns/op

观察
----
- 单次运行波动明显（CPU 频率/调度/缓存），所以用 5 次中位数；
- array_get 传 0 只返回指针：~1.8 ns，且跨运行稳定；
- array_get 传 dst 复制：~7.9 ns；
- array_push：~7.0 ns；raw 内联写入 ~0.76 ns；
  差距来自 array 自身函数调用 + 参数检查 + mem_mov；
- mem 内联后 array 有改善，但要接近 raw 仍需要 array 层 inline/固定大小快路径；
- array 内联/外部数据性能接近；
- array_remove_front 是 memmove O(n)，~204 µs/次（50 万元素），波动较大；
- list 非环尾插 O(n)，环模式尾插 O(1)（head->prev）；
- hash 2 的幂与取模模式接近；
- buffer 非 2 的幂略慢；满时 cover=0 拒绝比 cover=1 覆盖便宜；
- str_len/str_cmp/str_str 是 1KB 字符串结果；
- 试过把 str_len 改成 mem_chr：实测 ~97 ns，比原实现 ~70 ns 慢，已回退；
  string 的专用字扫描比通用 mem 函数调用更适合 C 字符串；
- life_add/sub ~1–1.6 ns。

realm 基准
----------
文件:
  realm_bench.c    四线程加锁分配/释放
  realm_run.ps1    5 次中位数汇总
  realm_result.txt 中位数结果
  realm_runs.txt   原始输出

构建 (Windows/MSVC):
  cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> realm_bench.c ^
     <repo>\core\struct\realm.c <repo>\core\system\*.c ^
     /Fe:realm_bench.exe /link advapi32.lib user32.lib

运行:
  powershell -NoProfile -ExecutionPolicy Bypass -File realm_run.ps1 ^
     -Exe .\realm_bench.exe -Runs 5

口径:
  - 1 pair = 1 次 alloc + 1 次 free
  - total=4000000 pairs
  - 每次 alloc/free 各执行一次 lock/unlock
  - 1 线程无锁:
      realm_1t_nolock
  - 1 线程全局锁:
      realm_1t_lock
  - 4 线程共享一个 realm + 全局锁:
      realm_4t_lock
      realm_4t_lock_vary (请求 64..256 字节)
  - 4 线程 TLS(每线程一个 realm) + 无锁:
      realm_tls_4t_nolock
  - 4 线程 TLS + 每线程独立锁:
      realm_tls_4t_lock (锁不共享, 用于测锁开销)
  - 4 线程 TLS + 全局锁:
      realm_tls_4t_glock
  - malloc/free 对照:
      malloc_1t_nolock
      malloc_4t_nolock
      malloc_4t_lock
  - realm_env 和每线程锁加 padding, 避免相邻 stat/锁的 false sharing
  - MSVC x64 /O2, 5 次中位数

结果:
  name                   ns/pair   Mpair/s
  realm_1t_nolock          12.83      77.94
  realm_1t_lock            24.11      41.48
  realm_4t_lock            52.91      18.90
  realm_4t_lock_vary       56.87      17.58
  realm_tls_4t_nolock       3.43     291.55
  realm_tls_4t_lock         6.29     158.98
  realm_tls_4t_glock       52.54      19.03
  malloc_1t_nolock         27.93      35.80
  malloc_4t_nolock          7.67     130.38
  malloc_4t_lock           88.32      11.32

观察:
  - 单线程无锁 realm ~78 Mpair/s，约 12.8 ns/pair.
  - 单线程加锁 realm ~41.5 Mpair/s，per-op lock 使每对操作慢约 2 倍；
    每个 pair 有两次 lock/unlock.
  - 4 线程共享一个 realm + 全局锁 ~18.9 Mpair/s；
    低于单线程加锁, 说明锁竞争是主要瓶颈.
  - 4 线程 TLS 无锁 ~291.6 Mpair/s；约为单线程的 3.74 倍,
    接近 4 线程理想扩展 (94%).
  - 4 线程 TLS + 每线程锁 ~159 Mpair/s；锁本身仍明显降吞吐,
    但没有跨线程争用.
  - 4 线程 TLS + 全局锁 ~19.0 Mpair/s，与共享 realm + 全局锁接近；
    说明瓶颈是全局锁, 不是 realm 共享本身.
  - 同条件对比 (4 线程无用户锁): realm TLS 291.55 vs malloc 130.38,
    约 2.24 倍.
  - 同条件对比 (4 线程全局锁): realm 18.90 vs malloc 11.32,
    约 1.67 倍.
  - 单线程无锁: realm 77.94 vs malloc 35.80, 约 2.18 倍.
  - Godot/UE 没有同层 realm 对象，不能直接作为同 API 对照.

说明
----
- var 的结构/契约复杂，暂不做微基准；
- arena 见 bench/arena/；
- 这些数字用于回归对比，不是跨平台承诺.