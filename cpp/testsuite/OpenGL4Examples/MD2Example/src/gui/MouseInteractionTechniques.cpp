#include "gui/MouseInteractionTechniques.h"

MouseInteractionTechniques::MouseInteractionTechniques(DebuggerModel* model)
    : model(model)
{
}

bool MouseInteractionTechniques::processMouseEnteredEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseExitedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMousePressedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseReleasedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseClickedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseMovedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseDraggedEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}

bool MouseInteractionTechniques::processMouseWheelEvent(const MouseEvent& /*mouseEvent*/)
{
    return false;
}
