#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"

const char *GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED = "unselectAllElementsRequested";
const char *GuiViewerRequest::SELECT_ELEMENT_REQUESTED = "selectElementRequested";

GuiViewerRequest::GuiViewerRequest(const char *request, const String &elementName, const String &type):
    request(request), elementName(elementName), type(type)
{
}

GuiViewerRequest::GuiViewerRequest():
    request(UNSELECT_ALL_ELEMENTS_REQUESTED), elementName(), type()
{
}

GuiViewerRequest
GuiViewerRequest::unselectAllElementsRequested()
{
    return GuiViewerRequest();
}

GuiViewerRequest
GuiViewerRequest::selectElementRequested(const String &elementName, const String &type)
{
    return GuiViewerRequest(SELECT_ELEMENT_REQUESTED, elementName, type);
}

const String &
GuiViewerRequest::getRequest() const
{
    return request;
}

const String &
GuiViewerRequest::getElementName() const
{
    return elementName;
}

const String &
GuiViewerRequest::getType() const
{
    return type;
}

void
GuiViewerRequest::applyTo(GuiViewerListener *listener) const
{
    if ( listener == NULL ) {
        return;
    }
    if ( request.equals(SELECT_ELEMENT_REQUESTED) ) {
        listener->selectElementRequested(elementName, type);
    }
    else {
        listener->unselectAllElementsRequested();
    }
}

String
GuiViewerRequest::toJson() const
{
    String json("{\"request\":");

    GuiViewerCommand::appendText(json, request);
    if ( request.equals(SELECT_ELEMENT_REQUESTED) ) {
        json += ",\"elementName\":";
        GuiViewerCommand::appendText(json, elementName);
        json += ",\"type\":";
        GuiViewerCommand::appendText(json, type);
    }
    json += "}";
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
    const JsonNode *elementNameNode;
    const JsonNode *typeNode;

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    requestNode = root.get(String("request"));
    if ( requestNode == NULL || !requestNode->isString() ) {
        return reject(line, "it has no request");
    }
    if ( requestNode->asText().equals(UNSELECT_ALL_ELEMENTS_REQUESTED) ) {
        return new GuiViewerRequest();
    }
    if ( !requestNode->asText().equals(SELECT_ELEMENT_REQUESTED) ) {
        return reject(line, "the request is unknown");
    }
    elementNameNode = root.get(String("elementName"));
    typeNode = root.get(String("type"));
    if ( elementNameNode == NULL || !elementNameNode->isString() ||
         typeNode == NULL || !typeNode->isString() ) {
        return reject(line, "elementName or type is missing");
    }
    return new GuiViewerRequest(SELECT_ELEMENT_REQUESTED, elementNameNode->asText(), typeNode->asText());
}

BOOLEAN
GuiViewerRequest::equals(const GuiViewerRequest &other) const
{
    return request.equals(other.request) && elementName.equals(other.elementName) &&
           type.equals(other.type);
}

String
GuiViewerRequest::toString() const
{
    return toJson();
}
