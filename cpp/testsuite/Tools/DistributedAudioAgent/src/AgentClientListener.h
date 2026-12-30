#ifndef __AGENT_CLIENT_LISTENER__
#define __AGENT_CLIENT_LISTENER__

#include "java/net/http/WebSocket.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Lets a thread wait for the connection and for each answer of the agent
*/
class AgentClientListener : public java::net::http::WebSocket::Listener
{
  private:
    java::ReentrantLock lock;
    /// OWN: deleted in the destructor.
    java::Condition *changed;
    // Protected by the lock
    bool connected;
    bool ended;
    bool answered;
    java::String answer;

    AgentClientListener(const AgentClientListener &other);
    AgentClientListener &operator=(const AgentClientListener &other);

    void end();

  public:
    AgentClientListener();
    ~AgentClientListener() override;
    void onOpen(java::net::http::WebSocket &socket) override;
    void onText(java::net::http::WebSocket &socket, const java::String &text) override;
    void onClose(java::net::http::WebSocket &socket, int statusCode, const java::String &reason) override;
    void onError(java::net::http::WebSocket &socket, const java::Throwable &error) override;

    /// @return false when there is no connection
    bool waitForConnection();

    /// @return false when the connection ended before the next answer
    bool waitForAnswer(java::String &text);
};

#endif
