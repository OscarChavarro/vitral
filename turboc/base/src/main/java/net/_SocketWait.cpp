#include "java/net/_SocketWait.h"

// The C libraries of Linux before glibc 2 have no poll.h
#if defined(__linux__) && !(defined(__GLIBC__) && __GLIBC__ >= 2) && !defined(VITRAL_WITHOUT_POLL)
#define VITRAL_WITHOUT_POLL
#endif

#ifdef VITRAL_WITHOUT_POLL
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

int _SocketWait::untilReadable(int fd, int timeout)
{
    fd_set waiting;
    FD_ZERO(&waiting);
    FD_SET(fd, &waiting);
    struct timeval limit;
    limit.tv_sec = timeout / 1000;
    limit.tv_usec = (timeout % 1000) * 1000L;
    return ::select(fd + 1, &waiting, 0, 0, &limit);
}
#else
#include <poll.h>

int _SocketWait::untilReadable(int fd, int timeout)
{
    struct pollfd waiting;
    waiting.fd = fd;
    waiting.events = POLLIN;
    waiting.revents = 0;
    return ::poll(&waiting, 1, timeout);
}
#endif
