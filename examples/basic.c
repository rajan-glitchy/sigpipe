#include "sigpipe.h"

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int
main(void)
{
  const int signals[] = {SIGINT, SIGTERM, SIGALRM};

  if (!sigpipe_setup(signals, 3)) {
    fprintf(stderr, "setup failed: %s\n", strerror(errno));
    return 1;
  }

  alarm(1);

  struct pollfd pfd = {
      .fd = sigpipe_fd(),
      .events = POLLIN,
      .revents = 0,
  };

  int signum = 0;

  for (;;) {
    int ret = poll(&pfd, 1, 2000);

    if (ret < 0) {
      /* poll() isn't SA_RESTART-safe: the signal we're waiting for
         interrupts it too. Retry -- see sigpipe_fd()'s doc comment. */
      if (errno == EINTR)
        continue;

      fprintf(stderr, "poll error: %s\n", strerror(errno));
      sigpipe_teardown();
      return 1;
    }

    if (ret == 0) {
      fprintf(stderr, "poll timeout\n");
      sigpipe_teardown();
      return 1;
    }

    if (pfd.revents & POLLIN) {
      if (sigpipe_read(&signum)) {
        printf("got signal %d\n", signum);

        if (signum == SIGALRM) {
          sigpipe_teardown();
          return 0;
        }
      }
    }
  }
}
