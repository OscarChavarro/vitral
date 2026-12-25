#include <stddef.h>
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

/// OWN (return): new object; the caller deletes it.
static WidgetMenuElement *
readMenuElement(const JsonNode &node, Widget &widget)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *typeRef = node.get(String("type"));
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *nameRef = node.get(String("name"));
    if ( !typeRef || !typeRef->isString() ) {
        return NULL;
    }
    long i;
    if ( typeRef->asText().equals("menu") ) {
        /// OWN: returned to the caller.
        WidgetMenu *menu = new WidgetMenu(&widget);
        if ( nameRef && nameRef->isString() ) {
            menu->setName(nameRef->asText());
        }
        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const JsonNode *childrenRef = node.get(String("children"));
        if ( childrenRef && childrenRef->isArray() ) {
            for ( i = 0; i < childrenRef->size(); i++ ) {
                /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
                const JsonNode *childRef = childrenRef->get(i);
                /// OWN: handed to list `children`.
                WidgetMenuElement *element = childRef ? readMenuElement(*childRef, widget) : (WidgetMenuElement *)NULL;
                if ( element ) {
                    menu->addChild(element);
                }
            }
        }
        return menu;
    }
    if ( typeRef->asText().equals("item") ) {
        /// OWN: returned to the caller.
        WidgetMenuItem *item = new WidgetMenuItem(&widget);
        if ( nameRef && nameRef->isString() ) {
            item->setName(nameRef->asText());
        }
        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const JsonNode *modifiersRef = node.get(String("modifiers"));
        if ( modifiersRef && modifiersRef->isArray() ) {
            for ( i = 0; i < modifiersRef->size(); i++ ) {
                /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
                const JsonNode *modifierRef = modifiersRef->get(i);
                if ( modifierRef && modifierRef->isString() ) {
                    item->addModifier(modifierRef->asText());
                }
            }
        }
        return item;
    }
    return NULL;
}

BOOLEAN
FramebufferMenuReader::read(const String &json, Widget &widget)
{
    if ( widget.getMenubar() ) {
        return FALSE;
    }
    ObjectMapper mapper;
    JsonNode root = mapper.readTree(json);
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *barRef = root.get(String("menubar"));
    if ( !barRef || !barRef->isObject() ) {
        return FALSE;
    }
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *typeRef = barRef->get(String("type"));
    if ( !typeRef || !typeRef->asText().equals("menu") ) {
        return FALSE;
    }
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *messagesRef = root.get(String("messages"));
    // Turbo C++ 3.0 cannot destroy String temporaries of a conditional expression
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *resolutionRef = NULL;
    if ( messagesRef ) {
        resolutionRef = messagesRef->get(String("IDM_RESOLUTION"));
    }
    if ( resolutionRef && resolutionRef->isString() ) {
        widget.addMessage(String("IDM_RESOLUTION"), resolutionRef->asText());
    }
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode *viewRef = NULL;
    if ( messagesRef ) {
        viewRef = messagesRef->get(String("IDM_VIEW_MENU"));
    }
    if ( viewRef && viewRef->isString() ) {
        widget.addMessage(String("IDM_VIEW_MENU"), viewRef->asText());
    }
    widget.setMenubar((WidgetMenu *)readMenuElement(*barRef, widget));
    return widget.getMenubar() != NULL;
}
