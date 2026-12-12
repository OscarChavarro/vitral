#ifndef __GUI_VIEWER_LISTENER__
#define __GUI_VIEWER_LISTENER__

#include "vsdk/toolkit/common/VSDK.h"

/**
The requests a viewer sends to its host when the user acts inside the viewer:
the converse of `GuiViewerController`, whose commands go from the host to the
viewer. The host gives its listener to the viewer with
`GuiViewerController::setGuiViewerListener` and keeps its views (a tree of the
structure of the file, a view of its bytes) in step with what the user asked
for in the viewer; then it sends the viewer the commands of the new state, as
when the user acts in the views of the host.

C++ port note: Java's interface is an abstract class here.
*/
class GuiViewerListener {
public:
    virtual ~GuiViewerListener();

    /** The user asked the viewer to select nothing (with the escape key) */
    virtual void unselectAllElementsRequested() = 0;
};

inline GuiViewerListener::~GuiViewerListener()
{
}

#endif
