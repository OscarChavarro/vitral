#ifndef __WEB_SOCKET_MESSAGE_HANDLER__
#define __WEB_SOCKET_MESSAGE_HANDLER__

#include "java/lang/String.h"

/**
What a program does with the messages of the clients of a `WebSocketServer`
*/
class WebSocketMessageHandler {
public:
    virtual ~WebSocketMessageHandler();

    /**
    It is called from the thread of each client, several at the same time when
    there are several clients.
    @return the answer for that client, or an empty text for none
    */
    virtual java::String handleText(const java::String &message) = 0;
};

#endif
