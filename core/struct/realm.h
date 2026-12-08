#ifndef STRUCT_REALM_H
/* 
* 内存管理 realm
* !!!!!!!!!!!!!!!!!当前模块无法正常使用
*/
#define STRUCT_REALM_H
#include "core/platform.h"
#include "core/eximport.h"
#include "core/typedef.h"
#include "core/comdef.h"
EXTERN_C_BEGIN


/* 内存管理 嵌入式节点 */
struct realm_node
{
	/* 上一个 */
	struct realm_node* use_prev;
	/* 下一个 */
	struct realm_node* use_next;
	/* 上一个空闲 */
	struct realm_node* free_prev;
	/* 下一个空闲 */
	struct realm_node* free_next;
	/* realm */
	struct realm* realm;
	/* 大小 */
	qty_t size;
	/* 是否使用 */
	qty_t used;
};
/* 内存管理 realm */
struct realm
{
	/* 容量 */
	qty_t cap;
	/* 起步分配 */
	qty_t elem;
	/* 剩余 */
	qty_t remain;
	/* 实际指向头节点 */
	struct realm_node* use_head;
	/* 实际指向空闲节点 */
	struct realm_node* free_head;
	/* 实际指向 */
	char* data;
};

/* 初始化内存管理 将一段内存以更详细安全的方式管理 实际指向应当至少承载一个分配单位 */
PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t elem);
/* 当采用柔性数组特性时不应使用当前函数 当传递old时获取旧指针 */
PORT_API bool_t realm_ext(struct realm* realm, void** old, void* ptr, qty_t cap);

/* 分配内存 当因分配产生的空洞无法进行下一次有效分配时会一起分配 */
PORT_API void* realm_new(struct realm* realm, qty_t size);
/* 释放内存 */
PORT_API void realm_del(void* ptr);

/* 获取总大小 */
PORT_API qty_t realm_cap(struct realm* realm);
/* 获取剩余可分配 */
PORT_API qty_t realm_remain(struct realm* realm);
/* 获取内存管理 realm 可能大小 无头 */
PORT_API qty_t realm_size(qty_t elem, qty_t count);


EXTERN_C_END
#endif