Xebec 文档
==========

doc/
  README.txt                 本文件
  info/                      整体设计与进度
    README.txt               目录说明
    架构.txt                 分层/依赖 DAG
    结构.txt                 顶层目录 + 各层结构索引
    依赖.txt                 跨层依赖/测试/平台/第三方
    状态.txt                 总体进度/测试/风险/下一步
    设计备忘.txt             历史设计备忘
    core/                    core 层: README/结构/状态/依赖
    platform/                platform 层: README/结构
    drivers/                 drivers 层: README/结构
    servers/                 servers 层: README/结构
    scene/                   scene 层: README/结构
    editor/                  editor 层: README/结构
    modules/                 modules 层: README/结构
    thirdparty/              thirdparty 层: README/结构
    misc/                    misc 层: README/结构

  design/                    设计资料
    README.txt
    参考/                    跨层约定/外部参考
    core/                    core 专属: 未实现/不推荐
    (其他层有内容再建目录)

  test/                      测试代码与结果
    README.txt
    run.ps1 / run.sh
    unit/ bench/ stress/

规则
----
1. 总体进度/架构/依赖放 info/; 单层能力/状态放 info/<layer>/.
2. 具体设计、未实现方案、不推荐方案放 design/<layer>/.
3. 测试代码与结果放 test/; 结果跟源码同目录, README 说明口径.
4. 没有内容的层不建空目录; 先建 README 说明“未开始”.
5. 文档与代码冲突时以代码和最终设计为准, 并回头修正文档.
