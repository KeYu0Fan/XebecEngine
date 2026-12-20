#ifndef PLATFORM_PLATFORM_H
/* 平台 */
#define PLATFORM_PLATFORM_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN


struct platform_window
{
	void* ptr;
};

/* 初始化平台 */
PORT_API bool_t platform_init(void);
/* 退出平台 */
PORT_API void platform_shutdown(void);

/* 创建平台窗口 */
PORT_API struct platform_window* platform_window_cre(const char* title, qty_t width, qty_t height, qty_t flags);
/* 销毁平台窗口 */
PORT_API void platform_window_des(struct platform_window* window);

/* 设置窗口可见性 */
PORT_API void platform_window_show(struct platform_window* window, bool_t show);
/* 设置窗口新大小 */
PORT_API void platform_window_resize(struct platform_window* window, qty_t width, qty_t height);
/* 查询事件 */
PORT_API bool_t platform_window_poll_event(struct platform_window* window, struct platform_event* event);
/* 获取原始句柄 */
PORT_API void* platform_window_native(struct platform_window* window, qty_t handle_type);


EXTERN_C_END
#endif