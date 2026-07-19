#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "sigpipe.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

#define SIGPIPE_MAX_SIGNALS 8

static int g_read_fd = -1;
static int g_write_fd = -1;
static int g_handler_installed = 0;
static int g_handled_signals[SIGPIPE_MAX_SIGNALS];
static size_t g_handled_count = 0;

static void
sigpipe_handler(int signum)
{
  const int fd = g_write_fd;

  if (fd < 0)
    return;

  const unsigned char value = (unsigned char)signum;

  ssize_t ret;
  do {
    ret = write(fd, &value, sizeof(value));
  } while (ret < 0 && errno == EINTR);
}

static int
set_nonblock(int fd)
{
  const int flags = fcntl(fd, F_GETFL, 0);

  if (flags < 0)
    return 0;

  return fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

static int
set_cloexec(int fd)
{
  const int flags = fcntl(fd, F_GETFD, 0);

  if (flags < 0)
    return 0;

  return fcntl(fd, F_SETFD, flags | FD_CLOEXEC) == 0;
}

static int
make_pipe(int fds[2])
{
  if (pipe(fds) != 0)
    return 0;

  /* Setting FD_CLOEXEC here (instead of atomically via pipe2()) is
     vulnerable to a race if another thread forks concurrently. */
  if (!set_cloexec(fds[0]) || !set_cloexec(fds[1]) || !set_nonblock(fds[0]) ||
      !set_nonblock(fds[1])) {
    close(fds[0]);
    close(fds[1]);
    fds[0] = -1;
    fds[1] = -1;
    return 0;
  }

  return 1;
}

int
sigpipe_setup(const int *signals, size_t count)
{
  size_t i;

  if (count == 0 || count > SIGPIPE_MAX_SIGNALS) {
    errno = EINVAL;
    return 0;
  }

  if (g_read_fd >= 0 || g_write_fd >= 0 || g_handler_installed) {
    errno = EBUSY;
    return 0;
  }

  int fds[2] = {-1, -1};
  if (!make_pipe(fds))
    return 0;

  g_read_fd = fds[0];
  g_write_fd = fds[1];

  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = &sigpipe_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;

  /* Block the handled signals while the handler runs so a burst of
     signals cannot re-enter the handler. */
  for (i = 0; i < count; i++)
    sigaddset(&sa.sa_mask, signals[i]);

  for (i = 0; i < count; i++) {
    if (sigaction(signals[i], &sa, NULL) != 0) {
      sigpipe_teardown();
      return 0;
    }

    g_handled_signals[i] = signals[i];
  }

  g_handled_count = count;
  g_handler_installed = 1;

  return 1;
}

void
sigpipe_teardown(void)
{
  size_t i;

  if (g_handler_installed) {
    struct sigaction sa;
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    for (i = 0; i < g_handled_count; i++)
      sigaction(g_handled_signals[i], &sa, NULL);

    g_handler_installed = 0;
    g_handled_count = 0;
  }

  if (g_write_fd >= 0) {
    close(g_write_fd);
    g_write_fd = -1;
  }

  if (g_read_fd >= 0) {
    close(g_read_fd);
    g_read_fd = -1;
  }
}

int
sigpipe_fd(void)
{
  return g_read_fd;
}

int
sigpipe_read(int *out_signum)
{
  unsigned char signum = 0;
  ssize_t n;

  if (g_read_fd < 0 || out_signum == NULL)
    return 0;

  n = read(g_read_fd, &signum, sizeof(signum));

  if (n == sizeof(signum)) {
    *out_signum = (int)signum;
    return 1;
  }

  return 0;
}
