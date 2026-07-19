# sigpipe

`sigpipe` is a small self-pipe wrapper around POSIX signal handling in C.

It is meant for compact command-line tools and daemons that want to fold
signal delivery into a `poll()`/`select()` loop instead of relying on
async-signal-unsafe code inside the handler itself:

- catch a fixed set of signals with one call
- get a pollable file descriptor back
- drain delivered signals one at a time, outside the handler
- no heap allocation

`sigpipe` targets POSIX systems (`sigaction()`, `pipe()`, `fcntl()`).

## Files

Copy these into your project:

```text
sigpipe.c
sigpipe.h
```

Then compile `sigpipe.c` with your program.

## Build

```sh
make
make check
```

The example program is built at:

```sh
examples/basic
```

## Basic Usage

```c
#include "sigpipe.h"

#include <poll.h>
#include <signal.h>

int main(void)
{
  const int signals[] = {SIGINT, SIGTERM, SIGALRM};

  if (!sigpipe_setup(signals, 3))
    return 1;

  struct pollfd pfd = {.fd = sigpipe_fd(), .events = POLLIN};

  for (;;) {
    if (poll(&pfd, 1, -1) < 0)
      continue;

    if (pfd.revents & POLLIN) {
      int signum;
      if (sigpipe_read(&signum)) {
        /* handle signum here, outside the signal handler */
      }
    }
  }
}
```

## How it works

`sigpipe_setup()` installs a `sigaction()` handler for each requested signal.
The handler writes a single byte (the signal number) into the write end of a
non-blocking, close-on-exec pipe; the read end is returned by `sigpipe_fd()`
so it can sit alongside other descriptors in a `poll()`/`select()` loop.
`sigpipe_read()` drains one byte (one signal) per call.

While the handler runs, the signals passed to `sigpipe_setup()` are blocked
(via `sa_mask`), so a burst of signals cannot re-enter the handler.

## Limits

- Maximum signals: 8.
- Only one `sigpipe` instance can be active per process — state is global,
  matching the usual single signal-handling lifecycle of a program. A second
  `sigpipe_setup()` call before `sigpipe_teardown()` fails with `EBUSY`.
- `sigpipe_teardown()` restores `SIG_DFL` for every installed signal and
  closes the pipe. It is safe to call even if setup failed or was never
  called.
- If the pipe fills up (more than the pipe buffer's worth of unread signals),
  further signals are silently dropped by the handler's best-effort write.
  This is fine for shutdown-style signals, since the pipe already has data
  and the reader will still wake up.

## License

MIT.
