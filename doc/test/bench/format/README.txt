format 性能基准：Xebec vs snprintf
=================================

测试内容
--------
  int       %d       s32
  i64       %lld     s64
  u64_hex   %llx     u64
  f32       %f       f32
  f32_fixed %.3f     f32
  f64       %lf      f64
  string    %s       const char*
  mixed     %d %s %f
  mixed_fixed %d %s %.3f

说明
----
UE 的 FString::Printf / UE_LOG 是 C++/TCHAR 且受 UE 许可约束，不能直接拷进
Xebec 的 C core。这里用同样的用例对比 CRT snprintf：它也是 format_ftos 浮点
路径的底层，能直接看出 Xebec format_printf 的调度/解析成本。

浮点输出格式：
  Xebec 的 %.3f / %8.3f 与 snprintf 一致；
  不带 precision 的 %f 输出最短往返（如 1.5），和 snprintf "%f" 的 1.500000
  不同，所以 f32/mixed 的 %f 只看耗时，不比字符串一致性。

构建
----
Windows / MSVC:
  cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> format_bench.c ^
     <repo>\core\format.c <repo>\core\mem.c /Fe:format_bench.exe

Linux / gcc:
  gcc -std=c11 -O2 -I <repo> format_bench.c \
      <repo>/core/format.c <repo>/core/mem.c -lm -o format_bench

运行:
  format_bench.exe > result.txt

口径
----
- MSVC x64 /O2，单次运行；ns/op 是平均单次格式化；
- 缓冲区固定 256B，N 见 result.txt；
- Xebec 与 snprintf 使用同一组值，先各预热 1000 次；
- ratio = Xebec / snprintf，小于 1 表示 Xebec 更快；
- 结果用于回归对比，不是跨平台承诺。

UE 侧怎么对标
-------------
在 UE 工程里用同样的 7 组值循环：
  FString::Printf(TEXT("%d"), 42)
  FString::Printf(TEXT("%lld"), ...)
  FString::Printf(TEXT("%llx"), ...)
  FString::Printf(TEXT("%f"), 1.5)
  ...
用 FPlatformTime::Seconds() 计时；不要把引擎启动、日志文件 IO 算进去。
UE 的 UE_LOG 还含 verbosity/输出设备，和这里的纯格式化不是一层。

结果（本机单次，MSVC x64 /O2）
------------------------------
  int          xebec 23.14 ns  printf 32.63 ns  ratio 0.71
  i64          xebec 54.09 ns  printf 57.10 ns  ratio 0.95
  u64_hex      xebec 36.41 ns  printf 58.35 ns  ratio 0.62
  f32          xebec 603.08 ns printf 179.50 ns ratio 3.36
  f32_fixed    xebec 210.31 ns printf 197.68 ns ratio 1.06
  f64          xebec 315.23 ns printf 180.59 ns ratio 1.75
  string       xebec 14.48 ns  printf 31.60 ns  ratio 0.46
  mixed        xebec 641.21 ns printf 240.53 ns ratio 2.67
  mixed_fixed  xebec 246.30 ns printf 253.31 ns ratio 0.97

结论:
  - 整数/十六进制/字符串：Xebec 比 snprintf 快，ratio 0.46–0.95；
  - %.3f 集成后与 snprintf 基本持平：f32_fixed 1.06，mixed_fixed 0.97；
  - 不带 precision 的 %f 仍慢（f32 3.36、mixed 2.67），因为它走最短往返循环；
    日志里的 float 用 %.3f 即可，不需要 format_ftos 的通用路径；
  - 单次运行有波动，以 result.txt 和后续回归为准。
