#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/util/function/Consumer.h"

#include "application/TangibleInterfaceConnection.h"
#include "model/ApplicationModel.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.h"

namespace {
const char* RAY_CUBE_TANGIBLE_ELEMENT_ID = "rayCube1";

java::String trim(const java::String& text)
{
    return text.trim();
}
}

TangibleInterfaceConnection::TangibleInterfaceConnection(
    const java::Runnable& eventArrived, const java::String& serviceUrl)
    : serviceUrl(),
      client(nullptr),
      eventArrived(eventArrived),
      hasPendingEvent(false)
{
    pthread_mutex_init(&pendingMutex, nullptr);
    setServiceUrl(serviceUrl);
}

TangibleInterfaceConnection::~TangibleInterfaceConnection()
{
    delete client;
    client = nullptr;
    pthread_mutex_destroy(&pendingMutex);
}

const java::String& TangibleInterfaceConnection::getServiceUrl() const
{
    return serviceUrl;
}

void TangibleInterfaceConnection::setServiceUrl(const java::String& serviceUrl)
{
    java::String url = trim(serviceUrl);
    if ( !url.isEmpty() ) {
        this->serviceUrl = url;
    }
}

void TangibleInterfaceConnection::connect(
    const java::String& serviceUrl,
    const java::Consumer<bool>& connectionListener)
{
    setServiceUrl(serviceUrl);
    // Stops the previous client (and its thread) before the new one
    delete client;
    client = new TangibleInterfaceNetworkClient(this->serviceUrl.c_str());
    client->addListener(this);
    client->run(connectionListener);
}

void TangibleInterfaceConnection::tangibleInterfaceEventReceived(
    const TangibleInterfaceEvent& event)
{
    if ( !event.getId().equals(RAY_CUBE_TANGIBLE_ELEMENT_ID) ) {
        return;
    }
    pthread_mutex_lock(&pendingMutex);
    bool notify = !hasPendingEvent;
    pendingEvent = event;
    hasPendingEvent = true;
    pthread_mutex_unlock(&pendingMutex);
    if ( notify && eventArrived ) {
        eventArrived.run();
    }
}

bool TangibleInterfaceConnection::applyPendingEvent(ApplicationModel* model)
{
    pthread_mutex_lock(&pendingMutex);
    bool pending = hasPendingEvent;
    TangibleInterfaceEvent event = pendingEvent;
    hasPendingEvent = false;
    pthread_mutex_unlock(&pendingMutex);

    if ( !pending || model == nullptr || model->getRayGizmo() == nullptr ) {
        return false;
    }
    model->setWithVisualDebugRay(true);
    model->getRayGizmo()->setRollIndicatorEnabled(true);
    TangibleInterfaceEvent2RayGizmoMapper(model->getActiveCamera())
        .map(event, model->getRayGizmo());
    return true;
}
