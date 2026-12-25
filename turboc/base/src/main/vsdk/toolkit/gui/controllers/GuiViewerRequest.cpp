#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"

const char *const GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED = "unselectAllElementsRequested";
const char *const GuiViewerRequest::SELECT_ELEMENT_REQUESTED = "selectElementRequested";

GuiViewerRequest::GuiViewerRequest(const char *requestRef, const String &elementName, const String &type):
    request(requestRef), elementName(elementName), type(type)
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
GuiViewerRequest::applyTo(GuiViewerListener *listenerRef) const
{
    if ( listenerRef == NULL ) {
        return;
    }
    if ( request.equals(SELECT_ELEMENT_REQUESTED) ) {
        listenerRef->selectElementRequested(elementName, type);
    }
    else {
        listenerRef->unselectAllElementsRequested();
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
GuiViewerRequest::reject(const String &line, const char *reasonRef)
{
    String message("Ignoring the request line \"");

    message += line;
    message += "\": ";
    message += reasonRef;
    Logger::reportMessage("GuiViewerRequest", Logger::WARNING, "fromJson", message);
    return NULL;
}

GuiViewerRequest *
GuiViewerRequest::fromJson(const String &line)
{
    ObjectMapper mapper;
    JsonNode root = mapper.readTree(line);
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *requestNodeRef;
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *elementNameNodeRef;
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *typeNodeRef;

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    requestNodeRef = root.get(String("request"));
    if ( requestNodeRef == NULL || !requestNodeRef->isString() ) {
        return reject(line, "it has no request");
    }
    if ( requestNodeRef->asText().equals(UNSELECT_ALL_ELEMENTS_REQUESTED) ) {
        return new GuiViewerRequest();
    }
    if ( !requestNodeRef->asText().equals(SELECT_ELEMENT_REQUESTED) ) {
        return reject(line, "the request is unknown");
    }
    elementNameNodeRef = root.get(String("elementName"));
    typeNodeRef = root.get(String("type"));
    if ( elementNameNodeRef == NULL || !elementNameNodeRef->isString() ||
         typeNodeRef == NULL || !typeNodeRef->isString() ) {
        return reject(line, "elementName or type is missing");
    }
    return new GuiViewerRequest(SELECT_ELEMENT_REQUESTED, elementNameNodeRef->asText(), typeNodeRef->asText());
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
