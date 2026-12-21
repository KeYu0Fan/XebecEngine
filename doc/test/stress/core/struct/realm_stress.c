/*
 * realm 压力测试
 *
 * 单线程; 不涉及线程锁, 只验证分配器本身.
 * 随机分配/释放, 校验:
 *   - 数据不重叠/不被元数据覆盖
 *   - stat.used / stat.live 与活动分配一致
 *   - 全部释放后回到单节点状态
 *
 * 构建:
 *   cl /nologo /W4 /utf-8 /std:c11 /I D:\Xebec
 *      realm_stress.c D:\Xebec\core\struct\realm.c /Fe:realm_stress.exe
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core/struct/realm.h"

#define OPS 200000
#define MAX_ACTIVE 4096
#define ELEM 64

struct active
{
	void* ptr;
	qty_t size;
	unsigned char tag;
};

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static unsigned int rng_state = 0x9E3779B9u;

static unsigned int rng(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	return rng_state;
}

static qty_t align_size(qty_t size)
{
	size = (size + sizeof(qty_t) - 1) & ~(sizeof(qty_t) - 1);
	if (size < ELEM) size = ELEM;
	return size;
}

static int check_state(struct realm* realm, void* mem, qty_t cap, unsigned long step)
{
	struct realm_node* p = realm->use_head;
	struct realm_node* prev = 0;
	qty_t use_count = 0;
	qty_t used_bytes = 0;
	qty_t live = 0;
	qty_t free_bytes = 0;
	qty_t limit = cap / sizeof(struct realm_node) + 16;
	qty_t i;

	if (realm->use_head && realm->use_head->use_prev)
	{
		printf("FAIL: state use_head prev step=%lu\n", step);
		failures++;
		return 0;
	}
	for (i = 0; p && i < limit; i++)
	{
		if (p->use_prev != prev ||
			(char*)p < (char*)mem + sizeof(struct realm) ||
			(char*)p >= (char*)mem + cap ||
			(char*)p + sizeof(struct realm_node) + p->size > (char*)mem + cap)
		{
			printf("FAIL: state use link/range step=%lu node=%llu size=%llu\n",
				step, (unsigned long long)use_count, (unsigned long long)p->size);
			failures++;
			return 0;
		}
		use_count++;
		if (p->used)
		{
			live++;
			used_bytes += p->size;
		}
		prev = p;
		p = p->use_next;
	}
	if (p)
	{
		printf("FAIL: state use cycle step=%lu\n", step);
		failures++;
		return 0;
	}

	if (realm->free_head && realm->free_head->free_prev)
	{
		printf("FAIL: state free_head prev step=%lu\n", step);
		failures++;
		return 0;
	}
	prev = 0;
	p = realm->free_head;
	for (i = 0; p && i < limit; i++)
	{
		if (p->free_prev != prev || p->used ||
			(char*)p < (char*)mem + sizeof(struct realm) ||
			(char*)p >= (char*)mem + cap ||
			(char*)p + sizeof(struct realm_node) + p->size > (char*)mem + cap)
		{
			printf("FAIL: state free link/range step=%lu node=%llu size=%llu used=%llu\n",
				step, (unsigned long long)i, (unsigned long long)p->size,
				(unsigned long long)p->used);
			failures++;
			return 0;
		}
		free_bytes += p->size;
		prev = p;
		p = p->free_next;
	}
	if (p)
	{
		printf("FAIL: state free cycle step=%lu\n", step);
		failures++;
		return 0;
	}

	if (use_count != realm->stat->node ||
		live != realm->stat->live ||
		used_bytes != realm->stat->used ||
		free_bytes != realm->stat->free ||
		realm->remain != realm->stat->free)
	{
		printf("FAIL: state stats step=%lu node=%llu/%llu live=%llu/%llu used=%llu/%llu free=%llu/%llu remain=%llu\n",
			step,
			(unsigned long long)use_count, (unsigned long long)realm->stat->node,
			(unsigned long long)live, (unsigned long long)realm->stat->live,
			(unsigned long long)used_bytes, (unsigned long long)realm->stat->used,
			(unsigned long long)free_bytes, (unsigned long long)realm->stat->free,
			(unsigned long long)realm->remain);
		failures++;
		return 0;
	}
	return 1;
}

int main(void)
{
	qty_t cap = realm_size(ELEM, 4096);
	qty_t initial_free = cap - sizeof(struct realm) - sizeof(struct realm_node);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	struct realm* realm;
	struct active active[MAX_ACTIVE];
	int active_count = 0;
	qty_t active_bytes = 0;
	unsigned long i = 0;
	int failed = 0;

	CHECK(mem != 0);
	if (!mem) return 1;

	memset(mem, 0xCD, (size_t)cap);
	memset(&stat, 0, sizeof(stat));
	realm = realm_init(mem, cap, ELEM, &stat);
	CHECK(realm != 0);
	if (!realm) { free(mem); return 1; }
	CHECK(stat.node == 1);
	CHECK(stat.live == 0);
	CHECK(stat.used == 0);
	CHECK(stat.free == initial_free);
	if (!check_state(realm, mem, cap, 0)) { free(mem); return 1; }

	for (i = 0; i < OPS; i++)
	{
		unsigned int r = rng();
		qty_t size = 1 + (rng() % 512u);
		unsigned char tag = (unsigned char)(1 + (rng() % 255u));

		if ((r % 100u) < 60u && active_count < MAX_ACTIVE)
		{
			qty_t aligned = align_size(size);
			qty_t used_before = stat.used;
			void* p = realm_new(realm, size);
			if (p)
			{
				qty_t actual = stat.used - used_before;
				/* realm 在空洞不能分裂时会整块分配, 实际大小可能大于请求值. */
				if (actual < aligned || actual > cap || active_count >= MAX_ACTIVE)
				{
					printf("FAIL: bad allocation size op=%lu actual=%llu req=%llu\n",
						i, (unsigned long long)actual, (unsigned long long)aligned);
					failures++;
					failed = 1;
					realm_del(realm, p);
				}
				else
				{
					qty_t j;
					for (j = 0; j < actual; j++) ((unsigned char*)p)[j] = tag;
					active[active_count].ptr = p;
					active[active_count].size = actual;
					active[active_count].tag = tag;
					active_count++;
					active_bytes += actual;
				}
			}
		}
		else if (active_count > 0)
		{
			int idx = (int)(rng() % (unsigned int)active_count);
			qty_t j;
			qty_t removed = active[idx].size;
			void* p = active[idx].ptr;
			for (j = 0; j < active[idx].size; j++)
			{
				if (((unsigned char*)p)[j] != active[idx].tag)
				{
					printf("FAIL: data corrupt at op=%lu idx=%d\n", i, idx);
					failures++;
					failed = 1;
					break;
				}
			}
			realm_del(realm, p);
			active[idx] = active[active_count - 1];
			active_count--;
			active_bytes -= removed;
			if (!check_state(realm, mem, cap, i))
			{
				failed = 1;
				break;
			}
		}

		if (stat.live != (qty_t)active_count || stat.used != active_bytes)
		{
			printf("FAIL: stat mismatch op=%lu live=%llu/%d used=%llu/%llu\n",
				i,
				(unsigned long long)stat.live, active_count,
				(unsigned long long)stat.used, (unsigned long long)active_bytes);
			failures++;
			failed = 1;
			break;
		}
	}
	if (failed)
	{
		printf("realm stress: FAIL (stop at first failure)\n");
		free(mem);
		return 1;
	}

	for (i = 0; i < (unsigned long)active_count; i++)
	{
		realm_del(realm, active[i].ptr);
		if (!check_state(realm, mem, cap, (unsigned long)OPS + i))
		{
			free(mem);
			return 1;
		}
	}
	active_count = 0;

	printf("realm final: live=%llu used=%llu node=%llu free=%llu remain=%llu expected_free=%llu active=%d\n",
		(unsigned long long)stat.live,
		(unsigned long long)stat.used,
		(unsigned long long)stat.node,
		(unsigned long long)stat.free,
		(unsigned long long)realm_remain(realm),
		(unsigned long long)initial_free,
		active_count);
	CHECK(stat.live == 0);
	CHECK(stat.used == 0);
	CHECK(stat.node == 1);
	CHECK(stat.free == initial_free);
	CHECK(realm_live(realm) == 0);
	CHECK(realm_used(realm) == 0);
	CHECK(realm_node(realm) == 1);
	CHECK(realm_free(realm) == initial_free);
	CHECK(realm_remain(realm) == initial_free);

	free(mem);
	if (failures)
	{
		printf("realm stress: FAIL (%d)\n", failures);
		return 1;
	}
	printf("realm stress: PASS ops=%d\n", OPS);
	return 0;
}
