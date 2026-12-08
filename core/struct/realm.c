#include "realm.h"
#if COM_USE(CONFIG_STRUCT_REALM)


PORT_HIDE static struct realm_node* realm_node(struct realm* realm, void* ptr, qty_t size)
{
	struct realm_node* node = ptr;
	node->use_prev = 0;
	node->use_next = 0;
	node->free_prev = 0;
	node->free_next = 0;
	node->realm = realm;
	node->size = size;
	node->used = 0;
	return node;
}
PORT_HIDE static struct realm_node* realm_tok(struct realm_node* node, qty_t size)
{
	struct realm_node* n2 = (struct realm_node*)((char*)node + node->size - (sizeof(struct realm_node) + size));
	node->size -= (sizeof(struct realm_node) + size);
	n2->use_prev = node;
	if (node->use_next)
	{
		n2->use_next = node->use_next;
		node->use_next->use_prev = n2;
	}
	else
		n2->use_next = 0;
	node->use_next = n2;

	n2->free_prev = node;
	if (node->free_next)
	{
		n2->free_next = node->free_next;
		node->free_next->free_prev = n2;
	}
	else
		n2->free_next = 0;
	node->free_next = n2;

	n2->realm = node->realm;
	n2->size = size;
	n2->used = 0;
	return n2;
}
PORT_HIDE static struct realm_node* realm_cat(struct realm_node* n1, struct realm_node* n2)
{
	if (n1)
		n1->use_next = n2->use_next;
	if (n2->use_next)
		n2->use_next->use_prev = n1;
	if (n1)
		n1->free_next = n2->free_next;
	if (n2->free_next)
		n2->free_next->free_prev = n1;
	n1->size += (sizeof(struct realm_node) + n2->size);
	return n1;
}

/* 初始化内存管理 将一段内存以更详细安全的方式管理 实际指向应当至少承载一个分配单位 */
PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t elem)
{
	elem = (elem + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	COM_RETURN(ptr == 0 || elem == 0, 0);
	if (cap && cap < (sizeof(struct realm_node) + elem)) return 0;
	struct realm* realm = ptr;
	realm->cap = cap;
	realm->elem = elem;
	realm->remain = 0;
	realm->use_head = 0;
	realm->free_head = 0;
	realm->data = 0;
	if (cap)
	{
		char* data = (char*)ptr + sizeof(struct realm);
		qty_t size = cap - sizeof(struct realm_node);
		struct realm_node* node = realm_node(realm, (struct realm_node*)data, size);
		realm->data = data;
		realm->remain = size;
		realm->use_head = node;
		realm->free_head = node;
	}
	return realm;
}
/* 当采用柔性数组特性时不应使用当前函数 当传递old时获取旧指针 */
PORT_API bool_t realm_ext(struct realm* realm, void** old, void* ptr, qty_t cap)
{
	COM_RETURN(realm == 0 || ptr == 0 || cap < (sizeof(struct realm_node) + realm->elem), 0);
	qty_t size = cap - sizeof(struct realm_node);
	struct realm_node* node = realm_node(realm, ptr, size);
	realm->cap = cap;
	realm->remain = size;
	realm->use_head = node;
	realm->free_head = node;
	if (old)
		*old = realm->data;
	realm->data = ptr;
	return 1;
}

/* 分配内存 当因分配产生的空洞无法进行下一次有效分配时会一起分配 */
PORT_API void* realm_new(struct realm* realm, qty_t size)
{
	size = (size + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	COM_RETURN(realm == 0, 0);
	if (size < realm->elem) size = realm->elem;
	if (size > realm->remain) return 0;
	struct realm_node* n1 = 0;
	struct realm_node* n2 = realm->free_head;
	qty_t resize = realm->remain;
	while (n2 && resize >= size)
	{
		if (n2->size >= size)
		{
			void* ret = 0;
			if (n2->size - (sizeof(struct realm_node) + size) > realm->elem)
			{
				struct realm_node* n3 = realm_tok(n2, size);

				if (n3->free_prev)
					n3->free_prev->free_next = n3->free_next;
				if (n3->free_next)
					n3->free_next->free_prev = n3->free_prev;
				n3->free_prev = 0;
				n3->free_next = 0;

				realm->remain -= (sizeof(struct realm_node) + size);
				n3->used = 1;
				ret = (void*)((char*)n3 + sizeof(struct realm_node));
			}
			else
			{
				if (n1)
				{
					if (n2->free_prev)
						n2->free_prev->free_next = n2->free_next;
					if (n2->free_next)
						n2->free_next->free_prev = n2->free_prev;
				}
				else
				{
					realm->free_head = realm->free_head->free_next;
					if (realm->free_head)
						realm->free_head->free_prev = 0;
				}
				n2->free_prev = 0;
				n2->free_next = 0;

				realm->remain -= n2->size;
				n2->used = 1;
				ret = (void*)((char*)n2 + sizeof(struct realm_node));
			}
			return ret;
		}
		resize -= n2->size;
		n1 = n2;
		n2 = n2->free_next;
	}
	return 0;
}
/* 释放内存 */
PORT_API void realm_del(void* ptr)
{
	COM_RETURN(ptr == 0, );
	struct realm_node* n2 = (struct realm_node*)((char*)ptr - sizeof(struct realm_node));
	struct realm* realm = n2->realm;
	n2->used = 0;
	if ((n2->use_prev && n2->use_prev->used == 0) || (n2->use_next && n2->use_next->used == 0))
	{
		struct realm_node* n3 = 0;
		if (n2->use_next->used == 0)
		{
			n3 = n2->use_next;
			realm_cat(n2, n3);
			realm->remain += sizeof(struct realm_node);
		}
		if (n2->use_prev->used == 0)
		{
			n3 = n2->use_prev;
			realm_cat(n3, n2);
			realm->remain += sizeof(struct realm_node);
		}
		return;
	}
	else
	{
		realm->remain += n2->size;
		n2->free_prev = 0;
		n2->free_next = realm->free_head;
		realm->free_head = n2;
	}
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
/* 获取内存管理 realm 可能大小 无头 */
PORT_API qty_t realm_size(qty_t elem, qty_t count)
{
	COM_RETURN(elem == 0 || count == 0, 0);
	elem = (elem + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	return (sizeof(struct realm_node) + elem) * count;
}


#else


PORT_API struct realm* realm_init(void* ptr, qty_t cap, qty_t elem) { ; }
PORT_API bool_t realm_ext(struct realm* realm, void** old, void* ptr, qty_t cap) { ; }
PORT_API void* realm_new(struct realm* realm, qty_t size) { ; }
PORT_API void realm_del(void* ptr) { ; }
PORT_API qty_t realm_cap(struct realm* realm) { ; }
PORT_API qty_t realm_remain(struct realm* realm) { ; }
PORT_API qty_t realm_size(qty_t elem, qty_t count) { ; }


#endif