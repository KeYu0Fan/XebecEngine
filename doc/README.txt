Xebec 文档
==========

doc/
  README.txt               本文件
  info/
    README.txt             全局架构/结构/依赖/状态
    <layer>.txt            每层能力/结构/依赖/状态/API
  design/                  设计资料（保留）
  test/
    README.txt             测试总说明
    unit/<layer>/<layer>.txt
    stress/<layer>/<layer>.txt
    bench/<layer>/<layer>.txt
  draft/                   草稿区
  plan/                    规划/迁移记录/历史备忘

说明:
  - 所有 .txt 均为 MkDocs Markdown 格式。
  - 模块文档只列能力、返回类型约定、性能和缺陷，不列函数原型和参数名。
  - 性能只列代表热路径/冷路径各一个；热=常用常规路径，冷=初始化/销毁/加载/错误/边缘。
  - 缺陷没有写“无”。
  - ？？？ 表示未知，不虚构。
  - 测试源码按 test/<type>/<layer>/<module>/... 组织。