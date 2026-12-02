#ifndef __WEB_SERVICE_CLIENT__
#define __WEB_SERVICE_CLIENT__

#include <chrono>

#include "java/net/Socket.h"
#include "webservice/WebSocketProtocol.hpp"
#include "webservice/WebServiceServer.hpp"

class MarkerEventBus;

class WebServiceClient {
public:
    // Takes the ownership of the accepted socket
    WebServiceClient(java::net::Socket* clientSocket, const WebServiceConfig& cfg, MarkerEventBus* bus);
    ~WebServiceClient();

    void serve();

private:
    WebServiceClient(const WebServiceClient&);
    WebServiceClient& operator=(const WebServiceClient&);

    java::net::Socket* socket;
    WebSocketProtocol protocol;
    WebServiceConfig config;
    MarkerEventBus* bus;
};

#endif
