platform 平台层
================
定位: OS/窗口/事件/DisplayServer/上下文装配; 把原生句柄交给 drivers.

职责
----
- 窗口、事件循环、显示服务抽象;
- 平台初始化/关闭, 原生句柄包装;
- 不直接 include drivers/servers/scene/editor.

当前状态
--------
platform.h 已起草; 平台实现未开始. 目录结构见 结构.txt.

设计入口
--------
分层规则见 ../架构.txt; 当前窗口/事件理解见 ../../design/platform/窗口.txt.
