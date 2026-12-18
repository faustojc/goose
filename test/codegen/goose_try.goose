// The exports a C host calls through goose_try: test/codegen/goose_try_host.c
// (run_tests.py's host_program task) has a failed bounds check, an assert
// and an abort(msg) in them end only the call that hit it, and calls them
// again after goose_exit and goose_init, which set `calls` up anew. As a
// fixture, main calls each once without failing.

var calls: i64;

export "c_at" fn at(xs: const i64[:], i: i64) -> i64 {
    calls += 1;
    return xs[i];
}

// Aborts with items on a local growable array, which the next call's start
// at the bottom of the data stacks leaves no trace of.
export "c_check" fn check(n: i64) -> i64 {
    calls += 1;
    var held: i64[>..] = [];
    for i in 50 { held.push(i); }
    assert(n > 0);
    return n * 2 + held.len;
}

export "c_stop" fn stop(n: i64) {
    calls += 1;
    if n > 0 { abort("stop asked to stop"); }
}

export "c_calls" fn count() -> i64 { calls }

fn main() {
    let xs: i64[3] = [5, 6, 7];
    print(at(xs, 2), " ", check(4));
    stop(0);
    print("main: calls ", count());
}
