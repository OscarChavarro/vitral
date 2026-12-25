#include "java/lang/String.h"
#include "java/util/TreeMap.txx"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferButton.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialogForm.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferLabel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferList.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTextField.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"

FramebufferDialogForm::FramebufferDialogForm(const Widget &context, const WidgetDialog &definition)
    : dialog(context.getMessage(definition.getTitleKey())), complete(true) {
    // The first button is the default one; a cancel or close action answers Escape (see build()).
    for ( long elementIndex = 0; elementIndex < definition.getElements().size(); elementIndex++ ) {
        const WidgetDialogElement &element = definition.getElements().get(elementIndex);
        build(context, element);
    }
}

FramebufferDialogForm::~FramebufferDialogForm() {}

void
FramebufferDialogForm::build(const Widget &context, const WidgetDialogElement &element) {
    const java::String &kind = element.getKind();
    if (kind.equals("row") || kind.equals("column")) {
        for ( long childIndex = 0; childIndex < element.getChildren().size(); childIndex++ ) {
            const WidgetDialogElement &child = element.getChildren().get(childIndex);
            build(context, child);
        }
    } else if (kind.equals("textInput")) {
        if (!element.getLabelKey().isEmpty()) {
            dialog.add(new FramebufferLabel(context.getMessage(element.getLabelKey())));
        }
        /// OWN: handed to list `controls`, returned to the caller.
        FramebufferTextField *field = new FramebufferTextField("", 40);
        dialog.add(field);
        fields.put(element.getBinding(), field);
    } else if (kind.equals("tree")) {
        /// OWN: handed to list `controls`, returned to the caller.
        FramebufferList *list = new FramebufferList(36, 14, true);
        dialog.add(list);
        trees.put(element.getBinding(), list);
    } else if (kind.equals("button") || kind.equals("action")) {
        bool isCancel = element.getAction().equals("cancel") || element.getAction().equals("close");
        /// OWN: handed to list `buttons`, handed to `defaultButtonRef`, handed to
        /// `cancelButtonRef`.
        FramebufferButton *button = new FramebufferButton(context.getMessage(element.getLabelKey()),
                                                          element.getAction());
        dialog.addButton(button, buttons.isEmpty() && !isCancel, isCancel);
        buttons.put(element.getAction(), button);
    } else {
        complete = false;
    }
}

FramebufferTextField *
FramebufferDialogForm::field(const java::String &binding) const {
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    FramebufferTextField * const* iRef = fields.get(binding);
    return iRef == nullptr ? nullptr : (*iRef);
}

FramebufferList *
FramebufferDialogForm::tree(const java::String &binding) const {
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    FramebufferList * const* iRef = trees.get(binding);
    return iRef == nullptr ? nullptr : (*iRef);
}

FramebufferButton *
FramebufferDialogForm::button(const java::String &action) const {
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    FramebufferButton * const* iRef = buttons.get(action);
    return iRef == nullptr ? nullptr : (*iRef);
}

java::String
FramebufferDialogForm::actionOf(const FramebufferControl *controlRef) const {
    java::ArrayList<java::String > buttonsKeys(buttons.keySet());
    java::ArrayList<FramebufferButton* > buttonsValues = buttons.values();
    for (long i = 0; i < buttonsKeys.size(); i++) {
        if (buttonsValues.get(i) == controlRef) {
            return buttonsKeys.get(i);
        }
    }
    return java::String("");
}

void
FramebufferDialogForm::flatten(const java::String &binding, const DialogTreeNode &node, int depth) {
    /// BORROW: result of `FramebufferDialogForm::tree`; valid in this function; never deleted here.
    FramebufferList *listRef = tree(binding);
    java::ArrayList<const DialogTreeNode *> &bindingRows =
        rows.putIfAbsent(binding, java::ArrayList<const DialogTreeNode *>());
    for ( long childIndex = 0; childIndex < node.getChildren().size(); childIndex++ ) {
        const DialogTreeNode &child = node.getChildren().get(childIndex);
        bindingRows.add(&child);
        listRef->add(child.getLabel(), depth, (long)bindingRows.size() - 1);
        flatten(binding, child, depth + 1);
    }
}

void
FramebufferDialogForm::setTree(const java::String &binding, const DialogTreeNode &root) {
    /// BORROW: result of `FramebufferDialogForm::tree`; valid in this function; never deleted here.
    FramebufferList *listRef = tree(binding);
    if (!listRef) {
        return;
    }
    listRef->clear();
    rows.putIfAbsent(binding, java::ArrayList<const DialogTreeNode *>()).clear();
    flatten(binding, root, 0);
}

const DialogTreeNode *
FramebufferDialogForm::node(const java::String &binding, int row) const {
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    const java::ArrayList<const DialogTreeNode *>* iRef = rows.get(binding);
    if (iRef == nullptr || row < 0 || row >= (int)(*iRef).size()) {
        return nullptr;
    }
    return (*iRef).get(row);
}

int
FramebufferDialogForm::rowOf(const java::String &binding, const DialogTreeNode *targetRef) const {
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    const java::ArrayList<const DialogTreeNode *>* iRef = rows.get(binding);
    if (iRef == nullptr) {
        return -1;
    }
    for (int row = 0; row < (int)(*iRef).size(); row++) {
        if ((*iRef).get(row) == targetRef) {
            return row;
        }
    }
    return -1;
}

java::String
FramebufferDialogForm::run(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                           FramebufferDialogListener *listenerRef) {
    /// BORROW: result of `FramebufferDialog::run`; valid in this function; never deleted here.
    FramebufferButton *closerRef = dialog.run(surface, input, theme, listenerRef);
    return closerRef ? actionOf(closerRef) : java::String("");
}
