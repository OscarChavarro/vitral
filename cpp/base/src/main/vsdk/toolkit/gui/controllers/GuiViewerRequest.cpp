#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

const char* const GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED =
    "unselectAllElementsRequested";

GuiViewerRequest::GuiViewerRequest(const java::String& request)
    : request(request)
{
}

GuiViewerRequest GuiViewerRequest::unselectAllElementsRequested()
{
    return GuiViewerRequest(UNSELECT_ALL_ELEMENTS_REQUESTED);
}

const java::String& GuiViewerRequest::getRequest() const
{
    return request;
}

void GuiViewerRequest::applyTo(GuiViewerListener* listener) const
{
    listener->unselectAllElementsRequested();
}

java::String GuiViewerRequest::toJson() const
{
    return java::String("{\"request\":\"") + request + "\"}";
}

GuiViewerRequest* GuiViewerRequest::fromJson(const java::String& line)
{
    jackson::databind::ObjectMapper mapper;
    jackson::databind::JsonNode root = mapper.readTree(line);

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    const jackson::databind::JsonNode* name = root.get("request");
    if ( name == nullptr || !name->isString() ) {
        return reject(line, "it has no request");
    }
    if ( !name->asText().equals(UNSELECT_ALL_ELEMENTS_REQUESTED) ) {
        return reject(line, "the request is unknown");
    }
    return new GuiViewerRequest(unselectAllElementsRequested());
}

GuiViewerRequest* GuiViewerRequest::reject(const java::String& line,
                                           const char* reason)
{
    Logger::reportMessage(java::String(), Logger::WARNING,
        "GuiViewerRequest.fromJson",
        java::String("Ignoring the request line \"") + line + "\": " +
        reason);
    return nullptr;
}

bool GuiViewerRequest::equals(const GuiViewerRequest& other) const
{
    return request.equals(other.request);
}

bool GuiViewerRequest::operator==(const GuiViewerRequest& other) const
{
    return equals(other);
}

java::String GuiViewerRequest::toString() const
{
    return toJson();
}
