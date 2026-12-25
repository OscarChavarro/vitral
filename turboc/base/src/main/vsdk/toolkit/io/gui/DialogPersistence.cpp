#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "java/io/InputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"
#include "vsdk/toolkit/common/Cpp98Support.h"


static void invalid(const String& message)
{
    throw IllegalArgumentException(message);
}

static BOOLEAN isBlank(const String& text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    for ( const char* cRef = text.c_str(); *cRef != '\0'; cRef++ ) {
        if ( strchr(" \t\r\n", *cRef) == NULL ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
@return the text of a non blank string field, or an empty string (null in
Java)
*/
/// BORROW: `fieldRef`: valid during the call; never deleted here.
static String optional(const JsonNode& node, const char* fieldRef)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* valueRef = node.get(fieldRef);
    if ( valueRef == NULL || !valueRef->isString() ) {
        return "";
    }
    String text = valueRef->asText();
    if ( isBlank(text) ) {
        return "";
    }
    return text;
}

/// BORROW: `fieldRef`: valid during the call; never deleted here.
static String required(const JsonNode& node, const char* fieldRef,
                       const String& path)
{
    String value = optional(node, fieldRef);
    if ( value.isEmpty() ) {
        invalid(path + ": missing " + fieldRef);
    }
    return value;
}

/// BORROW: `kindsRef`: valid during the call; never deleted here.
static BOOLEAN isOneOf(const String& kind, const char* const* kindsRef)
{
    for ( int i = 0; kindsRef[i] != NULL; i++ ) {
        if ( kind.equals(kindsRef[i]) ) {
            return TRUE;
        }
    }
    return FALSE;
}

static WidgetDialogElement element(const JsonNode& node, const String& path,
                                   TreeSet<String>& ids)
{
    /// BORROW: string constants; never deleted.
    static const char* const KINDS[] = { "column", "row", "textInput",
        "button", "tree", "action", "fileChooser", "fileFilter", "slider",
        "label", "checkbox", NULL };
    /// BORROW: string constants; never deleted.
    static const char* const BOUND_KINDS[] = { "textInput", "tree",
        "fileFilter", "slider", "label", "checkbox", NULL };
    /// BORROW: string constants; never deleted.
    static const char* const ACTION_KINDS[] = { "button", "action", NULL };

    String kind = required(node, "kind", path);
    if ( !isOneOf(kind, KINDS) ) {
        invalid(path + ": unsupported kind " + kind);
    }
    String id = optional(node, "id");
    if ( !id.isEmpty() && !ids.add(id) ) {
        invalid(path + ": duplicate element id " + id);
    }
    String binding = optional(node, "binding");
    String action = optional(node, "action");
    if ( isOneOf(kind, BOUND_KINDS) && binding.isEmpty() ) {
        invalid(path + ": missing binding");
    }
    if ( isOneOf(kind, ACTION_KINDS) && action.isEmpty() ) {
        invalid(path + ": missing action");
    }
    ArrayList<WidgetDialogElement> children;
    const JsonNode& childNodes = node.path("children");
    if ( childNodes.isArray() ) {
        for ( long i = 0; i < childNodes.size(); i++ ) {
            children.add(element(*childNodes.get(i),
                path + ".children[" + Cpp98Support::toString(i) + "]", ids));
        }
    }
    return WidgetDialogElement(kind, id, optional(node, "labelKey"),
                               binding, action, children);
}

/**
As `ObjectMapper.readTree`, but a source that is not JSON is an
`IllegalArgumentException`, as the other errors of the definitions.
*/
/// BORROW: `sourceRef`: valid during the call; never deleted here.
static JsonNode readTree(InputStream* sourceRef)
{
    ObjectMapper json;
    JsonNode root = json.readTree(sourceRef);
    if ( !json.getReadProblem().isEmpty() ) {
        invalid("dialogs.json: " + json.getReadProblem());
    }
    return root;
}

void DialogPersistence::importDialogs(InputStream* sourceRef, Widget* widgetRef)
{
    JsonNode root = readTree(sourceRef);
    if ( root.path("schemaVersion").asInt(-1) != 1 ) {
        invalid("dialogs.json: unsupported schemaVersion");
    }
    const JsonNode& dialogs = root.path("dialogs");
    if ( !dialogs.isArray() ) {
        invalid("dialogs.json: dialogs must be an array");
    }

    TreeSet<String> ids;
    for ( long i = 0; i < dialogs.size(); i++ ) {
        String path = "dialogs[" + Cpp98Support::toString(i) + "]";
        const JsonNode& node = *dialogs.get(i);
        String id = required(node, "id", path);
        if ( !ids.add(id) ||
             widgetRef->getDialogById(id) != NULL ) {
            invalid(path + ": duplicate dialog id " + id);
        }
        String titleKey = required(node, "titleKey", path);
        BOOLEAN modal = node.path("modal").asBoolean(FALSE);
        const JsonNode& content = node.path("content");
        if ( !content.isArray() ) {
            invalid(path + ".content: expected array");
        }
        // C++ port note: the elements are read before the dialog is created,
        // so that an invalid element does not leave a dialog without owner
        TreeSet<String> elementIds;
        ArrayList<WidgetDialogElement> elements;
        long j;
        for ( j = 0; j < content.size(); j++ ) {
            elements.add(element(*content.get(j),
                path + ".content[" + Cpp98Support::toString(j) + "]", elementIds));
        }

        /// OWN: handed to list `dialogList`.
        WidgetDialog* dialog = new WidgetDialog();
        dialog->setId(id);
        dialog->setTitleKey(titleKey);
        dialog->setModal(modal);
        for ( j = 0; j < elements.size(); j++ ) {
            dialog->addElement(elements.get(j));
        }
        widgetRef->addDialog(dialog);
    }
}
