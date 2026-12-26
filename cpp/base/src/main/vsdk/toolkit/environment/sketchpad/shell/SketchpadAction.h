#ifndef __SKETCHPAD_ACTION__
#define __SKETCHPAD_ACTION__

#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"

/**
What a key or a place of the panel does. The first ones are the push buttons
(`SketchpadButton`), with the same numbers.
*/
class SketchpadAction {
  public:
    enum Value {
        FIRST_ACTION = SketchpadButton::COUNT,
        TOGGLE_SOLVE = FIRST_ACTION,
        TOGGLE_CONSTRAINTS,
        TOGGLE_CONSTRUCTION,
        TOGGLE_FRAMES,
        NEXT_TYPE,
        PREVIOUS_TYPE,
        NEXT_PICTURE,
        PREVIOUS_PICTURE,
        NEW_PICTURE,
        NEW_PICTURE_3D,
        NEXT_MASTER,
        DEFINE_1,
        DEFINE_2,
        DEFINE_3,
        DEFINE_4,
        ENTER_TEXT,
        ENTER_NUMBER,
        NEXT_MODE,
        SHOW_ALL,
        ZOOM_IN,
        ZOOM_OUT,
        TURN_LEFT,
        TURN_RIGHT,
        GROW,
        SHRINK,
        UNDO,
        REDO,
        SAVE,
        LOAD,
        PLOT,
        DELETE_CONSTRAINTS,
        DELETE_POINTS,
        DELETE_PICTURE,
        DEMO_START,
        DEMO_PAUSE,
        DEMO_NEXT,
        DEMO_PREVIOUS,
        DEMO_FASTER,
        DEMO_SLOWER,
        CANCEL,
        REDRAW,
        QUIT,
        // Pictures in space
        NEXT_LAYOUT,
        NEXT_PRESENTATION,
        ORBIT_LEFT,
        ORBIT_RIGHT,
        ORBIT_UP,
        ORBIT_DOWN,
        CONVERGE_MORE,
        CONVERGE_LESS,
        NEXT_CANDIDATE,
        TOGGLE_ALONG_RAY,
        NEW_BOX,
        NEW_FACE,
        NEW_SOLID,
        CHECK_SOLIDS,
        // Knobs of the panel: they have no key
        KNOB_X,
        KNOB_Y,
        KNOB_SCALE,
        KNOB_TURN,
        COUNT
    };

    static const char *getLabel(int action);
    /** @return 0 for the actions without a key */
    static char getKey(int action);
    /** @return the action of a key, or -1 */
    static int findKey(char key);
    /** @return true if it needs a place: with the mouse it waits for a click there */
    static bool isPointing(int action);
};

#endif
