#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

/// OWN (return): new object; the caller deletes it.
static WidgetMenuElement *
readMenuElement(const jackson::databind::JsonNode &node, Widget &widget) {
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const jackson::databind::JsonNode *typeRef = node.get("type");
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const jackson::databind::JsonNode *nameRef = node.get("name");
    if (!typeRef || !typeRef->isString()) {
        return nullptr;
    }
    if (typeRef->asText().equals("menu")) {
        /// OWN: returned to the caller.
        WidgetMenu *menu = new WidgetMenu(&widget);
        if (nameRef && nameRef->isString()) {
            menu->setName(nameRef->asText());
        }
        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const jackson::databind::JsonNode *childrenRef = node.get("children");
        if (childrenRef && childrenRef->isArray()) {
            for (long i = 0; i < childrenRef->size(); i++) {
                /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
                const jackson::databind::JsonNode *childRef = childrenRef->get(i);
                /// OWN: handed to list `children`.
                WidgetMenuElement *element = childRef ? readMenuElement(*childRef, widget) : nullptr;
                if (element) {
                    menu->addChild(element);
                }
            }
        }
        return menu;
    }
    if (typeRef->asText().equals("item")) {
        /// OWN: returned to the caller.
        WidgetMenuItem *item = new WidgetMenuItem(&widget);
        if (nameRef && nameRef->isString()) {
            item->setName(nameRef->asText());
        }
        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const jackson::databind::JsonNode *modifiersRef = node.get("modifiers");
        if (modifiersRef && modifiersRef->isArray()) {
            for (long i = 0; i < modifiersRef->size(); i++) {
                /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
                const jackson::databind::JsonNode *modifierRef = modifiersRef->get(i);
                if (modifierRef && modifierRef->isString()) {
                    item->addModifier(modifierRef->asText());
                }
            }
        }
        return item;
    }
    return nullptr;
}

bool
FramebufferMenuReader::read(const java::String &json, Widget &widget) {
    if (widget.getMenubar()) {
        return false;
    }
    jackson::databind::ObjectMapper mapper;
    jackson::databind::JsonNode root = mapper.readTree(json);
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const jackson::databind::JsonNode *barRef = root.get("menubar");
    if (!barRef || !barRef->isObject()) {
        return false;
    }
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const jackson::databind::JsonNode *typeRef = barRef->get("type");
    if (!typeRef || !typeRef->asText().equals("menu")) {
        return false;
    }
    widget.setMenubar(static_cast<WidgetMenu *>(readMenuElement(*barRef, widget)));
    return widget.getMenubar() != nullptr;
}
