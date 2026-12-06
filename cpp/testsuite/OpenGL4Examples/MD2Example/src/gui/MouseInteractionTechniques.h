#ifndef __MD2_EXAMPLE_MOUSE_INTERACTION_TECHNIQUES__
#define __MD2_EXAMPLE_MOUSE_INTERACTION_TECHNIQUES__

#include "vsdk/toolkit/gui/MouseEvent.h"

class DebuggerModel;

/**
The mouse of `Md2AssetViewer` before its orbiter: it handles no event.

C++ port of Java's `gui.MouseInteractionTechniques`.
*/
class MouseInteractionTechniques {
public:
    explicit MouseInteractionTechniques(DebuggerModel* model);

    bool processMouseEnteredEvent(const MouseEvent& mouseEvent);
    bool processMouseExitedEvent(const MouseEvent& mouseEvent);
    bool processMousePressedEvent(const MouseEvent& mouseEvent);
    bool processMouseReleasedEvent(const MouseEvent& mouseEvent);
    bool processMouseClickedEvent(const MouseEvent& mouseEvent);
    bool processMouseMovedEvent(const MouseEvent& mouseEvent);
    bool processMouseDraggedEvent(const MouseEvent& mouseEvent);
    bool processMouseWheelEvent(const MouseEvent& mouseEvent);

private:
    DebuggerModel* model;
};

#endif
