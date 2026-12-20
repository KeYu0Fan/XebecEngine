#ifndef GFX_GFX_H
/* 图形 */
#define GFX_GFX_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
#include "core/struct/struct.h"
EXTERN_C_BEGIN

/* 图形虚拟设备 */
typedef void* drivers_gfx_device_t;
/* 图形信息 */
typedef void* drivers_gfx_stat_t;
/* 图形操作 */
typedef void* drivers_gfx_queue_t;
typedef void* drivers_gfx_pipeline_t;
typedef void* drivers_gfx_shader_t;
typedef void* drivers_gfx_cmder_t;
/* 窗口 */
typedef void* drivers_gfx_screen_t;
typedef void* drivers_gfx_surface_t;
typedef void* drivers_gfx_swapchain_t;
/* 图形资源 */
typedef void* drivers_gfx_buffer_t;
typedef void* drivers_gfx_view_t;

/* 创建图形逻辑设备 */
PORT_API drivers_gfx_device_t drivers_gfx_device_cre(void);
/* 销毁图形逻辑设备 */
PORT_API void drivers_gfx_device_des(drivers_gfx_device_t fp);
/* 查询图形逻辑设备信息 */
PORT_API bool_t drivers_gfx_device_has(drivers_gfx_device_t fp, drivers_gfx_stat_t stat);


/* 创建图形队列 */
PORT_API drivers_gfx_queue_t drivers_gfx_queue_cre(void);
/* 销毁图形队列 */
PORT_API void drivers_gfx_queue_des(drivers_gfx_queue_t fp);
/* 提交图形队列 */
PORT_API bool_t drivers_gfx_queue_submit(drivers_gfx_queue_t fp);
/* 创建图形命令缓冲区 */
PORT_API drivers_gfx_cmder_t drivers_gfx_cmder_cre(void);
/* 销毁图形命令缓冲区 */
PORT_API void drivers_gfx_cmder_des(drivers_gfx_cmder_t fp);


/* 创建图形管线 */
PORT_API drivers_gfx_pipeline_t drivers_gfx_pipeline_cre(void);
/* 销毁图形管线 */
PORT_API void drivers_gfx_pipeline_des(drivers_gfx_pipeline_t fp);
/* 创建图形着色器 */
PORT_API drivers_gfx_shader_t drivers_gfx_shader_cre(void);
/* 销毁图形着色器 */
PORT_API void drivers_gfx_shader_des(drivers_gfx_shader_t fp);


/* 创建图形窗口 */
PORT_API drivers_gfx_screen_t drivers_gfx_screen_cre(void* window, drivers_gfx_surface_t surface, drivers_gfx_swapchain_t swapchain);
/* 销毁图形窗口 */
PORT_API void drivers_gfx_screen_des(drivers_gfx_screen_t fp);
/* 创建表面 */
PORT_API drivers_gfx_surface_t drivers_gfx_surface_cre(void);
/* 销毁表面 */
PORT_API void drivers_gfx_surface_des(drivers_gfx_surface_t fp);
/* 创建交换链 */
PORT_API drivers_gfx_swapchain_t drivers_gfx_swapchain_cre(void);
/* 销毁交换链 */
PORT_API void drivers_gfx_swapchain_des(drivers_gfx_swapchain_t fp);


/* 创建图形视图 */
PORT_API drivers_gfx_view_t* drivers_gfx_view_cre(void);
/* 销毁图形视图 */
PORT_API void drivers_gfx_view_des(drivers_gfx_view_t fp);
/* 创建图形缓冲区 */
PORT_API drivers_gfx_buffer_t* drivers_gfx_buffer_cre(void);
/* 销毁图形缓冲区 */
PORT_API void drivers_gfx_buffer_des(drivers_gfx_buffer_t fp);

/*
device
shader ← pipeline ← cmder ← queue

原语:
device 设备

`command`（命令）
{
pool需要隐藏，因为vk显式以前内部，这里要句柄和大小和设置，返回句柄，这样在vk就是实际的创建pool，在opengl等就是转交给上下文句柄处理，在外部看来我确实创建并且有效

}
'queue'提交队列
`pipeline`（管线）
`shader`（着色器）

‘view’视图'
`Buffer`（缓冲区）

原语封装:
`screen`（屏幕）{ window窗口\surface表面\swapchain交换链 }


暂定:

暂定(同步，还不知道怎么封装):
`fence`（围栏）
barrier 状态同步
semaphore gpu同步

暂定（非原语，但有重要的东西，所以需要需要封装，但这会导致gfx很乱，或许需要写文档了）:
 `render`（渲染）
`sampler`（采样器）
`uniform`（统一变量）数据用途/绑定内容
`vertex`（顶点）
`Texture`（纹理）
‘binding’ 数据块，感觉更像struct bin这样的概念用来承载其他

format 格式化
index 索引

`Primitive`（图元）
`Timers`（计时器）/`timestamp`（时间戳）
godot:
`raytracing`（光线追踪）
`swap`（交换）


层	        是什么                  	你表里的对应
设备	    适配器、逻辑设备、队列族	device
资源	    有内存和生命周期的对象	    Buffer、Texture、Sampler、Shader、Pipeline、QuerySet
资源描述	怎么解释和访问资源	        format、view、subresource、usage
绑定	    资源如何暴露给              shader	binding、bind group、layout、uniform
命令	    让 GPU 做什么	            command、draw、dispatch、copy、pass
提交	    把命令交给   GPU	        queue、submit
同步	    依赖关系与内存可见性    	barrier、semaphore、fence
呈现	    上屏	                    screen、swapchain、present
查询/计时	测量 GPU	                Timers、timestamp
枚举/状态	参数	                    Primitive、index、format
1. device 逻辑设备，是创建资源和提交命令的入口。它上面还有 adapter / physical device，下面有 queue / queue family。WebGPU 是 GPUAdapter → GPUDevice，Vulkan 是 physical device → logical device，
Godot 的 RenderingDevice 是引擎封装。这条你理解没问题。

2. Buffer / Texture / Sampler 这三个是资源，但性质不同：

Buffer 是线性内存，有大小、usage、内存类型；
Texture 有维度、格式、mip、layer、采样数、usage，不是“图片文件”；
Sampler 是采样状态（过滤、寻址、各向异性、比较），现代 API 里通常和 Texture 分离，不是“采样的数据”。
3. shader / pipeline Shader 是程序/模块；Pipeline 是编译好的、不可变的状态对象，包含 shader 阶段、固定功能状态和 pipeline layout。单独一个 shader 不能画东西；pipeline 也不等于“GPU 的物理管线”。
你写“管线”没错，但要补上“管线状态对象”这个含义。

4. uniform 它是一个 shader 中只读数据的用途，不是资源对象本身。准确拆开是：

uniform variable：shader 里的变量；
uniform buffer：承载数据的资源；
binding：它暴露给 shader 的槽位。
所以“数据用途/绑定内容”方向对，但把 uniform 当成一个独立可分配对象就不对。另外别忽略对齐和布局规则（std140/std430、动态偏移等）。

5. vertex / index / format

vertex 是顶点数据元素，不是对象；实际资源是 vertex buffer，另有 vertex format、stride；
index 在你列的 draw/primitive 附近，应该指 index buffer 里的整数，用来引用顶点，有 uint16 / uint32 的 index format；index 也用于 binding index 等，单独写“索引”太泛；
format 是格式，不是“格式化”这个动作。它描述数据怎么解释：texture format 还分 sRGB、压缩、归一化、depth/stencil；vertex format 和 vertex buffer stride 是两回事；index format 又是另一回事。
6. compute / render 都不是资源类型，而是执行域/阶段。compute = compute shader + dispatch + storage 资源，通常没有 render target；render = render pass + draw + attachments。render pass 是命令
组织单位，pipeline 是状态对象，这两个不要混。如果 com 是 compute，把 render 放在它下面尤其不对。

7. screen / swap 在 device API 里没有 screen 这个对象，对应的是 surface / swapchain / backbuffer / present；screen-space 是坐标空间。swap 也不是一个标准对象，标准说法是：

swap buffers：呈现的动作；
swapchain：交换链，一组用于 present 的 image，涉及 acquire/present、vsync、present mode。
Godot 把这块封装在显示/渲染后端里，所以你在 Godot 层看到 swap 时，要确认它到底指哪一层，不要当成通用 gfx 对象。

8. binding 这是问题最大的几条之一。binding 是槽位/关联关系，不是数据块。真正像你说的“struct 一样打包多个资源”的是：

WebGPU：GPUBindGroup；
Vulkan：VkDescriptorSet；
D3D12：descriptor table / root signature；
Godot：uniform set。
bind group layout 定义有哪些 binding、类型是什么；binding 是其中一个 entry；descriptor 是实际描述数据。你说的“struct bin”如果指打包结构，那更接近 bind group / descriptor set，不是 binding。

9. view 资源视图（resource view），是带类型、格式、子资源范围的访问窗口，不是相机 view，也不是视口 viewport。Texture view 可以改格式、mip/layer 范围、swizzle；D3D12 的 SRV/UAV/RTV/DSV 都是
view；Vulkan/WebGPU 有 image/buffer view。View 本身不拥有内存。

10. command / queue Command 是泛称，实际 API 对象是 command encoder / command buffer / command list。流程是：

录制（record）→ 提交（submit）→ GPU 异步执行

Queue 是提交队列，不是“所有操作积累起来等待上传”的地方；上传通常是 staging buffer + copy，或者 writeBuffer/writeTexture，并不是 queue 自己攒数据。Queue 也不是“数据和命令的混合体”：queue
是控制/提交对象，command buffer 里是命令和对资源的引用，数据在资源里。

顺序上：同一个 queue 的提交按提交顺序开始；command buffer 内命令按记录顺序，但读写冒险仍然要 barrier；跨 queue 要 semaphore。

“现代 API 应该暴露 queue，而不是依赖巨大线程帮助”这个判断也偏了。现代显式 API 确实暴露 command buffer、queue、同步，目的是控制力和可预测性，并支持多线程录制；
但驱动内部仍然大量使用线程。“不依赖线程”不是现代 API 的核心动机。而且现代 API 也分层次：Vulkan/D3D12 很显式，WebGPU 只暴露单队列且隐藏 barrier/semaphore，Godot 更封装。所谓“2026 的现代”并不等于全部暴露。

11. barrier 不是简单的“状态同步”。它解决的是 hazard（读后写、写后读、写后写），保证执行顺序和内存可见性。

D3D12 的 resource barrier 确实主要做资源状态转换（如 RT→SRV），UAV barrier 排序无序访问；
Vulkan 的 pipeline barrier 要显式指定 src/dst stage 和 access mask，也可以做 image layout transition。
所以“状态同步”在 D3D12 语境下算部分正确，但范围太窄。Barrier 在命令流内部，不阻塞 CPU，也不是队列间同步。

12. semaphore / fence 这俩要按作用域区分：

barrier：命令流内部的 GPU 操作排序/可见性；
semaphore：队列/提交之间的 GPU 侧同步，Vulkan 里在 submit 时 wait/signal，有 binary 和 timeline 两种；D3D12 没有独立 semaphore，用 fence 兼做队列同步；WebGPU 不暴露；
fence：在 Vulkan 里主要是 GPU→CPU 的完成通知，GPU 完成时 signal，CPU wait，用来判断资源能否复用、回读、释放；fence 不是命令流内部的排序屏障。
你写“semaphore gpu同步”方向没错，但太宽了；它管的是队列之间，不是所有 GPU 同步。而且不同 API 分工不同：D3D12 的 fence 同时承担队列同步和 CPU 等待，Metal 用 event，Godot 又做了封装。

13. draw / Primitive draw 是动作/命令；draw call 是 CPU 提交一次绘制的单位，不是 GPU 对象。Primitive 译成“图元”没问题，但在 API 里通常指 primitive topology（点/线/三角形、list/strip），
是 pipeline 的固定状态；图元装配是一个阶段。Draw 还分 indexed、instanced、indirect。

14. Timers / timestamp timestamp 是 GPU 时间戳查询：query pool/set + 命令写入 + resolve/copy 读出；测的是 GPU 时钟，不是墙钟，有量化、对齐和可用性限制。WebGPU 的 timestamp-query 还是可选
feature，部分环境会禁用。你说的 Timers 如果是 CPU 计时器，那是另一回事；GPU 侧准确说法是 timestamp query / GPU timer query。

15. raytracing 这是通用概念，不是 Godot 专属。它包含 BLAS/TLAS 加速结构、RT pipeline、shader binding table、raygen/miss/hit shader；DXR、Vulkan RT、Metal 各有 API。Godot 对硬件光追的暴露
程度取决于版本和后端，而且引擎里的 screen-space GI/SSR 等近似技术不能都算硬件 RT。
 

`api`（API）
`barrier`（屏障）
`begin`（开始）
`segment`（段）
`blas`（底层加速结构）
`build`（构建）
`create`（创建）
`capture`（捕获）
`captured`（已捕获）


| `AccelerationStructureID` | 加速结构不透明 ID。 |
| `BufferID` | buffer 不透明 ID。 |
| `CommandBufferID` | 命令缓冲不透明 ID。 |
| `CommandPoolID` | 命令池不透明 ID。 |
| `CommandQueueFamilyID` | 队列族 ID。 |
| `CommandQueueFamilyBits` | 队列族能力位标志。 |
| `CommandQueueID` | 命令队列不透明 ID。 |
| `FenceID` | fence 同步对象 ID。 |
| `FramebufferID` | framebuffer ID。 |
| `PipelineID` | render pipeline ID。 |
| `QueryPoolID` | 查询 / 时间戳池 ID。 |
| `RaytracingPipelineID` | 光线追踪管线 ID。 |
| `RenderPassID` | render pass ID。 |
| `SamplerID` | sampler ID。 |
| `SemaphoreID` | semaphore 同步对象 ID。 |
| `ShaderID` | shader ID。 |
| `SurfaceID` | 窗口 surface ID。 |
| `SwapChainID` | swapchain ID。 |
| `TextureID` | texture ID。 |
| `UniformSetID` | uniform / descriptor set ID。 |
| `VertexFormatID` | 顶点格式 ID。 |

| `TArray` | UE 动态数组容器。 |
| `TArrayView` | 非拥有数组视图；指向一段数组，不负责生命周期。 |
| `TConstArrayView` | `TArrayView` 的只读版本。 |
| `FColor` | 8 位/整数通道颜色表示。 |
| `FFloat16Color` | 半精度浮点颜色。 |
| `FLinearColor` | 线性空间浮点 RGBA 颜色。 |
| `FIntPoint` | 二维整数点。 |
| `FIntRect` | 二维整数矩形。 |
| `FName` | 引擎内部字符串名字；用于标识/比较，不是普通字符串。 |
| `FString` | 引擎动态字符串。 |
| `FSHAHash` | SHA 哈希值结构。 |
| `FThreadSafeCounter` | 线程安全计数器/原子计数器。 |
| `FGraphEventRef` | 任务图事件引用；用于异步任务依赖。 |
| `FViewportBounds` | 视口边界/矩形参数。 |
| `FUpdateTextureRegion2D` | 2D 纹理更新区域描述。 |
| `FUpdateTextureRegion3D` | 3D 纹理更新区域描述。 |
| `FUpdateTexture3DData` | 3D 纹理更新数据/描述。 |
| `FReadSurfaceDataFlags` | 读取 surface 数据时的标志。 |
| `FTextureMemoryStats` | 纹理内存统计。 |
| `FDisplayInformationArray` | 显示器信息数组。 |
| `FScreenResolutionArray` | 屏幕分辨率数组。 |
| `FVertexDeclarationElementList` | 顶点声明元素列表。 |

---

## 三、RHI 接口与命令对象

| 词 | 解释 |
|---|---|
| `FDynamicRHI` | 动态 RHI 接口基类；各图形后端实现它。 |
| `IRHICommandContext` | RHI 命令上下文接口；负责把命令翻译到后端。 |
| `IRHIComputeContext` | 计算命令上下文接口。 |
| `IRHIPlatformCommandList` | 平台命令列表接口。 |
| `IRHITransientResourceAllocator` | 瞬时资源分配器接口。 |
| `FRHICommandListBase` | RHI 命令列表基类。 |
| `FRHICommandListImmediate` | 立即 RHI 命令列表；当前渲染线程使用。 |

---

## 四、RHI 资源、描述与管线

| 词 | 解释 |
|---|---|
| `FRHIBuffer` | RHI buffer 资源基类。 |
| `FRHIBufferDesc` | buffer 描述（大小、用途、初始状态等）。 |
| `FRHIBufferRange` | buffer 的一段范围（偏移 + 大小）。 |
| `FRHICalcTextureSizeResult` | 计算纹理尺寸后的结果结构。 |
| `FRHIFlipDetails` | 呈现/flip 细节信息。 |
| `FRHIGPUFence` | GPU fence 同步对象。 |
| `FRHIGPUMask` | GPU 位掩码（多 GPU 场景）。 |
| `FRHIRenderQuery` | GPU 查询对象（occlusion/timestamp 等）。 |
| `FRHIResourceCreateInfo` | RHI 资源创建附加信息/描述。 |
| `FRHIShaderLibraryRef` | shader library 引用。 |
| `FRHIStagingBuffer` | staging buffer，用于 CPU/GPU 上传下载。 |
| `FRHITexture` | 纹理基类。 |
| `FRHITexture2D` | 2D 纹理。 |
| `FRHITexture2DArray` | 2D 纹理数组。 |
| `FRHITexture3D` | 3D 纹理。 |
| `FRHITextureCreateDesc` | 纹理创建描述。 |
| `FRHITextureCube` | cubemap 纹理。 |
| `FRHITextureDesc` | 纹理描述基类。 |
| `FRHITextureReference` | 纹理引用对象。 |
| `FRHITransition` | 资源状态转换描述。 |
| `FRHITransitionCreateInfo` | 创建资源 transition 的参数。 |
| `FRHIUniformBuffer` | uniform buffer 资源。 |
| `FRHIUniformBufferLayout` | uniform buffer 布局。 |
| `FRHIUnorderedAccessView` | 无序访问视图。 |
| `FRHIVertexDeclaration` | 顶点声明对象。 |
| `FRHIViewableResource` | 可创建视图的资源基类。 |
| `FRHIViewDesc` | 视图描述（SRV/UAV/RTV/DSV）。 |
| `FRHIViewport` | viewport/swapchain 相关对象。 |
| `FRHIGraphicsPipelineState` | 图形管线状态对象。 |
| `FRHIGraphicsShader` | 图形 shader 基类。 |
| `FRHIComputeShader` | compute shader。 |
| `FRHIGeometryShader` | geometry shader。 |
| `FRHIPixelShader` | pixel/fragment shader。 |
| `FRHIVertexShader` | vertex shader。 |
| `FRHIRayTracingGeometry` | 光线追踪几何对象。 |
| `FRHIRayTracingPipelineState` | 光线追踪管线状态。 |
| `FRHIRayTracingScene` | 光线追踪场景。 |
| `FRHIRayTracingShader` | 光线追踪 shader。 |
| `FRHIRenderPassInfo` | render pass 描述。 |
| `FRHICopyTextureInfo` | 纹理拷贝描述。 |
| `FRHITimestampCalibrationQuery` | 时间戳校准查询对象。 |
| `FRHIBatchedShaderParameters` | 批量 shader 参数。 |
| `FRHIShaderParameter` | 单个 shader 参数。 |
| `FRHIShaderParameterResource` | shader 参数引用的资源。 |
| `FRHIShaderParameterUnbind` | 解除 shader 参数绑定。 |
| `FRHIPipelineBinaryLibrary` | 管线二进制库/缓存。 |

---

## 五、RHI 引用类型

`RHIRef` 后缀表示引用计数 RHI 句柄，不是裸 C 指针。

| 词 | 解释 |
|---|---|
| `FAmplificationShaderRHIRef` | amplification shader（mesh pipeline 阶段）引用。 |
| `FBlendStateRHIRef` | 混合状态引用。 |
| `FBoundShaderStateRHIRef` | 组合 shader 状态引用。 |
| `FBufferRHIRef` | buffer 引用。 |
| `FComputePipelineStateRHIRef` | 计算管线状态引用。 |
| `FComputeShaderRHIRef` | compute shader 引用。 |
| `FDepthStencilStateRHIRef` | 深度/模板状态引用。 |
| `FGeometryShaderRHIRef` | geometry shader 引用。 |
| `FGPUFenceRHIRef` | GPU fence 引用。 |
| `FGraphicsPipelineStateRHIRef` | 图形管线状态引用。 |
| `FMeshShaderRHIRef` | mesh shader 引用。 |
| `FPixelShaderRHIRef` | pixel shader 引用。 |
| `FRasterizerStateRHIRef` | 光栅化状态引用。 |
| `FRenderQueryPoolRHIRef` | render query pool 引用。 |
| `FRenderQueryRHIRef` | render query 引用。 |
| `FSamplerStateRHIRef` | sampler 状态引用。 |
| `FShaderBundleRHIRef` | shader bundle 引用。 |
| `FShaderResourceViewRHIRef` | SRV 引用。 |
| `FStagingBufferRHIRef` | staging buffer 引用。 |
| `FTexture2DRHIRef` | 2D 纹理引用。 |
| `FTextureReferenceRHIRef` | 纹理引用对象引用。 |
| `FTextureRHIRef` | 纹理引用。 |
| `FUniformBufferRHIRef` | uniform buffer 引用。 |
| `FUnorderedAccessViewRHIRef` | UAV 引用。 |
| `FVertexDeclarationRHIRef` | 顶点声明引用。 |
| `FVertexShaderRHIRef` | vertex shader 引用。 |
| `FViewportRHIRef` | viewport 引用。 |

*/


EXTERN_C_END
#endif