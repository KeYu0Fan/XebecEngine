servers 服务层
===============
定位: display/render/audio/physics 等抽象, RID 与帧调度.

职责
----
- 向 scene 提供稳定接口, 隐藏 drivers 后端;
- 管理 RID/资源句柄和每帧步进;
- 不直接依赖 scene/editor.

当前状态
--------
未开始. 目录结构见 结构.txt.
