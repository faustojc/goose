/* The C side of host_exit.goose: host_end calls what the host put in
   host_end_hook, which test/threads/host_exit.c sets to goose_exit, so
   that the program ends from C that its Goose code called. Built as a
   program of its own, the hook is unset and host_end does nothing. */
extern void (*host_end_hook)(void);
void (*host_end_hook)(void);
static inline void host_end(void) {
    if (host_end_hook) host_end_hook();
}
