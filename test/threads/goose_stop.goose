// A library for the C host test/threads/goose_stop_host.c (run_tests.py's
// host_program task): after a goose_try call aborts, goose_stop ends its
// workers where they wait (a pool blocked in qget, a contained one among
// them, a worker waiting for another, and one that sleeps first and ends
// only once it reaches its qget), and goose_exit and goose_init start it
// again. As a fixture, main runs the pool once and stops it.
import os;

struct Job { n: i64 }
struct Done { n: i64 }

var started: i64[>..] = [];

// Doubles jobs until a negative one.
thread_fn pooled() {
    var going = true;
    while going {
        let j = qget<Job>();
        if j.n < 0 { going = false; } else { qput(Done { n: j.n * 2 }); }
    }
}

thread_fn sleeper() {
    sleep_ms(1000);
    let j = qget<Job>();
    qput(Done { n: j.n });
}

thread_fn child() {
    let j = qget<Job>();
    qput(Done { n: j.n });
}

thread_fn manager() {
    let id = thread_spawn(child);
    thread_wait(id);
}

export fn start_pool(n: i64) {
    for i in n { started.push(thread_spawn(pooled)); }
    started.push(thread_spawn_contained(pooled));
}

export fn start_others() {
    started.push(thread_spawn(sleeper));
    started.push(thread_spawn(manager));
}

export fn double_it(n: i64) -> i64 {
    qput(Job { n: n });
    return qget<Done>().n;
}

export fn stop_pool() {
    for i in started.len { qput(Job { n: -1 }); }
    for id in started { thread_wait(id); }
}

export fn workers() -> i64 { started.len }

export fn fail() { abort("failed on purpose"); }

fn main() {
    start_pool(1);
    print(double_it(21), " with ", workers(), " workers");
    stop_pool();
    print("main done");
}
