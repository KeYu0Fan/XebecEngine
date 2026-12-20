#ifndef STRUCT_REALM_H
/* 
 * 内存管理 realm
 * stat属于指针 视为全局性质 原有值视为有效值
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
	/* 大小 */
	qty_t size;
	/* 是否使用 */
	qty_t used;
};
/* 内存管理 统计 */
struct realm_stat
{
	/* 当前使用字节数 */
	qty_t used;
	/* 当前空闲字节数 */
	qty_t free;
	/* 总节点数 */
	qty_t node;
	/* 总存活数 */
	qty_t live;
};
/* 内存管理 realm */
struct realm
{
	/* 容量 */
	qty_t cap;
	/* 起步分配 */
	qty_t size;
	/* 剩余 */
	qty_t remain;
	/* 实际指向头节点 */
	struct realm_node* use_head;
	/* 实际指向空闲节点 */
	struct realm_node* free_head;
	/* 信息统计指向 */
	struct realm_stat* stat;
};

/* 初始化内存管理 将一段内存以更详细安全的方式管理 实际指向应当至少承载一个分配单位 */
PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t size, struct realm_stat* stat);

/* 分配内存 当因分配产生的空洞无法进行下一次有效分配时会一起分配 */
PORT_API void* realm_new(struct realm* realm, qty_t size);
/* 释放内存 */
PORT_API void realm_del(struct realm* realm, void* ptr);

/* 获取总使用 */
PORT_API qty_t realm_used(struct realm* realm);
/* 获取总空闲 */
PORT_API qty_t realm_free(struct realm* realm);
/* 获取总节点数 */
PORT_API qty_t realm_node(struct realm* realm);
/* 获取总存活数 */
PORT_API qty_t realm_live(struct realm* realm);
/* 获取总大小 */
PORT_API qty_t realm_cap(struct realm* realm);
/* 获取剩余可分配 */
PORT_API qty_t realm_remain(struct realm* realm);
/* 获取内存管理 realm 可能大小 */
PORT_API qty_t realm_size(qty_t size, qty_t count);


EXTERN_C_END
#endif