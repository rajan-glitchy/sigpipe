#include "sigpipe.h"

#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static int
expect_int(const char *name, int got, int want)
{
  if (got == want)
    return 0;

  fprintf(stderr, "%s: got %d, want %d\n", name, got, want);
  return 1;
}

static int
test_delivers_raised_signal(void)
{
  const int signals[] = {SIGUSR1, SIGUSR2};
  int signum = 0;
  int failed = 0;

  if (!sigpipe_setup(signals, 2)) {
    fprintf(stderr, "setup failed\n");
    return 1;
  }

  raise(SIGUSR2);

  /* The handler runs synchronously on delivery, so the byte is already
     in the pipe by the time raise() returns. */
  failed |= expect_int("read", sigpipe_read(&signum), 1);
  failed |= expect_int("signum", signum, SIGUSR2);
  failed |= expect_int("drained", sigpipe_read(&signum), 0);

  sigpipe_teardown();
  return failed;
}

static int
test_fd_invalid_before_setup_and_after_teardown(void)
{
  int failed = 0;

  failed |= expect_int("fd before setup", sigpipe_fd(), -1);

  const int signals[] = {SIGUSR1};
  if (!sigpipe_setup(signals, 1)) {
    fprintf(stderr, "setup failed\n");
    return 1;
  }

  failed |= expect_int("fd during setup", sigpipe_fd() >= 0, 1);

  sigpipe_teardown();

  failed |= expect_int("fd after teardown", sigpipe_fd(), -1);

  return failed;
}

static int
test_rejects_double_setup(void)
{
  const int signals[] = {SIGUSR1};
  int failed = 0;

  if (!sigpipe_setup(signals, 1)) {
    fprintf(stderr, "setup failed\n");
    return 1;
  }

  failed |= expect_int("second setup rejected", sigpipe_setup(signals, 1), 0);

  sigpipe_teardown();
  return failed;
}

static int
test_rejects_bad_count(void)
{
  const int signals[] = {SIGUSR1};
  int failed = 0;

  failed |= expect_int("zero count rejected", sigpipe_setup(signals, 0), 0);
  failed |= expect_int("too many rejected", sigpipe_setup(signals, 9), 0);

  return failed;
}

int
main(void)
{
  if (test_delivers_raised_signal())
    return 1;

  if (test_fd_invalid_before_setup_and_after_teardown())
    return 1;

  if (test_rejects_double_setup())
    return 1;

  if (test_rejects_bad_count())
    return 1;

  return 0;
}
