#ifndef __WIDGET_DIALOG__
#define __WIDGET_DIALOG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"
#include "vsdk/toolkit/gui/widget/WidgetElement.h"

/**
This class plays a role of internal node on an n-ary tree in the composite
design pattern. Children are owned by the `Widget` context.
*/
class WidgetDialog : public WidgetElement {
private:
    String id;
    String name;
    int orientation;
    /// ARENA: nodes of the element tree of the `Widget` that holds this dialog; deleted in
    /// `Widget::~Widget`.
    ArrayList<WidgetElement*> widgetElementList;
    /// In the importing from file process, a dialog could be "incomplete",
    /// due to having a variable reference to a variable that is not loaded
    /// yet.  In such situation, a two pass processing is performed:
    /// On first pass does not create neither associate any variable, but store
    /// its incomplete references (names) on this ArrayList. On second pass
    /// the factory traverse this list in order to add current variables
    /// from context. Check WidgetPersistence.importAquynzaWidgetDialog method.
    ArrayList<String> pendingVariableNames;
    ArrayList<String> pendingCommandNames;
    ArrayList<String> pendingDialogNames;
    ArrayList<String> pendingDialogRefNames;
    BOOLEAN collapsable;
    String titleKey;
    BOOLEAN modal;
    ArrayList<WidgetDialogElement> elements;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    enum {
        ORIENTATION_HORIZONTAL = 0x01,
        ORIENTATION_VERTICAL = 0x02
    };

    WidgetDialog();
    virtual ~WidgetDialog() {}

    /**
    @return key of the message of the title of the dialog
    */
    const String& getTitleKey() const;
    void setTitleKey(const String& titleKey);
    BOOLEAN isModal() const;
    void setModal(BOOLEAN modal);

    /**
    @return the ordered, toolkit-independent content of the dialog
    */
    const ArrayList<WidgetDialogElement>& getElements() const;
    void addElement(const WidgetDialogElement& element);

    /**
    @return the first element (in depth) with the given action, or null
    */
    /// BORROW (return): element stored in this dialog, or null; valid while the dialog is not
    /// changed; never deleted by the caller.
    const WidgetDialogElement* getElementByAction(
        const String& action) const;

    BOOLEAN isCollapsable() const;
    void setCollapsable(BOOLEAN collapsable);
    ArrayList<String>& getPendingCommandNames();
    void setPendingCommandNames(
        const ArrayList<String>& pendingCommandNames);
    ArrayList<WidgetElement*>& getWidgetElementList();
    void setWidgetElementList(
        const ArrayList<WidgetElement*>& widgetElementList);
    const String& getId() const;
    void setId(const String& id);
    const String& getName() const;
    void setName(const String& name);
    double getOrientation() const;
    void setOrientation(int orientation);
    ArrayList<String>& getPendingVariableNames();
    void setPendingVariableNames(
        const ArrayList<String>& pendingVariableNames);
    ArrayList<String>& getPendingDialogNames();
    void setPendingDialogNames(
        const ArrayList<String>& pendingDialogNames);
    ArrayList<WidgetElement*>& getChildren();
    void setChildren(const ArrayList<WidgetElement*>& widgetElementList);
    ArrayList<String>& getPendingDialogRefNames();
    void setPendingDialogRefNames(
        const ArrayList<String>& pendingDialogRefNames);

    /**
    Given a variableName, this method asks the context for a WidgetVariable
    pointer in order to reference the given variable. If that variable
    doesn't exist, an error is reported.
    */
    void associateVariable(const String& variableName);

    virtual String toString() const;
};

#endif
