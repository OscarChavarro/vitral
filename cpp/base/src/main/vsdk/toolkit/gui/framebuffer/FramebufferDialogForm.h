#ifndef __VITRAL_FRAMEBUFFER_DIALOG_FORM__
#define __VITRAL_FRAMEBUFFER_DIALOG_FORM__

#include "java/util/TreeMap.h"
#include "java/util/ArrayList.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialog.h"

class DialogTreeNode;
class FramebufferButton;
class FramebufferList;
class FramebufferTextField;
class Widget;
class WidgetDialog;
class WidgetDialogElement;

// The framebuffer presentation of a dialog definition (a WidgetDialog read from etc/gui/dialogs.json), as
// XtDialogHost and Gtk4DialogHost are for their toolkits: text inputs (with the message of their label above them)
// and trees fill the dialog from the top, buttons go to the row at its bottom. The framebuffer GUI has no context
// menus, so the action elements, which have no widget in the other toolkits, are buttons too. Rows and columns
// only group their children. The texts are the messages of the GUI context.
//
// The application owns the behavior: its listener receives every button and control response, and the dialog
// closes when a button is activated and the listener does not handle it.
class FramebufferDialogForm {
public:
    FramebufferDialogForm(const Widget &context, const WidgetDialog &definition);
    // Out of line: the maps are instantiated by the translation unit that includes TreeMap.txx.
    ~FramebufferDialogForm();
    FramebufferDialogForm(const FramebufferDialogForm &) = delete;
    FramebufferDialogForm &operator=(const FramebufferDialogForm &) = delete;

    FramebufferDialog &getDialog() { return dialog; }
    // False when the definition has elements the form cannot show (file choosers): they are left out.
    bool isComplete() const { return complete; }
    // The control of a binding or of an action, or null.
    /// BORROW (return): element of `i`; never deleted by the caller.
    FramebufferTextField *field(const java::String &binding) const;
    /// BORROW (return): element of `i`; never deleted by the caller.
    FramebufferList *tree(const java::String &binding) const;
    /// BORROW (return): element of `i`; never deleted by the caller.
    FramebufferButton *button(const java::String &action) const;
    // The action of a button of the form, or an empty text.
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    java::String actionOf(const FramebufferControl *controlRef) const;

    // Shows a tree in the list of a binding, expanded, without its root. The root must live while it is shown.
    void setTree(const java::String &binding, const DialogTreeNode &root);
    // The node of a row of the tree of a binding, or null.
    /// BORROW (return): element of a list; never deleted by the caller.
    const DialogTreeNode *node(const java::String &binding, int row) const;
    // The row of a node in the tree of a binding, or -1.
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    int rowOf(const java::String &binding, const DialogTreeNode *nodeRef) const;

    // Runs the dialog. Returns the action of the button that closed it, or an empty text.
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner); never deleted here.
    java::String run(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                     FramebufferDialogListener *listenerRef);

private:
    FramebufferDialog dialog;
    bool complete;
    /// BORROW: text fields owned by `dialog`; deleted with it.
    java::TreeMap<java::String, FramebufferTextField *> fields;
    /// BORROW: lists owned by `dialog`; deleted with it.
    java::TreeMap<java::String, FramebufferList *> trees;
    /// BORROW: nodes of the tree given to `setTree`; valid while that tree lives; never deleted
    /// here.
    java::TreeMap<java::String, java::ArrayList<const DialogTreeNode *> > rows;
    /// BORROW: buttons owned by `dialog`; deleted with it.
    java::TreeMap<java::String, FramebufferButton *> buttons;

    void build(const Widget &context, const WidgetDialogElement &element);
    void flatten(const java::String &binding, const DialogTreeNode &node, int depth);
};

#endif
