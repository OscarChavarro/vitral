#ifndef __MD2_KEYBOARD_INTERACTION__
#define __MD2_KEYBOARD_INTERACTION__

#include "vsdk/toolkit/common/VSDK.h"

class DebuggerModel;
class KeyEvent;

/**
The keys of `Md2AssetViewer`: 1 and 2 change the animation, 3 and 4 the
object the XYZ keys move (the camera or a light), I prints the renderer
configuration, and x/X, y/Y, z/Z move the selected light along each axis.
*/
class KeyboardInteractionTechniques {
private:
    DebuggerModel *model;

    void cycleSelectedObject(int direction);
    void moveSelectedLight(const KeyEvent &keyEvent);

public:
    enum { DELTA_MOVEMENT = 10 };

    KeyboardInteractionTechniques(DebuggerModel *model);

    BOOLEAN processKeyPressedEvent(const KeyEvent &keyEvent);
    BOOLEAN processKeyReleasedEvent(const KeyEvent &keyEvent);

    /** @return TRUE for the keys that move the selected object */
    static BOOLEAN isMovementKey(const KeyEvent &keyEvent);
};

#endif
