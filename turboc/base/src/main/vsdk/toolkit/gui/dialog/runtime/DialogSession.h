#ifndef __DIALOG_SESSION__
#define __DIALOG_SESSION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/TreeMap.h"

#include "java/lang/String.h"

class WidgetDialog;

/**
Per-opening values and lifetime for a dialog definition: the drafts of its
bound values and the request of its running action, so the answer of an
action that ended after the dialog closed (or after a newer request) is
ignored.
*/
class DialogSession {
private:
    /// BORROW: dialog definition of the caller, owned by its `Widget`; must outlive this session;
    /// never deleted here.
    const WidgetDialog* definitionRef;
    TreeMap<String, String> drafts;
    BOOLEAN open;
    BOOLEAN busy;
    long generation;

public:
    /**
    @param definitionRef the dialog (referenced, it must not be null)
    */
    /// BORROW: `definitionRef`: kept in attribute `definitionRef` (see its owner); never deleted
    /// here.
    explicit DialogSession(const WidgetDialog* definitionRef);

    /// BORROW (return): attribute `definitionRef`; never deleted by the caller.
    const WidgetDialog* getDefinition() const;
    void setDraft(const String& binding, const String& value);

    /**
    @return the draft of the binding, or an empty string
    */
    String getDraft(const String& binding) const;
    BOOLEAN isOpen() const;
    BOOLEAN isBusy() const;

    /**
    @return identifier of the action started, or -1 if the session is
    closed or already running one
    */
    long beginAction();

    /**
    @return true if the request is the running action of the open session
    (then the session is not busy anymore)
    */
    BOOLEAN completeAction(long request);
    void close();
};

#endif
