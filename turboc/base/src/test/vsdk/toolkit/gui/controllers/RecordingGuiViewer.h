#ifndef __RECORDING_GUI_VIEWER__
#define __RECORDING_GUI_VIEWER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

/**
A viewer that writes down each command it receives, in order (the
`RecordingGuiViewer` of the Java tests). Only a header: each test program
that includes it also includes `java/util/ArrayList.txx`.
*/
class RecordingGuiViewer : public GuiViewerController {
private:
    ArrayList<String> calls;

public:
    RecordingGuiViewer(): calls() {}

    virtual void selectElement(const String &elementName, const String &type)
    {
        calls.add(String("select ") + elementName + " " + type);
    }

    virtual void unselectAllElements()
    {
        calls.add(String("unselect"));
    }

    const ArrayList<String> &getCalls() const
    {
        return calls;
    }
};

#endif
