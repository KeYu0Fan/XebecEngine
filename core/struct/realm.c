#include "realm.h"
#if COM_USE(CONFIG_STRUCT_REALM)


PORT_HIDE static struct realm_node* node_pop(struct realm* realm, struct realm_node* node)
{
	if (node->use_prev)
		node->use_prev->use_next = node->use_next;
	else if (realm->use_head == node)
		realm->use_head = realm->use_head->use_next;
	if (node->use_next)
		node->use_next->use_prev = node->use_prev;

	if (node->free_prev)
		node->free_prev->free_next = node->free_next;
	else if (realm->free_head == node)
	{
		realm->free_head = realm->free_head->free_next;
		if (realm->free_head)
			realm->free_head->free_prev = 0;
	}
	if (node->free_next)
		node->free_next->free_prev = node->free_prev;

	node->use_prev = 0;
	node->use_next = 0;
	node->free_prev = 0;
	node->free_next = 0;
	return node;
}

/* 初始化内存管理 将一段内存以更详细安全的方式管理 实际指向应当至少承载一个分配单位 */
PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t size, struct realm_stat* stat)
{
	size = (size + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	COM_RETURN(ptr == 0 || size == 0 || stat == 0 || cap < (sizeof(struct realm) + sizeof(struct realm_node) + size), 0);
	struct realm* realm = ptr;
	struct realm_node* node = (void*)((char*)ptr + sizeof(struct realm));
	qty_t newcap = cap - (sizeof(struct realm) + sizeof(struct realm_node));
	node->use_prev = 0;
	node->use_next = 0;
	node->free_prev = 0;
	node->free_next = 0;
	node->size = newcap;
	node->used = 0;

	realm->cap = cap;
	realm->size = size;
	realm->remain = newcap;
	realm->use_head = node;
	realm->free_head = node;
	realm->stat = stat;

	stat->node += 1;
	stat->free += newcap;
	return realm;
}

/* 分配内存 当因分配产生的空洞无法进行下一次有效分配时会一起分配 */
PORT_API void* realm_new(struct realm* realm, qty_t size)
{
	COM_RETURN(realm == 0, 0);
	if (size < realm->size)
		size = realm->size;
	else
		size = (size + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	void* ret = 0;
	struct realm_node* node = realm->free_head;
	qty_t remain = realm->remain;
	while (node && remain >= size)
	{
		if (node->size >= size)
		{
			if (node->size >= (size + sizeof(struct realm_node) + realm->size))
			{
				struct realm_node* newnode = (void*)((char*)node + size + sizeof(struct realm_node));
				qty_t newsize = node->size - size - sizeof(struct realm_node);
				node->size = size;
				newnode->size = newsize;
				newnode->used = 0;

				newnode->use_prev = node;
				newnode->use_next = node->use_next;
				if (node->use_next)
					node->use_next->use_prev = newnode;
				node->use_next = newnode;
				newnode->free_prev = node;
				newnode->free_next = node->free_next;
				if (node->free_next)
					node->free_next->free_prev = newnode;
				node->free_next = newnode;

				realm->remain -= sizeof(struct realm_node);
				realm->stat->free -= sizeof(struct realm_node);
				realm->stat->node += 1;
			}
			node->used = 1;
			ret = (void*)((char*)node + sizeof (struct realm_node));

			if (node->free_prev)
				node->free_prev->free_next = node->free_next;
			else if (realm->free_head == node)
			{
				realm->free_head = realm->free_head->free_next;
				if (realm->free_head)
					realm->free_head->free_prev = 0;
			}
			if (node->free_next)
				node->free_next->free_prev = node->free_prev;
			node->free_prev = 0;
			node->free_next = 0;

			realm->remain -= node->size;
			realm->stat->live += 1;
			realm->stat->used += node->size;
			realm->stat->free -= node->size;
			return ret;
		}
		remain -= node->size;
		node = node->free_next;
	}
	return ret;
}

/* 释放内存 */
PORT_API void realm_del(struct realm* realm, void* ptr)
{
	COM_RETURN(realm == 0 || ptr < (void*)((char*)realm + sizeof(struct realm)) || ptr >= (void*)((char*)realm + realm->cap), );
	struct realm_node* node = (void*)((char*)ptr - sizeof(struct realm_node));
	if (node->used)
	{
		node->used = 0;
		realm->remain += node->size;
		realm->stat->live -= 1;
		realm->stat->used -= node->size;
		realm->stat->free += node->size;

		if (node->use_next && node->use_next->used == 0)
		{
			node->size += node->use_next->size + sizeof(struct realm_node);

			realm->remain += sizeof(struct realm_node);
			realm->stat->node -= 1;
			realm->stat->free += sizeof(struct realm_node);
			node_pop(realm, node->use_next);
		}
		if (node->use_prev && node->use_prev->used == 0)
		{
			node = node->use_prev;
			node->size += node->use_next->size + sizeof(struct realm_node);

			realm->remain += sizeof(struct realm_node);
			realm->stat->node -= 1;
			realm->stat->free += sizeof(struct realm_node);
			node_pop(realm, node->use_next);
		}
		else
		{
			node->free_next = realm->free_head;
			if (realm->free_head)
				realm->free_head->free_prev = node;
			node->free_prev = 0;
			realm->free_head = node;
		}
	}
}

/* 获取总使用 */
PORT_API qty_t realm_used(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->stat->used;
}
/* 获取总空闲 */
PORT_API qty_t realm_free(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->stat->free;
}
/* 获取总节点数 */
PORT_API qty_t realm_node(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->stat->node;
}
/* 获取总存活数 */
PORT_API qty_t realm_live(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->stat->live;
}
/* 获取总大小 */
PORT_API qty_t realm_cap(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->cap;
}
/* 获取剩余可分配 */
PORT_API qty_t realm_remain(struct realm* realm)
{
	COM_RETURN(realm == 0, 0);
	return realm->remain;
}
/* 获取内存管理 realm 可能大小 */
PORT_API qty_t realm_size(qty_t size, qty_t count)
{
	size = (size + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	COM_RETURN(size == 0 || count == 0, 0);
	return sizeof(struct realm) + (sizeof(struct realm_node) + size) * count;
}


#else


PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t size, struct realm_stat* stat) { ; }
PORT_API void* realm_new(struct realm* realm, qty_t size) { ; }
PORT_API void realm_del(struct realm* realm, void* ptr) { ; }
PORT_API qty_t realm_used(struct realm* realm) { ; }
PORT_API qty_t realm_free(struct realm* realm) { ; }
PORT_API qty_t realm_node(struct realm* realm) { ; }
PORT_API qty_t realm_live(struct realm* realm) { ; }
PORT_API qty_t realm_cap(struct realm* realm) { ; }
PORT_API qty_t realm_remain(struct realm* realm) { ; }
PORT_API qty_t realm_size(qty_t size, qty_t count) { ; }


#endif
