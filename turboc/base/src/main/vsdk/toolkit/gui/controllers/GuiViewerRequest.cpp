#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"

const char *GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED = "unselectAllElementsRequested";

GuiViewerRequest::GuiViewerRequest(const char *request):
    request(request)
{
}

GuiViewerRequest::GuiViewerRequest():
    request(UNSELECT_ALL_ELEMENTS_REQUESTED)
{
}

GuiViewerRequest
GuiViewerRequest::unselectAllElementsRequested()
{
    return GuiViewerRequest();
}

const String &
GuiViewerRequest::getRequest() const
{
    return request;
}

void
GuiViewerRequest::applyTo(GuiViewerListener *listener) const
{
    if ( listener == NULL ) {
        return;
    }
    listener->unselectAllElementsRequested();
}

String
GuiViewerRequest::toJson() const
{
    String json("{\"request\":\"");

    json += request;
    json += "\"}";
    return json;
}

GuiViewerRequest *
GuiViewerRequest::reject(const String &line, const char *reason)
{
    String message("Ignoring the request line \"");

    message += line;
    message += "\": ";
    message += reason;
    Logger::reportMessage("GuiViewerRequest", Logger::WARNING, "fromJson", message);
    return NULL;
}

GuiViewerRequest *
GuiViewerRequest::fromJson(const String &line)
{
    ObjectMapper mapper;
    JsonNode root = mapper.readTree(line);
    const JsonNode *requestNode;

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    requestNode = root.get(String("request"));
    if ( requestNode == NULL || !requestNode->isString() ) {
        return reject(line, "it has no request");
    }
    if ( !requestNode->asText().equals(UNSELECT_ALL_ELEMENTS_REQUESTED) ) {
        return reject(line, "the request is unknown");
    }
    return new GuiViewerRequest();
}

BOOLEAN
GuiViewerRequest::equals(const GuiViewerRequest &other) const
{
    return request.equals(other.request);
}

String
GuiViewerRequest::toString() const
{
    return toJson();
}
