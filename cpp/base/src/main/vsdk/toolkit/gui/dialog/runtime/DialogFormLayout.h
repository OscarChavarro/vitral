#ifndef __DIALOG_FORM_LAYOUT__
#define __DIALOG_FORM_LAYOUT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

class WidgetDialog;
class WidgetDialogElement;

/**
Form logic shared by the dialog hosts: the text inputs and buttons of a
form dialog (rows and columns only group them), and the file filters of a
file dialog.

C++ counterpart of Java's `vsdk.toolkit.gui.dialog.runtime.DialogFormLayout`.
C++ port notes: the elements are returned as pointers into the definition
(Java returns the same objects), and Java's `IllegalArgumentException` is
`java::IllegalArgumentException`, as in the C++ dialog hosts.
*/
class DialogFormLayout {
public:
    /// BORROW: string constant; never deleted.
    static const char* const KIND_TEXT_INPUT;
    /// BORROW: string constant; never deleted.
    static const char* const KIND_BUTTON;
    /// BORROW: string constant; never deleted.
    static const char* const KIND_ROW;
    /// BORROW: string constant; never deleted.
    static const char* const KIND_COLUMN;
    /// BORROW: string constant; never deleted.
    static const char* const KIND_FILE_CHOOSER;
    /// BORROW: string constant; never deleted.
    static const char* const KIND_FILE_FILTER;

    /**
    @param definitionRef a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws java::IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    /// BORROW: `definitionRef`: valid during the call; never deleted here.
    static java::ArrayList<const WidgetDialogElement*> flattenFormElements(
        const WidgetDialog* definitionRef);

    /**
    @param definitionRef a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    /// BORROW: `definitionRef`: valid during the call; never deleted here.
    static java::ArrayList<DialogFileFilter> collectFileFilters(
        const WidgetDialog* definitionRef);

private:
    DialogFormLayout();

    /// BORROW: `elementRef`: element of the dialog definition, added to `leaves`; valid while the
    /// definition lives.
    static void addFormElement(
        const WidgetDialogElement* elementRef,
        java::ArrayList<const WidgetDialogElement*>& leaves);
};

#endif
