/* The C host of host_exit.goose, built by run_tests.py with the C the
   compiler writes for the program (--header): the program is started, used
   and ended three times over, each round finding nothing of the last (main's
   line shows the globals fresh, and the queue is empty again). With an
   argument, the last round ends it as is a runtime error: "live" while a
   worker of it still runs, "thread" on another thread of the host's, and
   "inside" from C that its Goose code called. */
#include "host_exit.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

/* Set in the program's C by its sidecar, host_exit_hook.h. */
extern void (*host_end_hook)(void);

#ifdef _WIN32
static DWORD WINAPI end_elsewhere(LPVOID arg) { (void)arg; goose_exit(); return 0; }
#else
static void *end_elsewhere(void *arg) { (void)arg; goose_exit(); return NULL; }
#endif

/* Ends the program on a thread of the host's other than goose_init's. */
static void exit_on_other_thread(void) {
#ifdef _WIN32
    HANDLE t = CreateThread(NULL, 0, end_elsewhere, NULL, 0, NULL);
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
#else
    pthread_t t;
    pthread_create(&t, NULL, end_elsewhere, NULL);
    pthread_join(t, NULL);
#endif
    puts("goose_exit on another thread returned");
}

int main(int argc, char **argv) {
    const char *how = argc > 1 ? argv[1] : "";
    /* The runtime makes stdout unbuffered as it starts; this host's lines
       are to order with the program's from the first. */
    setvbuf(stdout, NULL, _IONBF, 0);
    goose_exit();   /* nothing is started yet: it does nothing */
    for (int round = 0; round < 3; round++) {
        goose_init(argc, argv);
        goose_init(argc, argv);   /* a second call does nothing */
        long long a = (long long)bump();
        long long b = (long long)bump();
        printf("round %d: %lld %lld\n", round, a, b);
        if (round == 2) {
            if (!strcmp(how, "live")) park();
            if (!strcmp(how, "thread")) exit_on_other_thread();
            if (!strcmp(how, "inside")) {
                host_end_hook = goose_exit;
                end_inside();
            }
        }
        goose_exit();
    }
    puts("host done");
    return 0;
}
