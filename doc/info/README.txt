#info 文档#

##README##

#info 文档#

##README##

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
info/core.txt        核心层能力/边界/入口
info/platform.txt    平台层
info/drivers.txt     驱动层
info/servers.txt     服务层
info/scene.txt       场景层
info/editor.txt      编辑器层
info/modules.txt     可选模块
info/thirdparty.txt  第三方源码
info/misc.txt        杂项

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

##架构##

Xebec 架构
===========

定位
----
Xebec 是引擎库/工具层，宿主工程持有 main、窗口循环和资源目录。
本仓库不提供 main/ 与 assets/，只按层产出库，由宿主工程链接。

依赖 DAG
--------
editor
 |-- scene
 |    |-- servers
 |    |    |-- platform
 |    |    |    |-- drivers
 |    |    |    |    |-- thirdparty
 |    |    |    |    +-- core
 |    |    |    +-- core
 |    |    +-- core
 |    +-- core
 |-- servers
 |-- platform
 |-- drivers
 |-- core
 +-- thirdparty

modules -> core（按需依赖其他层）
assets  -> 宿主资源，不参与编译依赖

依赖规则
--------
1. 只能向下依赖，禁止向上 include：servers 不 include scene/editor，
   drivers 不 include platform/servers。
2. 同层尽量不互相依赖；scene 内部 2d/3d/gui 可互相使用。
3. drivers 不 include platform，只接收原生句柄（void* window），
   由 platform 负责窗口/事件，再把句柄交给 drivers 创建 surface/swapchain。
4. scene 虽然可以直接依赖 platform/drivers，但建议只经 servers 使用，
   避免换后端时牵动场景层。
5. modules 是旁挂层，通过注册函数挂入 servers/scene，不被主链反向依赖。
6. assets 运行时由 resmgr 加载，不进入编译依赖。

分层职责
--------
editor     编辑器/工具层：视口、层级、属性、资源浏览
scene      场景层：节点树、transform、资源、序列化、2d/3d/gui
servers    服务层：display/render/audio/physics 抽象、RID、帧调度
platform   平台层：OS、窗口、事件、DisplayServer、上下文装配
drivers    驱动层：Vulkan/D3D12、WASAPI/ALSA、输入设备
core       核心层：算法、容器、数学、内存、system
thirdparty 第三方源码
modules    可选模块：脚本、物理后端、图像格式等
assets     宿主资源（不在本仓库）

类型擦除与边界约定
------------------
公共头可以定义类型，但只能是无信息/擦除类型；平台类型只出现在实现侧。
参考 system 的现状：

  typedef void* system_handle_h;                  /* 句柄 */
  typedef void* (system_mutex_t)[COM_UNITS(64)];  /* 固定存储 */

三类形态：
1. 句柄：
     typedef void* gfx_device_h;        或  typedef u64_t platform_window_h;
   只承载地址/编号，实现侧转成 HWND / VkDevice / fd。
2. 固定存储：
     typedef void* (system_mutex_t)[COM_UNITS(64)];
   调用方可以按值嵌入结构体；大小按平台最大类型取整，实现侧强转。
3. 不透明结构：
     struct gfx_swapchain;  +  struct gfx_swapchain*;
   堆上分配，内部布局可随时变化。

约定：
- 命名：*_h 是句柄；*_t 是可按值存储的擦除类型；struct xxx 是不透明对象。
- 公共头不 include 平台 SDK，不出现 HWND / pthread_t / VkDevice 等类型。
- 平台 SDK 头只出现在 platform/<os>/、drivers/<backend>/ 的私有头或 .c 中。
- 固定存储用 COM_UNITS(n) 保证按 void* 向上取整；私有头对每个平台类型做
  COM_STATIC_ASSERT(sizeof(平台类型) <= sizeof(擦除类型))。
- 对齐单独检查：void* 数组的对齐是 8(x64)/4(x86)；若平台类型要求更高，
  需要对齐断言，或让存储类型带 max_align 成员。
- 强转集中在实现侧，不要散落到调用方。

示例：
  platform/platform.h       typedef void* platform_window_h;
  platform/windows/window.c HWND h = (HWND)window;
  drivers/gfx/gfx.h         typedef void* gfx_device_h;
  drivers/gfx/vulkan/device.c VkDevice d = (VkDevice)device;

接口放置规则
------------
1. 每层/子系统的主接口放在该层根目录：
     platform/platform.h        // 窗口/事件/能力/生命周期
     platform/types.h           // 擦除类型/POD
     drivers/gfx/gfx.h
     drivers/audio/audio.h
     drivers/input/input.h
     servers/<子系统>/<子系统>.h
2. 平台/后端实现放子目录，且不导出公共头：
     platform/windows/  platform/linux/  platform/android/ ...
     drivers/gfx/vulkan/  drivers/gfx/d3d12/  drivers/gfx/opengl/
     drivers/audio/wasapi/  drivers/audio/alsa/
     drivers/input/windows/  drivers/input/linux/
3. platform 不单设 window/ 子目录：窗口/事件类型直接放 platform.h 或 types.h；
   若将来平台 API 继续拆分，再引入子目录，并由根 platform.h 聚合。
4. 上层只 include 主接口头，不 include 子目录实现头。
5. 驱动后端的选择在构建期完成（一个 h 多个 c，只编一个）；运行期切换留给
   servers 的函数表。

构建目标
--------
core.lib
drivers.lib        <- core, thirdparty
platform.lib       <- drivers, core
servers.lib        <- platform, drivers, core
scene.lib          <- servers, platform, drivers, core
editor.lib/exe     <- 以上全部
modules/*.lib      <- core + 按需下层

每层对外只暴露 PORT_API 的接口与生命周期函数；层与层之间不直接链接
对方内部的 static 符号。先静态库，出现插件/编辑器需求后再切 DLL。

初始化顺序（宿主）
------------------
core_init
platform_init
gfx_init
servers_init
scene_init
[modules 注册]
(宿主主循环)
scene_term
servers_term
gfx_term
platform_term
core_term

主循环与线程
------------
1. 主循环由宿主驱动，Xebec 不提供 main。
2. Xebec 提供单步 API：display_poll_event、render_frame_begin/end。
3. 渲染线程模型在 servers/render 内部决定，宿主不直接操作驱动线程。

模块注册
--------
modules/<name>/register.c 导出 module_<name>_register()；
由宿主或 xebec_init 按配置调用。模块只依赖 core 与所需下层。

资源
----
宿主通过 resmgr 设置资源根路径与加载器；assets 不参与编译依赖。

推进顺序
--------
M0  core 可用基线（math/struct/system/format/error/ini/diag）— 已完成
M1  drivers/gfx 离屏（Vulkan instance/device/命令/管线）
M2  platform/win32 窗口与事件；drivers 交换链接入
M3  servers/display + servers/render（RID、draw list、三角形）
M4  drivers/input、drivers/audio + servers 对应服务
M5  scene（节点树、transform、资源、场景加载）
M6  editor 库层
M7  modules（脚本、物理、图像格式）

相关文档
--------
结构.txt            顶层目录与各层结构索引
架构.txt            本文件：分层、依赖、构建与初始化约束
README.txt          info 目录说明与各层文档入口
<layer>/README.txt  各层能力/边界/状态
../design/参考/godot结构.txt  Godot 结构参考

##结构##

Xebec 目录结构
==============

顶层
----
core
doc
drivers
editor
misc
modules
platform
scene
servers
thirdparty

各层结构
--------
info/core.txt        核心层目录与文件
info/drivers.txt     驱动层
info/editor.txt      编辑器层
info/misc.txt        杂项
info/modules.txt     可选模块
info/platform.txt    平台层
info/scene.txt       场景层
info/servers.txt     服务层
info/thirdparty.txt  第三方源码

doc 是文档自身, 不是运行时层; 结构见 ../README.txt.

按层阅读
--------
每层的能力/状态见同目录 README.txt;
跨层依赖见 依赖.txt; 分层规则见 架构.txt.

##依赖##

依赖关系
========

core 内部
--------
见 info/core.txt.

跨层原则
--------
只能向下依赖; 具体分层规则见 架构.txt.
platform/drivers/servers/scene/editor/modules 尚未开始, 依赖待定.

测试
----
math      仅 math 头文件
format    core/format.c + core/mem.c
struct    core/struct/*(除 realm) + core/mem.c + core/algo/sort.c
system    core/system/*.c
as/ini    core/as/ini.c + core/error.c + core/struct/{arena,string}.c + core/mem.c
diag      core/diag/{relay,log,debug}.c + core/format.c + core/struct/{string,buffer}.c
          + core/mory/mory.c + core/mem.c + core/system/*.c

平台
----
Windows: MSVC, 链接 advapi32/user32/ws2_32(部分源文件带 pragma)
Linux:   gcc, 需要 build-essential 与 libcap-dev,
         链接 -pthread -ldl -lm -lcap

第三方
------
暂无. 若 JSON 采用 cJSON/yyjson, 放 thirdparty/ 下, 只在 core/as/json.c 内引用.

##状态##

Xebec 项目状态
===============
更新: 2026-12-07

结论
----
core 主体完成; as/ini 完成(不含转义), as/json 为空壳; error 已独立;
diag relay 完成, log/debug 基础完成; mory 骨架, resmgr 空壳.
测试覆盖 math/format/as/struct/system/relay/log/debug; Windows/Linux 全 PASS.

层级状态
--------
core        可用基线: math/struct/system/format/error/ini;
            diag relay/log/debug; mory 骨架, resmgr 空壳.
            详见 info/core.txt、info/core.txt、info/core.txt.
platform    未开始: OS/窗口/事件/DisplayServer/上下文装配.
drivers     未开始: Vulkan/D3D12、WASAPI/ALSA、输入设备.
servers     未开始: display/render/audio/physics 抽象、RID、帧调度.
scene       未开始: 节点树、transform、资源、序列化、2d/3d/gui.
editor      未开始: 视口、层级、属性、资源浏览.
modules     未开始: 脚本、物理后端、图像格式等旁挂模块.
thirdparty  暂无; JSON 若接 cJSON/yyjson 放这里.
misc        未开始.
doc         文档自身: 顶层 README + info/design/test.

测试状态
--------
Windows: math/format/as/struct/system/relay/log/debug(含 crash 子进程) 全 PASS, 无警告
Linux:   Ubuntu 7.0 x86_64 / gcc 15.2: math/format/as/struct/system/relay/log/debug 全 PASS
as/ini:  doc/test/unit/core/as/test.c, 已接入 run.ps1/run.sh
error:   通过 as 测试链接
realm:   未测试

未整合
------
1. json 未开始, 方案未定(自研 / cJSON / yyjson)
2. realm 有实现但未接入测试
3. mory 是 malloc 注入壳, resmgr 空壳

已知风险
--------
1. ini 没有转义; save 已拒绝 value 含 \r\n, key 含 =/\r\n,
   section 名含 ]/\r\n, 但需在文档中写明.
2. ini_safe 的边界测试仍少(空行、缺 ']'、CRLF), 目前只覆盖保存往返.
3. JSON 若接第三方库, 需要决定内存所有权(arena 还是库自管 + json_free).
4. realm 未测试, 不能算完成.

下一步
------
1. 决定 JSON: 先做只读包装(cJSON/yyjson)还是暂缓;
2. 补 ini_safe 边界测试;
3. 再考虑 realm / mory / resmgr;
4. 定义 diag 与各层接口;
5. relay 双 buffer 零拷贝暂缓, 等 sink 线程化/profile 后再评估.
