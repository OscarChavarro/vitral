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

int _SocketWait::untilReadable(int fd, int wakeUpFd, int timeout)
{
    fd_set waiting;
    FD_ZERO(&waiting);
    FD_SET(fd, &waiting);
    if ( wakeUpFd >= 0 ) {
        FD_SET(wakeUpFd, &waiting);
    }
    struct timeval limit;
    limit.tv_sec = timeout / 1000;
    limit.tv_usec = (timeout % 1000) * 1000L;
    const int ready = ::select((fd > wakeUpFd ? fd : wakeUpFd) + 1, &waiting, 0, 0,
        timeout < 0 ? 0 : &limit);
    if ( ready <= 0 ) {
        return ready;
    }
    return wakeUpFd >= 0 && FD_ISSET(wakeUpFd, &waiting) ? WOKEN_UP : 1;
}
#else
#include <poll.h>

int _SocketWait::untilReadable(int fd, int wakeUpFd, int timeout)
{
    struct pollfd waiting[2];
    waiting[0].fd = fd;
    waiting[0].events = POLLIN;
    waiting[0].revents = 0;
    waiting[1].fd = wakeUpFd;
    waiting[1].events = POLLIN;
    waiting[1].revents = 0;
    const int ready = ::poll(waiting, wakeUpFd >= 0 ? 2 : 1, timeout);
    if ( ready <= 0 ) {
        return ready;
    }
    return waiting[1].revents != 0 ? WOKEN_UP : 1;
}
#endif
