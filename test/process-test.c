#include "uud.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
    #include <windows.h>
    #define WORKDIR "C:\\"
#else
    #include <unistd.h>
    #define WORKDIR "/"
#endif

#define OUT_FILE "process-test-out.txt"
#define BIG_SIZE 300000

/* the test runs itself as the child: <self> child <mode> [value] */
static int run_child(int argc, char **argv)
{
    const char *mode = argv[2];

    if (strcmp(mode, "echo") == 0)
    {
        for (int i = 3; i < argc; i++) printf("[%s]", argv[i]);
    }
    else if (strcmp(mode, "exit") == 0) { return argc > 3 ? atoi(argv[3]) : 1; }
    else if (strcmp(mode, "env") == 0)
    {
        const char *v = getenv("UUD_TEST");
        printf("%s", v != nullptr ? v : "unset");
    }
    else if (strcmp(mode, "cwd") == 0)
    {
        char dir[UUD_PATH_MAX];
#if defined(_WIN32)
        if (GetCurrentDirectoryA(sizeof(dir), dir) == 0) return 1;
#else
        if (getcwd(dir, sizeof(dir)) == nullptr) return 1;
#endif
        printf("%s", dir);
    }
    else if (strcmp(mode, "streams") == 0)
    {
        fputs("out", stdout);
        fflush(stdout);
        fputs("err", stderr);
    }
    else if (strcmp(mode, "big") == 0)
    {
        for (int i = 0; i < BIG_SIZE; i++) putchar('x');
    }
    else if (strcmp(mode, "sleep") == 0)
    {
#if defined(_WIN32)
        Sleep(30000);
#else
        sleep(30);
#endif
    }

    return 0;
}

static struct uud_log_ctx *ctx;
static struct uud_process *proc;
static char                self[UUD_PATH_MAX];
static char                output[BIG_SIZE + 1024];
static uud_usize           passed, failed;

static void check(bool ok, const char *name)
{
    if (ok)
    {
        uud_log(ctx, UUD_LOG_LEVEL_INFO, "[PASS] process: %s", name);
        passed++;
    }
    else
    {
        uud_log(ctx, UUD_LOG_LEVEL_ERROR, "[FAIL] process: %s", name);
        failed++;
    }
}

/* spawn, consume when capturing, then wait */
static uud_err run(char *mode, char *value, struct uud_process_config *cfg)
{
    char *args[] = {self, "child", mode, value, nullptr};

    output[0] = UUD_CHAR_NULTERM;

    uud_err e = uud_process_spawn(proc, self, args, cfg);
    if (e != UUD_OK) return e;

    uud_err read_err = UUD_OK;

    if (cfg != nullptr && (cfg->flags & UUD_PROCESS_CAPTURE))
    {
        uud_sbuf sbuf = uud_string_buf_set(output, sizeof(output));
        read_err      = uud_process_output_consume(proc, &sbuf);
    }

    e = uud_process_wait(proc);

    return read_err != UUD_OK ? read_err : e;
}

static bool exited(uud_int code)
{ return !uud_process_is_running(proc) && uud_process_get_exit_code(proc) == code; }

static void test_exit_code(void)
{
    check(run("exit", "0", nullptr) == UUD_OK && exited(0), "exit code 0");
    check(run("exit", "7", nullptr) == UUD_OK && exited(7), "exit code 7");
}

static void test_capture(void)
{
    struct uud_process_config cap = {.flags = UUD_PROCESS_CAPTURE};

    check(run("echo", "a \"b\" c\\", &cap) == UUD_OK && strcmp(output, "[a \"b\" c\\]") == 0,
          "capture, argument with spaces, quotes and backslash");

    check(run("streams", nullptr, &cap) == UUD_OK && strstr(output, "out") != nullptr &&
              strstr(output, "err") != nullptr,
          "capture stdout and stderr");

    check(run("big", nullptr, &cap) == UUD_OK && strlen(output) == BIG_SIZE && exited(0),
          "capture more than a pipe buffer");

    struct uud_process_config silent = {.flags = UUD_PROCESS_CAPTURE | UUD_PROCESS_SILENT};

    check(run("echo", "x", &silent) == UUD_OK && strcmp(output, "[x]") == 0,
          "capture takes precedence over silent");
}

static void test_env_and_cwd(void)
{
    char *envp[] = {"UUD_TEST=hello", nullptr};

    struct uud_process_config env = {.envp = envp, .flags = UUD_PROCESS_CAPTURE};

    check(run("env", nullptr, &env) == UUD_OK && strcmp(output, "hello") == 0, "envp with capture");

    struct uud_process_config cwd = {.working_dir = WORKDIR, .flags = UUD_PROCESS_CAPTURE};

    check(run("cwd", nullptr, &cwd) == UUD_OK && strcmp(output, WORKDIR) == 0,
          "working_dir with capture");
}

static void test_stdout_path(void)
{
    struct uud_process_config cfg = {.stdout_path = OUT_FILE, .flags = UUD_PROCESS_SILENT};

    bool  ok = run("streams", nullptr, &cfg) == UUD_OK;
    FILE *f  = fopen(OUT_FILE, "rb");

    char got[16] = {0};

    if (f != nullptr)
    {
        uud_usize n = fread(got, 1, sizeof(got) - 1, f);
        ok          = ok && n == 3 && strcmp(got, "out") == 0;
        fclose(f);
    }

    check(ok && f != nullptr, "stdout_path gets stdout only");
    remove(OUT_FILE);
}

static void test_kill(void)
{
    char *args[] = {self, "child", "sleep", nullptr};

    struct uud_process_config cfg = {.flags = UUD_PROCESS_ASYNC};

    bool spawned = uud_process_spawn(proc, self, args, &cfg) == UUD_OK;

    check(spawned && uud_process_is_running(proc) && uud_process_get_pid(proc) > 0,
          "spawn async keeps the pid");
    check(spawned && uud_process_kill(proc) == UUD_OK && !uud_process_is_running(proc), "kill");
    check(uud_process_get_exit_code(proc) == 137, "exit code after kill");
    check(uud_process_wait(proc) == UUD_OK, "wait after kill");
}

static void test_errors(void)
{
    check(uud_process_get_exit_code(nullptr) == -1, "exit code of null process");

    char *args[] = {"uud-no-such-program", nullptr};

    check(uud_process_spawn(proc, args[0], args, nullptr) == ENOENT, "missing program");
    check(uud_process_spawn(proc, nullptr, args, nullptr) == UUD_ERR_NULLPTR, "null cmd");
}

static bool find_self(void)
{
#if defined(_WIN32)
    DWORD n = GetModuleFileNameA(nullptr, self, sizeof(self));
    return n > 0 && n < sizeof(self);
#else
    ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 1);
    if (n <= 0) return false;
    self[n] = UUD_CHAR_NULTERM;
    return true;
#endif
}

uud_i32 main(int argc, char **argv)
{
    if (argc > 2 && strcmp(argv[1], "child") == 0) return run_child(argc, argv);

    ctx = uud_log_ctx_create();

    if (!uud_log_ctx_active(ctx))
    {
        uud_log_ctx_destroy(&ctx);
        return 1;
    }

    uud_log_ctx_set_level(ctx, UUD_LOG_LEVEL_INFO);

    if (!find_self() || uud_process_create(&proc, nullptr) != UUD_OK)
    {
        uud_log(ctx, UUD_LOG_LEVEL_ERROR, "process test setup failed");
        uud_log_ctx_destroy(&ctx);
        return 1;
    }

    test_exit_code();
    test_capture();
    test_env_and_cwd();
    test_stdout_path();
    test_kill();
    test_errors();

    uud_log(ctx,
            UUD_LOG_LEVEL_INFO,
            "process: %llu passed, %llu failed",
            (unsigned long long) passed,
            (unsigned long long) failed);

    uud_process_destroy(&proc);
    uud_log_ctx_destroy(&ctx);

    return failed == 0 ? 0 : 1;
}
