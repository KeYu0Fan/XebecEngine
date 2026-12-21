#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include "core/math/math.h"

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

static volatile real_t g_sink;

static void row(const char* name, qty_t n, double t0, double t1, real_t sink)
{
	double per = n ? (t1 - t0) / (double)n : 0.0;
	printf("%-24s n=%-9llu ns/op=%-8.2f sink=%.3f\n",
		name, (unsigned long long)n, per, (double)sink);
}

int main(void)
{
	qty_t i;
	vec3 va[256], vb[256];
	mat4 ma[64];
	quat qa[256], qb[256];
	aabb box[128];
	ray rr[128];
	real_t sum = 0.0f;

	for (i = 0; i < 256; i++)
	{
		real_t f = (real_t)(i + 1);
		va[i] = vec3_new(f, f * 0.5f, f * 0.25f);
		vb[i] = vec3_new(f * 0.25f, f * 0.75f, f * 1.5f);
		qa[i] = quat_from_euler(f * 0.01f, f * 0.02f, f * 0.03f);
		qb[i] = quat_from_euler(f * 0.03f, f * 0.01f, f * 0.02f);
	}
	for (i = 0; i < 64; i++)
	{
		real_t f = (real_t)i * 0.01f;
		ma[i] = mat4_mul(mat4_rotate_euler(vec3_new(f, f * 0.5f, f * 0.25f)),
			mat4_translate(vec3_new(f, -f, f * 0.5f)));
	}
	for (i = 0; i < 128; i++)
	{
		real_t f = (real_t)i;
		box[i] = aabb_new_center(vec3_new(f * 0.1f, 0.0f, 0.0f), vec3_new(1.0f, 1.0f, 1.0f));
		rr[i] = ray_new(vec3_new(-10.0f, f * 0.01f, 0.0f), vec3_new(1.0f, 0.0f, 0.0f));
	}

	double t0, t1;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		vec3 r = vec3_add(va[i & 255], vb[i & 255]);
		sum += r.x + r.y + r.z;
	}
	t1 = now_ns(); g_sink = sum; row("vec3_add", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
		sum += vec3_dot(va[i & 255], vb[i & 255]);
	t1 = now_ns(); g_sink = sum; row("vec3_dot", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		vec3 r = vec3_cross(va[i & 255], vb[i & 255]);
		sum += r.x + r.y + r.z;
	}
	t1 = now_ns(); g_sink = sum; row("vec3_cross", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		vec3 r = vec3_normalize(va[i & 255]);
		sum += r.x + r.y + r.z;
	}
	t1 = now_ns(); g_sink = sum; row("vec3_normalize", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 1000000; i++)
	{
		mat4 r = mat4_mul(ma[i & 63], ma[(i * 7) & 63]);
		qty_t x, y;
		for (x = 0; x < 4; x++)
			for (y = 0; y < 4; y++)
				sum += r.m[x][y];
	}
	t1 = now_ns(); g_sink = sum; row("mat4_mul", 1000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 1000000; i++)
	{
		vec3 r = mat4_transform_point(ma[i & 63], va[i & 255]);
		sum += r.x + r.y + r.z;
	}
	t1 = now_ns(); g_sink = sum; row("mat4_transform_point", 1000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 200000; i++)
	{
		mat4 r = mat4_inverse(ma[i & 63]);
		qty_t x, y;
		for (x = 0; x < 4; x++)
			for (y = 0; y < 4; y++)
				sum += r.m[x][y];
	}
	t1 = now_ns(); g_sink = sum; row("mat4_inverse", 200000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		quat r = quat_mul(qa[i & 255], qb[i & 255]);
		sum += r.x + r.y + r.z + r.w;
	}
	t1 = now_ns(); g_sink = sum; row("quat_mul", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 1000000; i++)
	{
		quat r = quat_slerp(qa[i & 255], qb[i & 255], (real_t)(i & 255) / 255.0f);
		sum += r.x + r.y + r.z + r.w;
	}
	t1 = now_ns(); g_sink = sum; row("quat_slerp", 1000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		vec3 r = quat_mul_vec3(qa[i & 255], va[i & 255]);
		sum += r.x + r.y + r.z;
	}
	t1 = now_ns(); g_sink = sum; row("quat_mul_vec3", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
		sum += aabb_overlaps(box[i & 127], box[(i * 3) & 127]) ? 1.0f : 0.0f;
	t1 = now_ns(); g_sink = sum; row("aabb_overlaps", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		real_t tmin, tmax;
		sum += intersect_ray_aabb(rr[i & 127], box[i & 127], &tmin, &tmax) ? 1.0f : 0.0f;
	}
	t1 = now_ns(); g_sink = sum; row("intersect_ray_aabb", 2000000, t0, t1, sum); sum = 0;

	t0 = now_ns();
	for (i = 0; i < 2000000; i++)
	{
		ray_hit hit;
		sphere s = sphere_new(vec3_new(0.0f, 0.0f, 0.0f), 1.0f);
		sum += intersect_ray_sphere(rr[i & 127], s, &hit) ? 1.0f : 0.0f;
	}
	t1 = now_ns(); g_sink = sum; row("intersect_ray_sphere", 2000000, t0, t1, sum); sum = 0;

	printf("g_sink=%.3f\n", (double)g_sink);
	return 0;
}