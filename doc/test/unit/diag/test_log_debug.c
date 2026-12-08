#include <stdio.h>
#include <string.h>
#include "core/errorcode.h"
#include "core/diag/relay.h"
#include "core/diag/log.h"
#include "core/diag/debug.h"
#include "core/mory/mory.h"
#include "core/system/process.h"
#include "core/system/pipe.h"
#include "core/system/env.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

struct sink_ctx
{
	int count;
	char last[256];
};

static void sink_cb(void* user, const char* data, qty_t len)
{
	struct sink_ctx* ctx = (struct sink_ctx*)user;
	ctx->count++;
	if (len >= sizeof(ctx->last)) len = sizeof(ctx->last) - 1;
	memcpy(ctx->last, data, (size_t)len);
	ctx->last[len] = '\0';
}

static void reset_ctx(struct sink_ctx* ctx)
{
	memset(ctx, 0, sizeof(*ctx));
}

static int crash_child(void)
{
	mory_init(0, 0, 0, 0);
	if (diag_relay_init(1, 1, 1024, 0) != ERROR_NULL) return 3;
	if (!diag_debug_init(1, 4, 64))
	{
		diag_relay_clean();
		return 3;
	}
	diag_debug_msg(1, 2, "before crash");
	diag_debug_crash("boom");
	diag_debug_del();
	diag_relay_clean();
	return 100;
}

static void test_crash_kill(const char* exe)
{
	struct system_process_attr_t attr;
	struct system_process_info_t info;
	const char* shell = 0;
	const char* sh_argv[4];
#if PLATFORM_WINDOWS
	char comspec[260];
#endif
	system_pipe_t pr = 0;
	system_pipe_t pw = 0;
	system_process_t proc = 0;
	char cmd[1200];
	memset(&attr, 0, sizeof(attr));
	memset(&info, 0, sizeof(info));
#if PLATFORM_WINDOWS
	shell = "C:\\Windows\\System32\\cmd.exe";
	if (system_env_get(comspec, "ComSpec", sizeof(comspec))) shell = comspec;
	snprintf(cmd, sizeof(cmd), "\"%s\" crash >nul 2>&1", exe);
	sh_argv[0] = shell;
	sh_argv[1] = "/c";
	sh_argv[2] = cmd;
	sh_argv[3] = 0;
#else
	shell = "/bin/sh";
	snprintf(cmd, sizeof(cmd), "\"%s\" crash >/dev/null 2>&1", exe);
	sh_argv[0] = shell;
	sh_argv[1] = "-c";
	sh_argv[2] = cmd;
	sh_argv[3] = 0;
#endif
	CHECK(system_pipe_open(&pr, &pw));
	attr.argv = sh_argv;
	attr.stdin_h = pr;
	attr.stdout_h = pw;
	attr.stderr_h = pw;
	attr.window = -1;
	proc = system_process_spawn(shell, &attr);
	system_pipe_close(pr);
	system_pipe_close(pw);
	CHECK(proc != 0);
	if (proc == 0) return;
	CHECK(system_process_wait(proc, &info, 5000) == 1);
	CHECK(info.exited);
#if PLATFORM_WINDOWS
	CHECK(info.exit_code == 0);
#else
	CHECK(info.exit_code == 137 || info.signal != 0);
#endif
	system_process_close(proc);
}

int main(int argc, char** argv)
{
	struct sink_ctx ctx;
	object_t value[2];
	qty_t i = 0;

	if (argc > 1 && strcmp(argv[1], "crash") == 0) return crash_child();

	mory_init(0, 0, 0, 0);
	reset_ctx(&ctx);
	value[0].s32 = 42;
	value[1].string = "hi";

	CHECK(diag_relay_init(1, 2, 1024, 0) == ERROR_NULL);
	CHECK(diag_relay_add(0, sink_cb, &ctx));
	CHECK(diag_log_init(1));
	CHECK(diag_log_set_async(0));
	diag_log_printf(1, "%d %s", value, 2);
	CHECK(ctx.count == 1);
	CHECK(strstr(ctx.last, "42 hi") != NULL);

	reset_ctx(&ctx);
	CHECK(diag_log_set_async(1));
	diag_log_printf(1, "%d %s", value, 2);
	CHECK(ctx.count == 0);
	diag_relay_flush();
	CHECK(ctx.count == 1);
	CHECK(strstr(ctx.last, "42 hi") != NULL);
	diag_log_del();

	/* debug init 参数/重复初始化 */
	CHECK(!diag_debug_init(1, 0, 64));
	CHECK(!diag_debug_init(1, 4, 0));
	CHECK(diag_debug_init(1, 4, 64));
	CHECK(!diag_debug_init(1, 4, 64));

	/* 面包屑 + dump */
	reset_ctx(&ctx);
	diag_debug_msg(7, 9, "crumb");
	diag_debug_dump();
	CHECK(ctx.count == 1);
	CHECK(strstr(ctx.last, "seq:7") != NULL);
	CHECK(strstr(ctx.last, "msg:crumb") != NULL);

	/* debug printf 同步 */
	reset_ctx(&ctx);
	diag_debug_printf("dbg %d", value, 1);
	CHECK(ctx.count == 1);
	CHECK(strstr(ctx.last, "dbg 42") != NULL);

	/* 环形覆盖: 4 条容量, 写 5 条, dump 只输出最后 4 条 */
	reset_ctx(&ctx);
	for (i = 1; i <= 5; i++)
	{
		diag_debug_msg(i, 1, "m");
	}
	diag_debug_dump();
	CHECK(ctx.count == 4);
	CHECK(strstr(ctx.last, "seq:5") != NULL);
	CHECK(strstr(ctx.last, "msg:m") != NULL);

	diag_debug_del();
	diag_relay_clean();

	if (argc > 0 && argv[0]) test_crash_kill(argv[0]);

	if (failures)
	{
		printf("log/debug tests: FAIL (%d)\n", failures);
		return 1;
	}
	printf("log/debug tests: PASS\n");
	return 0;
}
