#ifndef __SOCKET_WAIT__
#define __SOCKET_WAIT__

/**
The wait with a time limit of `Socket` and `ServerSocket` (internal to them).

C++ port note: legacy systems do not have the option SO_RCVTIMEO of the
sockets, and some of them do not have `poll` either.
*/
class _SocketWait {
  public:
    /**
    What `untilReadable` gives when the other descriptor ended the wait.
    */
    enum { WOKEN_UP = 2 };

    /**
    Waits until a socket has something to read (a connection, for a server),
    or its end.
    @param wakeUpFd descriptor that ends the wait when it has something to
    read, or -1
    @param timeout milliseconds, or -1 to wait without limit
    @return 1 when the socket has it, `WOKEN_UP` when `wakeUpFd` has it, 0 if
    the time ended, or a negative number on an error, given by `errno`
    */
    static int untilReadable(int fd, int wakeUpFd, int timeout);
};

#endif
