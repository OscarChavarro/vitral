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
    Waits until a socket has something to read (a connection, for a server),
    or its end.
    @param timeout milliseconds
    @return a positive number when it has it, 0 if the time ended, or a
    negative one on an error, given by `errno`
    */
    static int untilReadable(int fd, int timeout);
};

#endif
