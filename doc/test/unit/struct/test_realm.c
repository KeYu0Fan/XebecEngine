#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "core/struct/realm.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static qty_t payload_of(qty_t cap)
{
	return cap - sizeof(struct realm) - sizeof(struct realm_node);
}

static void test_original_scenario(void)
{
	qty_t b = realm_size(64, 16);
	void* mem = malloc((size_t)b);
	struct realm_stat stat = { 0 };
	struct realm* realm;
	char* tmp1;
	char* tmp2;
	char* tmp3;
	qty_t tmp;
	CHECK(mem != 0);
	if (!mem) return;
	realm = realm_init(mem, b, 64, &stat);
	CHECK(realm);
	CHECK(realm->cap == b);
	CHECK(realm->size == 64);
	CHECK(realm->remain == b - sizeof(struct realm) - sizeof(struct realm_node));
	CHECK(realm->stat == &stat);
	CHECK(realm->use_head);
	CHECK(realm->free_head);
	tmp1 = realm_new(realm, 1);
	CHECK(tmp1);
	tmp2 = realm_new(realm, 1);
	CHECK(tmp2);
	CHECK(tmp2 == tmp1 + sizeof(struct realm_node) + 64);
	tmp3 = realm_new(realm, 65);
	CHECK(tmp3 + 64 + 8 == (char*)realm->free_head);
	realm_del(realm, tmp2);
	CHECK(tmp2 == (char*)realm->free_head + sizeof(struct realm_node));
	CHECK(stat.live == 2);
	CHECK(stat.node == 4);
	tmp = (b - (sizeof(struct realm) + (sizeof(struct realm_node) * 4) + 64 + 72));
	CHECK(stat.free == tmp);
	CHECK(stat.used == 64 + 72);
	realm_del(realm, tmp3);
	realm_del(realm, tmp1);
	CHECK(stat.used == 0);
	CHECK(stat.live == 0);
	CHECK(stat.node == 1);
	CHECK(stat.free == b - sizeof(struct realm) - sizeof(struct realm_node));
	free(mem);
}

static void test_size(void)
{
	CHECK(realm_size(0, 1) == 0);
	CHECK(realm_size(64, 0) == 0);
	CHECK(realm_size(64, 1) == sizeof(struct realm) + sizeof(struct realm_node) + 64);
	CHECK(realm_size(1, 2) == sizeof(struct realm) + (sizeof(struct realm_node) + sizeof(qty_t)) * 2);
}

static void test_init_invalid(void)
{
	unsigned char buf[512];
	struct realm_stat stat;
	memset(&stat, 0, sizeof(stat));
	CHECK(realm_init(0, sizeof(buf), 64, &stat) == 0);
	CHECK(realm_init(buf, sizeof(buf), 64, 0) == 0);
	CHECK(realm_init(buf, sizeof(buf), 0, &stat) == 0);
	CHECK(realm_init(buf, sizeof(struct realm) + sizeof(struct realm_node) + 63, 64, &stat) == 0);
	CHECK(realm_new(0, 64) == 0);
	realm_del(0, buf);
	CHECK(realm_used(0) == 0);
	CHECK(realm_free(0) == 0);
	CHECK(realm_node(0) == 0);
	CHECK(realm_live(0) == 0);
	CHECK(realm_cap(0) == 0);
	CHECK(realm_remain(0) == 0);
}

static void test_basic_getters(void)
{
	qty_t cap = realm_size(64, 2);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	struct realm* realm;
	void* p;
	CHECK(mem != 0);
	if (!mem) return;
	memset(&stat, 0, sizeof(stat));
	realm = realm_init(mem, cap, 64, &stat);
	CHECK(realm != 0);
	CHECK(realm->stat == &stat);
	CHECK(realm->size == 64);
	CHECK(realm_cap(realm) == cap);
	CHECK(realm_remain(realm) == payload_of(cap));
	CHECK(realm_used(realm) == 0);
	CHECK(realm_free(realm) == payload_of(cap));
	CHECK(realm_node(realm) == 1);
	CHECK(realm_live(realm) == 0);
	p = realm_new(realm, 1);
	CHECK(p != 0);
	CHECK(realm_used(realm) == 64);
	CHECK(realm_live(realm) == 1);
	CHECK(realm_remain(realm) == realm_free(realm));
	realm_del(realm, p);
	CHECK(realm_used(realm) == 0);
	CHECK(realm_live(realm) == 0);
	CHECK(realm_free(realm) == payload_of(cap));
	CHECK(realm_remain(realm) == payload_of(cap));
	free(mem);
}

static void test_global_stat_and_two_realms(void)
{
	qty_t cap = realm_size(64, 1);
	qty_t payload = payload_of(cap);
	void* mem1 = malloc((size_t)cap);
	void* mem2 = malloc((size_t)cap);
	struct realm_stat stat;
	struct realm* r1;
	struct realm* r2;
	void* a;
	void* b;
	CHECK(mem1 && mem2);
	if (!mem1 || !mem2) return;
	memset(&stat, 0, sizeof(stat));
	r1 = realm_init(mem1, cap, 64, &stat);
	r2 = realm_init(mem2, cap, 64, &stat);
	CHECK(r1 && r2);
	CHECK(r1->stat == &stat);
	CHECK(r2->stat == &stat);
	CHECK(stat.node == 2);
	CHECK(stat.free == payload * 2);
	a = realm_new(r1, 64);
	b = realm_new(r2, 64);
	CHECK(a && b);
	CHECK(stat.used == 128);
	CHECK(stat.live == 2);
	realm_del(r1, a);
	CHECK(stat.used == 64);
	CHECK(stat.live == 1);
	realm_del(r2, b);
	CHECK(stat.used == 0);
	CHECK(stat.live == 0);
	CHECK(stat.node == 2);
	CHECK(stat.free == payload * 2);
	free(mem1);
	free(mem2);
}

static void test_stat_not_reset(void)
{
	qty_t cap = realm_size(64, 1);
	qty_t payload = payload_of(cap);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	struct realm* realm;
	CHECK(mem != 0);
	if (!mem) return;
	stat.used = 7;
	stat.free = 9;
	stat.node = 3;
	stat.live = 5;
	realm = realm_init(mem, cap, 64, &stat);
	CHECK(realm != 0);
	CHECK(stat.used == 7);
	CHECK(stat.free == 9 + payload);
	CHECK(stat.node == 4);
	CHECK(stat.live == 5);
	free(mem);
}

static void test_edges(void)
{
	qty_t cap = realm_size(64, 1);
	qty_t payload = payload_of(cap);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	struct realm* realm;
	void* p;
	CHECK(mem != 0);
	if (!mem) return;
	memset(&stat, 0, sizeof(stat));
	realm = realm_init(mem, cap, 64, &stat);
	CHECK(realm != 0);
	p = realm_new(realm, 0);
	CHECK(p != 0);
	CHECK(realm_used(realm) == 64);
	realm_del(realm, p);
	CHECK(realm_new(realm, payload + 1) == 0);
	CHECK(realm_used(realm) == 0);
	CHECK(realm_live(realm) == 0);
	realm_del(realm, 0);
	realm_del(realm, p);
	CHECK(realm_used(realm) == 0);
	{
		unsigned char dummy = 0;
		realm_del(realm, &dummy);
	}
	CHECK(realm_used(realm) == 0);
	{
		void* full = realm_new(realm, payload);
		CHECK(full != 0);
		CHECK(realm_used(realm) == payload);
		CHECK(realm_free(realm) == 0);
		CHECK(realm_remain(realm) == 0);
		realm_del(realm, full);
		CHECK(realm_used(realm) == 0);
		CHECK(realm_live(realm) == 0);
		CHECK(realm_free(realm) == payload);
	}
	free(mem);
}

static void alloc3(void* mem, struct realm_stat* stat, void** a, void** b, void** c)
{
	struct realm* realm = realm_init(mem, realm_size(64, 4), 64, stat);
	*a = realm_new(realm, 64);
	*b = realm_new(realm, 64);
	*c = realm_new(realm, 64);
}

static void test_coalesce_next(void)
{
	qty_t cap = realm_size(64, 4);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	void* a;
	void* b;
	void* c;
	void* d;
	CHECK(mem != 0);
	if (!mem) return;
	memset(&stat, 0, sizeof(stat));
	alloc3(mem, &stat, &a, &b, &c);
	CHECK(a && b && c);
	realm_del((struct realm*)mem, b);
	realm_del((struct realm*)mem, c);
	CHECK(stat.live == 1);
	CHECK(stat.used == 64);
	CHECK(stat.node == 2);
	d = realm_new((struct realm*)mem, 128);
	CHECK(d == b);
	realm_del((struct realm*)mem, d);
	realm_del((struct realm*)mem, a);
	CHECK(stat.live == 0);
	CHECK(stat.node == 1);
	free(mem);
}

static void test_coalesce_prev(void)
{
	qty_t cap = realm_size(64, 4);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	void* a;
	void* b;
	void* c;
	void* d;
	CHECK(mem != 0);
	if (!mem) return;
	memset(&stat, 0, sizeof(stat));
	alloc3(mem, &stat, &a, &b, &c);
	CHECK(a && b && c);
	realm_del((struct realm*)mem, b);
	realm_del((struct realm*)mem, a);
	CHECK(stat.live == 1);
	CHECK(stat.used == 64);
	CHECK(stat.node == 3);
	d = realm_new((struct realm*)mem, 128);
	CHECK(d == a);
	realm_del((struct realm*)mem, d);
	realm_del((struct realm*)mem, c);
	CHECK(stat.live == 0);
	CHECK(stat.node == 1);
	free(mem);
}

static void test_coalesce_both(void)
{
	qty_t cap = realm_size(64, 4);
	void* mem = malloc((size_t)cap);
	struct realm_stat stat;
	void* a;
	void* b;
	void* c;
	void* d;
	CHECK(mem != 0);
	if (!mem) return;
	memset(&stat, 0, sizeof(stat));
	alloc3(mem, &stat, &a, &b, &c);
	CHECK(a && b && c);
	realm_del((struct realm*)mem, b);
	realm_del((struct realm*)mem, a);
	realm_del((struct realm*)mem, c);
	CHECK(stat.live == 0);
	CHECK(stat.used == 0);
	CHECK(stat.node == 1);
	d = realm_new((struct realm*)mem, realm_size(64, 1) - sizeof(struct realm) - sizeof(struct realm_node));
	CHECK(d == a);
	realm_del((struct realm*)mem, d);
	CHECK(stat.live == 0);
	CHECK(stat.node == 1);
	free(mem);
}

int main(void)
{
	printf("test_original_scenario\n"); fflush(stdout); test_original_scenario();
	printf("test_size\n"); fflush(stdout); test_size();
	printf("test_init_invalid\n"); fflush(stdout); test_init_invalid();
	printf("test_basic_getters\n"); fflush(stdout); test_basic_getters();
	printf("test_global_stat_and_two_realms\n"); fflush(stdout); test_global_stat_and_two_realms();
	printf("test_stat_not_reset\n"); fflush(stdout); test_stat_not_reset();
	printf("test_edges\n"); fflush(stdout); test_edges();
	printf("test_coalesce_next\n"); fflush(stdout); test_coalesce_next();
	printf("test_coalesce_prev\n"); fflush(stdout); test_coalesce_prev();
	printf("test_coalesce_both\n"); fflush(stdout); test_coalesce_both();
	printf("ERROR: %d .\n", failures);
	return failures ? 1 : 0;
}
