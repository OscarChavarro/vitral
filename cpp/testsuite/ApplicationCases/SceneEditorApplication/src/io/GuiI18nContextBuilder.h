#ifndef __GUI_I18N_CONTEXT_BUILDER__
#define __GUI_I18N_CONTEXT_BUILDER__

#include "java/lang/String.h"

class Widget;

/**
Builds the vitral I18N context (a `Widget`) from the JSON GUI definition
shared with the Java application, as its `AwtJogl4GuiController` does: the
definition is read by `GuiPersistence` (its commands with their icons,
menubar, popup menus, button groups and messages), and the dialogs come from
the dialog definitions shared by every language (`etc/gui/dialogs.json`
under the global data path, read by `DialogPersistence`).
WARNING: the X Toolkit also names a type `Widget`, so this header must not
be included in translation units using Xt.
*/
class GuiI18nContextBuilder {
public:
    /**
    @param json JSON GUI definition
    @param globalDataPath folder the paths of the icons are relative to
    @return a new context, owned by the caller
    @throws VSDKFatalException if the GUI or the dialog definitions can not
    be read
    */
    static Widget* build(const java::String& json,
                         const java::String& globalDataPath);

private:
    GuiI18nContextBuilder() {}
};

#endif
