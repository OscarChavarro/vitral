#ifndef __XAW_UI_FACTORY__
#define __XAW_UI_FACTORY__

#include "vsdk/toolkit/common/VSDK.h"
#include "gui/xt/XtUiFactory.h"
#include "vsdk/toolkit/gui/XawWidgetSet.h"

/**
The Athena (Xaw) GUI of the editor: the `XawWidgetSet`, the black and white
look of the `XResources` file and the `XawFileDialog`.
*/
class XawUiFactory : public XtUiFactory {
private:
    XawWidgetSet widgetSet;

public:
    virtual XtWidgetSet* getWidgetSet();

    /**
    @return the file named by the `SCENE_EDITOR_XRESOURCES` environment
    variable, or "XResources" (in the working directory)
    */
    virtual const char* getResourceFile();

    virtual BOOLEAN showFileDialog(XtApplicationHost* host,
                                const String& title,
                                const String& folder,
                                const ArrayList<FileSuffixFilter>& filters,
                                String& outPath);
    virtual BOOLEAN chooseFileInOpenDialog(const String& path);
};

#endif
