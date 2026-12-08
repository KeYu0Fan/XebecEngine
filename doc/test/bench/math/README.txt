math 性能基准
=============

测试内容
--------
vec3、mat4、quat、aabb/ray 的常用热路径。
包含加/点乘/叉乘/归一化、矩阵乘/点变换/求逆、
四元数乘/slerp/旋转向量、包围盒/射线求交。

构建
----
Windows / MSVC:
  cl /nologo /W4 /utf-8 /std:c11 /O2 /I <repo> math_bench.c ^
     /Fe:math_bench.exe

Linux / gcc:
  gcc -std=c11 -O2 -I <repo> math_bench.c -lm -o math_bench

运行:
  math_bench.exe > result.txt

口径
----
- MSVC x64 /O2，math 头文件全内联；
- 每项使用 256/64/128 组输入循环取用，避免常量折叠；
- 所有结果分量都会累加到 checksum，避免编译器 DCE 未使用分量；
- ns/op 是单次调用平均，绝对值随机器变化，看相对趋势；
- 没有 SIMD 手写优化，结果代表当前头文件实现。

结果（当前机器）
----------------
  vec3_add                 0.68 ns
  vec3_dot                 0.68 ns
  vec3_cross               1.12 ns
  vec3_normalize           2.46 ns
  mat4_mul                17.73 ns
  mat4_transform_point     1.75 ns
  mat4_inverse            19.70 ns
  quat_mul                 2.52 ns
  quat_slerp              36.77 ns
  quat_mul_vec3            2.88 ns
  aabb_overlaps            2.74 ns
  intersect_ray_aabb       6.32 ns
  intersect_ray_sphere     5.97 ns

观察
----
- vec3 基本运算已经接近单条指令级；
- mat4_mul 是当前最重的常规运算；
- quat_slerp 明显高于 quat_mul（含三角函数/归一化）；
- 求交函数受提前返回影响，结果依赖输入分布；
- 这些数字用于回归对比，不是跨平台承诺。