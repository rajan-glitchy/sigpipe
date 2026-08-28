#ifndef SIGPIPE_H
#define SIGPIPE_H

/*

* sigpipe is a small self-pipe wrapper around signal handling.
*
* Callers give sigpipe_setup() a list of signal numbers to catch. Each
* caught signal writes one byte into an internal non-blocking pipe from
* the signal handler; the read end is exposed via sigpipe_fd() so it can
* be added to a poll()/select() loop alongside other file descriptors.
* sigpipe_read() then drains one pending signal at a time.
*
* Only one sigpipe instance can be active per process; state is global,
* matching the typical single signal-handling lifecycle of a program.
*
* This library targets POSIX systems (sigaction(), pipe(), fcntl()).
  */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Install handlers for the given signals and expose them through a
// pollable file descriptor. Only one sigpipe instance can be active at
// a time.
//
// Returns 1 on success, 0 on error (errno is set).
int sigpipe_setup(const int *signals, size_t count);

// Restore default handlers for the installed signals and close the
// internal pipe. Safe to call even if setup failed or was never called.
void sigpipe_teardown(void);

// Returns the file descriptor to poll() for readability, or -1 if
// setup failed or was not called.
//
// Gotcha: poll()/select(), unlike read()/write(), are not restarted by
// SA_RESTART. Every signal sigpipe_setup() catches interrupts poll()
// with EINTR -- including, and especially, the one you're waiting for.
// A poll() loop over this fd must retry on EINTR rather than treat it
// as a timeout; by the time it's interrupted, the byte is typically
// already sitting in the pipe, so the very next poll() call returns
// immediately with data ready. See examples/basic.c for a loop that
// gets this right.
int sigpipe_fd(void);

// Reads one pending signal. Returns 1 and fills out_signum, or 0 if no
// signal is currently available.
int sigpipe_read(int *out_signum);

#ifdef __cplusplus
}
#endif

#endif /* SIGPIPE_H */
