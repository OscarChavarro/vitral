#ifndef __MD2_EXAMPLE_KEYBOARD_INTERACTION_TECHNIQUES__
#define __MD2_EXAMPLE_KEYBOARD_INTERACTION_TECHNIQUES__

#include "vsdk/toolkit/gui/KeyEvent.h"

class DebuggerModel;

/**
The keys of `Md2AssetViewer`: 1 and 2 select the previous and the next
animation, 3 and 4 the object the XYZ keys move (the camera or a light), I
prints the renderer configuration, and x, X, y, Y, z, Z move the selected
light.

C++ port of Java's `gui.KeyboardInteractionTechniques`.
*/
class KeyboardInteractionTechniques {
public:
    static const double DELTA_MOVEMENT;

    explicit KeyboardInteractionTechniques(DebuggerModel* model);

    bool processKeyPressedEvent(const KeyEvent& keyEvent);
    bool processKeyReleasedEvent(const KeyEvent& keyEvent);

    static bool isMovementKey(const KeyEvent& keyEvent);

private:
    DebuggerModel* model;

    void cycleSelectedObject(int direction);
    void moveSelectedLight(const KeyEvent& keyEvent);
};

#endif
