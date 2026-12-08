#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "core/struct/struct.h"

#if defined(_WIN32)
#include <windows.h>
static double now_ns(void)
{
	LARGE_INTEGER f, c;
	QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&c);
	return (double)c.QuadPart * 1e9 / (double)f.QuadPart;
}
#else
#include <time.h>
static double now_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
#endif

static volatile qty_t g_sink;

static void row(const char* name, qty_t n, double t0, double t1, qty_t sink)
{
	double per = n ? (t1 - t0) / (double)n : 0.0;
	printf("%-22s n=%-9llu ns/op=%-8.2f sink=%llu\n",
		name, (unsigned long long)n, per, (unsigned long long)sink);
}

static cmp_t int_cmp(void* a, void* b)
{
	qty_t x = *(qty_t*)a, y = *(qty_t*)b;
	return (x < y) ? -1 : (x > y);
}

struct hent
{
	struct hash_node node;
	qty_t key;
};

struct litem
{
	struct list_node node;
	qty_t v;
};

static qty_t hash_key(void* key) { return *(qty_t*)key; }
static void* hash_get(void* host) { return &((struct hent*)host)->key; }
static cmp_t hash_cmp(void* a, void* b) { return (*(qty_t*)a != *(qty_t*)b); }

int main(void)
{
	qty_t i, sum = 0;
	double t0, t1;
	const qty_t ARR_N = 500000;
	const qty_t LIST_N = 20000;
	const qty_t HASH_N = 200000;
	const qty_t HASH_CAP = 262144;

	/* array push/get/remove */
	{
		char* mem = (char*)malloc(sizeof(struct array) + ARR_N * sizeof(qty_t));
		struct array* a = array_init(mem, sizeof(qty_t), ARR_N);
		t0 = now_ns();
		for (i = 0; i < ARR_N; i++)
			array_push(a, &i);
		t1 = now_ns();
		g_sink = sum; row("array_push", ARR_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < ARR_N; i++)
		{
			qty_t v = 0;
			array_get(a, &v, i);
			sum += v & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("array_get_copy", ARR_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < ARR_N; i++)
		{
			qty_t* p = (qty_t*)array_get(a, 0, i);
			sum += *p & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("array_get_ptr", ARR_N, t0, t1, sum);

		/* 手写内联 push：对比函数调用 + mem_mov 的成本 */
		a->count = 0;
		{
			qty_t* d = (qty_t*)a->data;
			t0 = now_ns();
			for (i = 0; i < ARR_N; i++)
				d[a->count++] = i;
			t1 = now_ns();
			g_sink = sum; row("array_push_raw", ARR_N, t0, t1, sum);
		}

		t0 = now_ns();
		for (i = 0; i < 1000; i++)
			array_remove(a, 0);
		t1 = now_ns();
		g_sink = sum; row("array_remove_front", 1000, t0, t1, sum);
		free(mem);
	}

	/* array 外部数据模式：array_ext */
	{
		char* mem = (char*)malloc(sizeof(struct array));
		char* ext = (char*)malloc((size_t)ARR_N * sizeof(qty_t));
		struct array* a = array_init(mem, sizeof(qty_t), 0);
		array_ext(a, 0, ext, ARR_N);

		t0 = now_ns();
		for (i = 0; i < ARR_N; i++)
			array_push(a, &i);
		t1 = now_ns();
		g_sink = sum; row("array_push_ext", ARR_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < ARR_N; i++)
		{
			qty_t v = 0;
			array_get(a, &v, i);
			sum += v & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("array_get_ext", ARR_N, t0, t1, sum);
		free(mem);
		free(ext);
	}

	/* list push/pop/remove */
	{
		struct item { struct list_node node; qty_t v; };
		struct item* it = (struct item*)malloc((size_t)LIST_N * sizeof(struct item));
		struct list list;
		list_init(&list, offsetof(struct item, node), 0);

		t0 = now_ns();
		for (i = 0; i < LIST_N; i++)
		{
			it[i].v = i;
			list_push(&list, &it[i].node, 1);
		}
		t1 = now_ns();
		g_sink = sum; row("list_push_tail", LIST_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < LIST_N; i++)
		{
			struct list_node* n = list_pop(&list, 0);
			if (n) sum++;
		}
		t1 = now_ns();
		g_sink = sum; row("list_pop_head", LIST_N, t0, t1, sum);
		free(it);
	}

	/* list 环模式：尾插 O(1)（head->prev） */
	{
		struct litem* it = (struct litem*)malloc((size_t)LIST_N * sizeof(struct litem));
		struct list list;
		list_init(&list, offsetof(struct litem, node), 1);

		t0 = now_ns();
		for (i = 0; i < LIST_N; i++)
		{
			it[i].v = i;
			list_push(&list, &it[i].node, 1);
		}
		t1 = now_ns();
		g_sink = sum; row("list_push_tail_loop", LIST_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < LIST_N; i++)
		{
			struct list_node* n = list_pop(&list, 0);
			if (n) sum++;
		}
		t1 = now_ns();
		g_sink = sum; row("list_pop_head_loop", LIST_N, t0, t1, sum);
		free(it);
	}

	/* hash insert/find/remove */
	{
		struct hent* e = (struct hent*)malloc((size_t)HASH_N * sizeof(struct hent));
		struct hash_node** tab = (struct hash_node**)malloc((size_t)HASH_CAP * sizeof(struct hash_node*));
		struct hash hash;
		struct hash_ops ops;
		ops.key = hash_key;
		ops.get = hash_get;
		ops.cmp = hash_cmp;
		hash_init(&hash, offsetof(struct hent, node), &ops);
		hash_ext(&hash, 0, tab, HASH_CAP);

		t0 = now_ns();
		for (i = 0; i < HASH_N; i++)
		{
			e[i].key = i;
			hash_insert(&hash, &e[i].node);
		}
		t1 = now_ns();
		g_sink = sum; row("hash_insert", HASH_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < HASH_N; i++)
		{
			qty_t k = i;
			if (hash_find(&hash, &k)) sum++;
		}
		t1 = now_ns();
		g_sink = sum; row("hash_find", HASH_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < HASH_N / 2; i++)
		{
			qty_t k = i;
			hash_remove(&hash, &k);
		}
		t1 = now_ns();
		g_sink = sum; row("hash_remove_half", HASH_N / 2, t0, t1, sum);
		free(e);
		free(tab);
	}

	/* hash 非 2 的幂容量：走 modulo 分支 */
	{
		const qty_t cap = HASH_CAP - 1;
		struct hent* e = (struct hent*)malloc((size_t)HASH_N * sizeof(struct hent));
		struct hash_node** tab = (struct hash_node**)malloc((size_t)cap * sizeof(struct hash_node*));
		struct hash hash;
		struct hash_ops ops;
		ops.key = hash_key;
		ops.get = hash_get;
		ops.cmp = hash_cmp;
		hash_init(&hash, offsetof(struct hent, node), &ops);
		hash_ext(&hash, 0, tab, cap);

		t0 = now_ns();
		for (i = 0; i < HASH_N; i++)
		{
			e[i].key = i;
			hash_insert(&hash, &e[i].node);
		}
		t1 = now_ns();
		g_sink = sum; row("hash_insert_mod", HASH_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < HASH_N; i++)
		{
			qty_t k = i;
			if (hash_find(&hash, &k)) sum++;
		}
		t1 = now_ns();
		g_sink = sum; row("hash_find_mod", HASH_N, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < HASH_N / 2; i++)
		{
			qty_t k = i;
			hash_remove(&hash, &k);
		}
		t1 = now_ns();
		g_sink = sum; row("hash_remove_mod", HASH_N / 2, t0, t1, sum);
		free(e);
		free(tab);
	}

	/* buffer push/pop and write/read */
	{
		char data[65536];
		struct buffer b;
		buffer_init(&b, 0);
		buffer_ext(&b, 0, data, sizeof(data));

		t0 = now_ns();
		for (i = 0; i < 10000000; i++)
		{
			unsigned char v = (unsigned char)i;
			buffer_push(&b, v);
			buffer_pop(&b, &v);
			sum += v & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("buffer_push_pop", 10000000, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < 1000000; i++)
		{
			char rd[16];
			buffer_write(&b, "0123456789abcde", 16);
			buffer_read(&b, rd, 16);
			sum += (qty_t)rd[0] & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("buffer_write_read", 1000000, t0, t1, sum);
	}

	/* buffer 非 2 的幂容量：走 modulo 分支 */
	{
		char data[65535];
		struct buffer b;
		buffer_init(&b, 0);
		buffer_ext(&b, 0, data, sizeof(data));

		t0 = now_ns();
		for (i = 0; i < 10000000; i++)
		{
			unsigned char v = (unsigned char)i;
			buffer_push(&b, v);
			buffer_pop(&b, &v);
			sum += v & 1;
		}
		t1 = now_ns();
		g_sink = sum; row("buffer_push_pop_mod", 10000000, t0, t1, sum);
	}

	/* buffer 满时：cover=0 拒绝，cover=1 覆盖 */
	{
		char data[65536];
		struct buffer b0, b1;
		buffer_init(&b0, 0);
		buffer_ext(&b0, 0, data, sizeof(data));
		buffer_init(&b1, 1);
		buffer_ext(&b1, 0, data, sizeof(data));
		for (i = 0; i < sizeof(data); i++)
		{
			buffer_push(&b0, (unsigned char)i);
			buffer_push(&b1, (unsigned char)i);
		}

		t0 = now_ns();
		for (i = 0; i < 1000000; i++)
			sum += buffer_push(&b0, (unsigned char)i) ? 1 : 0;
		t1 = now_ns();
		g_sink = sum; row("buffer_full_no_cover", 1000000, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < 1000000; i++)
			sum += buffer_push(&b1, (unsigned char)i) ? 1 : 0;
		t1 = now_ns();
		g_sink = sum; row("buffer_full_cover", 1000000, t0, t1, sum);
	}

	/* string len/cmp/find */
	{
		char s[1024];
		for (i = 0; i < sizeof(s) - 1; i++)
			s[i] = (char)('a' + (i % 26));
		s[sizeof(s) - 1] = '\0';
		s[1020] = 'X'; s[1021] = 'Y'; s[1022] = 'Z'; s[1023] = '\0';

		t0 = now_ns();
		for (i = 0; i < 10000000; i++)
			sum += str_len(s, sizeof(s)) & 1;
		t1 = now_ns();
		g_sink = sum; row("str_len", 10000000, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < 1000000; i++)
			sum += (qty_t)(str_cmp(s, s, sizeof(s)) == 0);
		t1 = now_ns();
		g_sink = sum; row("str_cmp", 1000000, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < 100000; i++)
			sum += str_str(s, "XYZ", 3) ? 1 : 0;
		t1 = now_ns();
		g_sink = sum; row("str_str", 100000, t0, t1, sum);
	}

	/* life add/sub */
	{
		struct lhost { struct life l; } h;
		life_init(&h.l, offsetof(struct lhost, l), 0);
		t0 = now_ns();
		for (i = 0; i < 10000000; i++)
			life_add(&h.l);
		t1 = now_ns();
		g_sink = sum; row("life_add", 10000000, t0, t1, sum);

		t0 = now_ns();
		for (i = 0; i < 10000000; i++)
			life_sub(&h.l);
		t1 = now_ns();
		g_sink = sum; row("life_sub", 10000000, t0, t1, sum);
	}

	printf("g_sink=%llu\n", (unsigned long long)g_sink);
	return 0;
}