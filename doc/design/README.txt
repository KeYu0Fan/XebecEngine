design 设计资料
================
定位: 供后来学习/参考的设计; 不放当前进度.
      当前实现/进度在 ../info/README.txt.

结构
----
参考/
  跨层、可照着学的设计:
  设计约定.txt     已定案约定(接手先读, 避免重复提问)
  godot结构.txt    Godot 层级/子模块文件夹参考

core/
  core 专属设计:
  README.txt
  未实现/异步双buffer.txt
  不推荐/realm.txt

platform/
  platform 平台窗口/事件设计:
  窗口.txt

drivers/
  驱动/图形概念设计:
  gfx概念.txt

规则
----
1. 设计文档只放设计, 不放进度/测试结果; 进度放 ../info, 测试放 ../test.
2. 按层建目录: core/, platform/, drivers/, servers/, scene/, editor/, modules/ ...
   没有内容就不建空目录.
3. 未实现设计必须写清: 目标、约束、为什么暂不实现、触发条件.
4. 不推荐设计必须写清: 原目标、为什么不成立、替代方案; 不要只写“不要用”.
5. 代码与文档冲突时, 以代码和最终设计为准, 回头修正文档.
