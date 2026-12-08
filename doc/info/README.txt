info 整体设计与进度
===================
定位: 当前整体设计、目录/依赖和项目进度; 具体设计资料在 ../design.

整体文档
--------
架构.txt       分层、依赖 DAG、构建/初始化约束
结构.txt       顶层目录与各层结构索引
依赖.txt       跨层依赖/测试/平台/第三方
状态.txt       总体进度、测试、风险、下一步
设计备忘.txt   历史设计备忘(状态以 状态.txt 为准)

按层文档
--------
core/README.txt        核心层能力/边界/入口
platform/README.txt    平台层
drivers/README.txt     驱动层
servers/README.txt     服务层
scene/README.txt       场景层
editor/README.txt      编辑器层
modules/README.txt     可选模块
thirdparty/README.txt  第三方源码
misc/README.txt        杂项

每层文件
--------
README.txt   该层职责/能力/状态
结构.txt     该层目录结构
依赖.txt     该层内部依赖(仅 core 目前有)
状态.txt     该层模块状态(仅 core 目前有)

规则
----
1. 总体进度更新 状态.txt; 单层模块状态更新 <layer>/状态.txt.
2. 单层能力/边界更新 <layer>/README.txt.
3. 跨层架构/目录变化更新 架构.txt/结构.txt.
4. 具体设计、未实现方案、不推荐方案放 ../design.
5. 测试代码与结果放 ../test.
