core 设计资料
=============
- 未实现/异步双buffer.txt
  relay 异步路径去掉第二次拷贝的双 buffer 方案; 当前性能足够, 暂不实现.

- 不推荐/realm.txt
  旧分配器: 可变 size + 空洞合并 + O(1) 冲突, 当前实现不可用; 不继续.

- 跨层约定/参考: ../参考/设计约定.txt、../参考/godot结构.txt.
- core 能力/状态: ../../info/core/README.txt.
