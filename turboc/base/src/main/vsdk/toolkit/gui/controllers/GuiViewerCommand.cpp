#include <stdio.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

const char *const GuiViewerCommand::SELECT_ELEMENT = "selectElement";
const char *const GuiViewerCommand::UNSELECT_ALL_ELEMENTS = "unselectAllElements";

GuiViewerCommand::GuiViewerCommand(const char *commandRef, const String &elementName, const String &type):
    command(commandRef), elementName(elementName), type(type)
{
}

GuiViewerCommand::GuiViewerCommand():
    command(UNSELECT_ALL_ELEMENTS), elementName(), type()
{
}

GuiViewerCommand
GuiViewerCommand::selectElement(const String &elementName, const String &type)
{
    return GuiViewerCommand(SELECT_ELEMENT, elementName, type);
}

GuiViewerCommand
GuiViewerCommand::unselectAllElements()
{
    return GuiViewerCommand();
}

const String &
GuiViewerCommand::getCommand() const
{
    return command;
}

const String &
GuiViewerCommand::getElementName() const
{
    return elementName;
}

const String &
GuiViewerCommand::getType() const
{
    return type;
}

void
GuiViewerCommand::applyTo(GuiViewerController *controllerRef) const
{
    if ( controllerRef == NULL ) {
        return;
    }
    if ( command.equals(SELECT_ELEMENT) ) {
        controllerRef->selectElement(elementName, type);
    }
    else {
        controllerRef->unselectAllElements();
    }
}

void
GuiViewerCommand::appendText(String &json, const String &text)
{
    char escape[8];
    int i;

    json += "\"";
    for ( i = 0; i < text.length(); i++ ) {
        char c = text.charAt(i);
        if ( c == '"' ) {
            json += "\\\"";
        }
        else if ( c == '\\' ) {
            json += "\\\\";
        }
        else if ( c == '\n' ) {
            json += "\\n";
        }
        else if ( c == '\r' ) {
            json += "\\r";
        }
        else if ( c == '\t' ) {
            json += "\\t";
        }
        else if ( (unsigned char)c < 0x20 ) {
            sprintf(escape, "\\u%04x", (unsigned int)(unsigned char)c);
            json += escape;
        }
        else {
            escape[0] = c;
            escape[1] = '\0';
            json += escape;
        }
    }
    json += "\"";
}

String
GuiViewerCommand::toJson() const
{
    String json("{\"command\":");

    appendText(json, command);
    if ( command.equals(SELECT_ELEMENT) ) {
        json += ",\"elementName\":";
        appendText(json, elementName);
        json += ",\"type\":";
        appendText(json, type);
    }
    json += "}";
    return json;
}

GuiViewerCommand *
GuiViewerCommand::reject(const String &line, const char *reasonRef)
{
    String message("Ignoring the command line \"");

    message += line;
    message += "\": ";
    message += reasonRef;
    Logger::reportMessage("GuiViewerCommand", Logger::WARNING, "fromJson", message);
    return NULL;
}

GuiViewerCommand *
GuiViewerCommand::fromJson(const String &line)
{
    ObjectMapper mapper;
    JsonNode root = mapper.readTree(line);
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *commandNodeRef;
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *elementNameNodeRef;
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *typeNodeRef;
    String name;

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    commandNodeRef = root.get(String("command"));
    if ( commandNodeRef == NULL || !commandNodeRef->isString() ) {
        return reject(line, "it has no command");
    }
    name = commandNodeRef->asText();
    if ( name.equals(UNSELECT_ALL_ELEMENTS) ) {
        return new GuiViewerCommand();
    }
    if ( !name.equals(SELECT_ELEMENT) ) {
        return reject(line, "the command is unknown");
    }
    elementNameNodeRef = root.get(String("elementName"));
    typeNodeRef = root.get(String("type"));
    if ( elementNameNodeRef == NULL || !elementNameNodeRef->isString() ||
         typeNodeRef == NULL || !typeNodeRef->isString() ) {
        return reject(line, "elementName or type is missing");
    }
    return new GuiViewerCommand(SELECT_ELEMENT, elementNameNodeRef->asText(), typeNodeRef->asText());
}

BOOLEAN
GuiViewerCommand::equals(const GuiViewerCommand &other) const
{
    return command.equals(other.command) && elementName.equals(other.elementName) &&
           type.equals(other.type);
}

String
GuiViewerCommand::toString() const
{
    return toJson();
}
