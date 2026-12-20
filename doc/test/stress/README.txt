压力/并发测试
==============

用途
----
验证多线程竞争、随机分配释放、长期运行、数据完整性和资源回收等非功能问题.

这些测试不放进 doc/test/run.ps1 的快速回归; 单独运行.

文件
----
struct/realm_stress.c   随机分配/释放, 校验数据、stat、链表和最终回收
diag/relay_stress.c     多线程 aout/flush, sink 数据完整性
run.ps1                 Windows/MSVC 构建与运行脚本

运行
----
  powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\stress\run.ps1

覆盖
----
realm:
  200000 次随机 allocate/free
  请求大小 1..512
  realm 整块分配时按 stat.used 增量记录实际大小
  每次释放后检查:
    use/free 链表链接、范围、环
    node/live/used/free/remain 统计
    stat 与链表遍历结果一致
  释放时校验整块数据
  全部释放后检查 node/live/used/free/remain
  首次检查失败即停, 不再继续清理

diag/relay:
  4 个线程, 每线程 30000 次异步 aout
  多线程并发 flush
  2 个 sink 回调
  sink 回调使用互斥锁保护计数
  校验数据长度和首尾字节
  全部执行后检查 sink 数据错误为 0

结果
----
2026-12-20, Windows MSVC x64 /W4:

  realm stress:
    realm stress: PASS ops=200000
    realm final: live=0 used=0 node=1 free=458704 remain=458704

  diag stress:
    diag stress: PASS count=120000/120000

realm 容量核对:
  sizeof(realm)=48, sizeof(realm_node)=48
  cap = realm_size(64,4096)
      = 48 + (48+64)*4096 = 458800
  初始空闲 = 458800 - 48 - 48 = 458704

测试文件说明:
  realm_stress 单线程, 不涉及线程锁; 不需要 mutex.
  每次释放后检查 use/free 链表、范围、环和 stat 一致性.
  最终 node/free/remain 断言与“初始化一个空闲节点、全部释放后合并回一个”
  的约定一致; 单元测试 test_original_scenario 也验证 node=1.

realm 修复记录:
  1) 去掉 node_pop() 的 node->used 守卫:
     realm_del() 合并相邻空闲节点时会调用 node_pop(free_node),
     之前因 free_node->used == 0 直接返回, 节点未摘除.
  2) 修正 node_pop() 对唯一空闲节点的 free_head 处理:
     现在能清空 free_head, 并在写 free_head->free_prev 前判空.
  这两处修复后压力测试通过.

现有快速回归
------------
  powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\run.ps1

结果:

  all unit tests passed

说明
----
压力测试用于发现偶发/并发/长期资源问题.
realm 的随机测试使用固定种子, 便于复现.
