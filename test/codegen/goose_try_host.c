/* The C host of goose_try.goose, built by run_tests.py with the C the
   compiler writes for the program (--header): exports are called through
   goose_try, and a failed bounds check, an assert and an abort(msg) in them
   each end only that call, which returns 1 and the message. The program is
   then failed: goose_try returns 1 and says so without running the call,
   until goose_exit and goose_init start the program again, with its
   globals set up anew. With the argument "direct", an export called
   directly while the program is failed is a runtime error; with "nested",
   a goose_try inside another's call is. */
#include "goose_try.h"
#include <stdio.h>
#include <string.h>

enum { AT, CHECK, STOP, NESTED };

typedef struct {
    int what;
    gs_i64 arg, result;
} Call;

static gs_i64 xs[3] = { 5, 6, 7 };

static void run(void *ctx) {
    Call *c = (Call *)ctx;
    sl_i64 s = { xs, 3 };
    const uint8_t *msg;
    int64_t len;
    switch (c->what) {
    case AT: c->result = c_at(s, c->arg); break;
    case CHECK: c->result = c_check(c->arg); break;
    case STOP: c_stop(c->arg); break;
    case NESTED: {
        Call inner = { STOP, 0, 0 };
        goose_try(run, &inner, &msg, &len);
        break;
    }
    }
}

/* Calls through goose_try and prints the result, or the message with the
   file in its location as its name alone, which the compiler was given as a
   path. */
static int try_call(const char *name, int what, gs_i64 arg) {
    Call c = { what, arg, 0 };
    const uint8_t *msg = (const uint8_t *)"unset";
    int64_t len = -1;
    int failed = goose_try(run, &c, &msg, &len);
    if (!failed) {
        printf("%s(%lld) = %lld%s\n", name, (long long)arg, (long long)c.result,
               msg == NULL && len == 0 ? "" : " (with a message)");
        return 0;
    }
    int64_t open = len, file = len;
    while (open > 0 && msg[open - 1] != '(') open--;
    while (file > open && msg[file - 1] != '/' && msg[file - 1] != '\\') file--;
    printf("%s(%lld) failed: %.*s%.*s\n", name, (long long)arg, (int)open, (const char *)msg,
           (int)(len - file), (const char *)msg + file);
    return 1;
}

/* Ends the program and starts it again, as a host does after a failure. */
static void restart(int argc, char **argv) {
    goose_exit();
    goose_init(argc, argv);
}

int main(int argc, char **argv) {
    /* The runtime makes stdout unbuffered as it starts; this host's lines
       are to order with the program's from the first. */
    setvbuf(stdout, NULL, _IONBF, 0);
    goose_init(argc, argv);
    if (argc > 1 && !strcmp(argv[1], "nested")) {
        try_call("nested", NESTED, 0);
        puts("not reached");
        return 0;
    }
    try_call("at", AT, 2);
    try_call("at", AT, 3);
    if (argc > 1 && !strcmp(argv[1], "direct")) {
        printf("calls %lld\n", (long long)c_calls());
        puts("not reached");
        return 0;
    }
    /* Failed: refused without running, however often. */
    try_call("check", CHECK, 4);
    int refused = 0;
    for (int i = 0; i < 1000; i++) {
        Call c = { CHECK, 5, 0 };
        const uint8_t *msg;
        int64_t len;
        refused += goose_try(run, &c, &msg, &len) && c.result == 0;
    }
    printf("1000 more calls refused: %d\n", refused);
    restart(argc, argv);
    try_call("check", CHECK, 4);
    try_call("check", CHECK, 0);
    restart(argc, argv);
    try_call("stop", STOP, 1);
    restart(argc, argv);
    try_call("stop", STOP, 0);
    sl_i64 s = { xs, 3 };
    gs_i64 at1 = c_at(s, 1), check5 = c_check(5);
    printf("c_at(1) = %lld, c_check(5) = %lld, calls %lld\n", (long long)at1,
           (long long)check5, (long long)c_calls());
    goose_exit();
    puts("host done");
    return 0;
}
