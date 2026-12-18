/* The C host of goose_stop.goose, built by run_tests.py with the C the
   compiler writes for the program (--header): a goose_try call aborts
   while workers run, which keeps goose_exit from ending the program until
   goose_stop has ended them; goose_stop(0) finds the sleeping one still
   running, and a longer wait ends it at its qget. Then the program starts
   again and runs as before. With the argument "healthy", goose_stop on a
   program that has not failed is a runtime error. */
#include "goose_stop.h"
#include <stdio.h>
#include <string.h>

static void fail_call(void *ctx) {
    (void)ctx;
    fail();
}

int main(int argc, char **argv) {
    /* The runtime makes stdout unbuffered as it starts; this host's lines
       are to order with the program's from the first. */
    setvbuf(stdout, NULL, _IONBF, 0);
    goose_init(argc, argv);
    if (argc > 1 && !strcmp(argv[1], "healthy")) {
        goose_stop(0);
        puts("not reached");
        return 0;
    }
    start_pool(2);
    long long doubled = (long long)double_it(4);
    start_others();
    printf("double_it(4) = %lld, workers %lld\n", doubled, (long long)workers());
    const uint8_t *msg;
    int64_t len;
    printf("goose_try = %d\n", goose_try(fail_call, NULL, &msg, &len));
    printf("goose_stop(0) = %d\n", goose_stop(0));
    printf("goose_stop(10000) = %d\n", goose_stop(10000));
    goose_exit();
    goose_init(argc, argv);
    start_pool(2);
    printf("after restart: double_it(5) = %lld, workers %lld\n", (long long)double_it(5),
           (long long)workers());
    stop_pool();
    goose_exit();
    puts("host done");
    return 0;
}
