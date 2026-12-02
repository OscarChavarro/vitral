#ifndef __WEB_SERVICE_SERVER__
#define __WEB_SERVICE_SERVER__

#include "java/util/ArrayList.txx"
#include <atomic>
#include <pthread.h>

#include "java/net/ServerSocket.h"

class MarkerEventBus;
class WebServiceClient;

struct WebServiceConfig {
    int port = 8090;
    const char* path = "/v1/values";
    int streamHz = 30;
};

class WebServiceServer {
public:
    explicit WebServiceServer(const WebServiceConfig& cfg, MarkerEventBus* bus);
    ~WebServiceServer();

    bool start();
    void requestStop();

private:
    struct ClientThreadArg {
        WebServiceServer* server;
        java::net::Socket* socket;
    };

    static void* clientThreadEntry(void* arg);
    void handleClient(java::net::Socket* socket);

    WebServiceConfig config;
    MarkerEventBus* bus;
    std::atomic<bool> shouldStop_{false};
    java::net::ServerSocket* serverSocket_{nullptr};
    pthread_mutex_t serverSocketMutex = PTHREAD_MUTEX_INITIALIZER;
    java::ArrayList<pthread_t> clientThreads;
    pthread_mutex_t clientThreadsMutex = PTHREAD_MUTEX_INITIALIZER;
};

#endif
