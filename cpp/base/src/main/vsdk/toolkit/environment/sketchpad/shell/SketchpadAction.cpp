#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadAction.h"

static const int EXTRA_ACTIONS = SketchpadAction::COUNT - SketchpadAction::FIRST_ACTION;
static const char *const LABELS[EXTRA_ACTIONS] = {
    "SOLVE", "CONSTRAINTS", "CONSTRUCTION", "FRAMES", "TYPE", "TYPE BACK", "PICTURE", "PICTURE BACK",
    "NEW PICTURE", "NEW 3D", "MASTER", "DEFINE 1", "DEFINE 2", "DEFINE 3", "DEFINE 4", "SET TEXT", "SET NUMBER",
    "MODE", "SHOW ALL", "ZOOM IN", "ZOOM OUT", "TURN LEFT", "TURN RIGHT", "GROW", "SHRINK", "UNDO", "REDO",
    "SAVE", "LOAD", "PLOT", "DEL CONSTRAINTS", "DEL POINTS", "DEL PICTURE", "DEMO", "PAUSE", "NEXT SCENE",
    "PREV SCENE", "FASTER", "SLOWER", "CANCEL", "REDRAW", "QUIT", "VIEWS", "LINES", "ORBIT LEFT",
    "ORBIT RIGHT", "ORBIT UP", "ORBIT DOWN", "CONVERGE +", "CONVERGE -", "OTHER THING", "ALONG RAY", "BOX", "FACE",
    "SOLID", "CHECK SOLIDS", "X", "Y", "SCALE", "TURN"};
static const char KEYS[EXTRA_ACTIONS] = {
    'S', 'K', 'G', 'F', ']', '[', 'p', 'P', 'N', 'O', 'M', '5', '6', '7', '8', '\'', '#',
    'H', 'a', '+', '-', ',', '.', '>', '<', 'z', 'Z', 'W', 'R', 'V', 'X', 'L', 'Y', 'D', ' ', '}', '{',
    ')', '(', 8, 'r', 27, 'l', 'y', 'A', 'E', 'U', 'B', '*', '/', 'q', '=', 'J', 'C', 'I', '?', 0, 0, 0, 0};

const char *
SketchpadAction::getLabel(int action)
{
    return action < FIRST_ACTION ? SketchpadButton::getLabel(action) : LABELS[action - FIRST_ACTION];
}

char
SketchpadAction::getKey(int action)
{
    return action < FIRST_ACTION ? SketchpadButton::getKey(action) : KEYS[action - FIRST_ACTION];
}

int
SketchpadAction::findKey(char key)
{
    for ( int i = 0; i < COUNT && key != 0; i++ ) {
        if ( getKey(i) == key ) {
            return i;
        }
    }
    return -1;
}

bool
SketchpadAction::isPointing(int action)
{
    return action >= 0 && action < FIRST_ACTION && SketchpadButton::isPointing(action);
}
