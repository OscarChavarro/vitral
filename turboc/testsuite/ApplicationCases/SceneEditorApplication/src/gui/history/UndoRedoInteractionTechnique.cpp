#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "model/history/EditHistory.h"
#include "model/history/UndoQueue.h"
#include "model/history/UndoableOperation.h"
#include "gui/history/UndoRedoInteractionTechnique.h"

/// Control characters of Ctrl+Z and Ctrl+Y, as GUI technologies report them
static const char CONTROL_Z = 0x1A;
static const char CONTROL_Y = 0x19;

UndoRedoInteractionTechnique::UndoRedoInteractionTechnique(
    EditHistory* history)
    : history(history)
{
}

BOOLEAN UndoRedoInteractionTechnique::recognize(
    const KeyEvent& event, UndoRedoCommand::Value* outCommand)
{
    BOOLEAN shift;
    BOOLEAN z;
    BOOLEAN y;

    if ( (event.getModifierMask() & KeyEvent::MASK_CTRL) == 0 ||
         (event.getModifierMask() & KeyEvent::MASK_ALT) != 0 ) {
        return FALSE;
    }
    shift = (event.getModifierMask() & KeyEvent::MASK_SHIFT) != 0;
    z = event.getKeycode() == KeyEvent::KEY_z || event.getKeycode() == KeyEvent::KEY_Z;
    y = event.getKeycode() == KeyEvent::KEY_y || event.getKeycode() == KeyEvent::KEY_Y;
    if ( event.getKeycode() == KeyEvent::KEY_NONE ) {
        // Technologies that do not give the key of Ctrl chords
        z = event.getUnicodeId() == CONTROL_Z;
        y = event.getUnicodeId() == CONTROL_Y;
    }
    if ( z ) {
        *outCommand = shift ? UndoRedoCommand::UNDO_VIEWPORT :
                              UndoRedoCommand::UNDO_SCENE;
        return TRUE;
    }
    if ( y ) {
        *outCommand = shift ? UndoRedoCommand::REDO_VIEWPORT :
                              UndoRedoCommand::REDO_SCENE;
        return TRUE;
    }
    return FALSE;
}

BOOLEAN UndoRedoInteractionTechnique::processKeyPressedEvent(
    const KeyEvent& event, Viewport* viewport, Result* outResult)
{
    UndoRedoCommand::Value command;

    if ( !recognize(event, &command) ) {
        return FALSE;
    }
    *outResult = execute(command, viewport);
    return TRUE;
}

UndoRedoInteractionTechnique::Result UndoRedoInteractionTechnique::execute(
    UndoRedoCommand::Value command, Viewport* viewport)
{
    UndoableOperation* operation;
    UndoQueue* queue;
    String target;
    BOOLEAN undo = UndoRedoCommand::isUndoCommand(command);

    if ( UndoRedoCommand::isViewportCommand(command) ) {
        if ( viewport == NULL ) {
            return Result(command, NULL,
                String("There is no selected viewport to ") +
                (undo ? "undo" : "redo"));
        }
        target = String("view of ") + viewport->getTitle();
        queue = history->getViewportHistory()->getQueue(viewport);
        operation = undo ?
            history->getViewportHistory()->undo(viewport) :
            history->getViewportHistory()->redo(viewport);
    }
    else {
        target = "scene";
        queue = history->getSceneHistory()->getQueue();
        operation = undo ?
            history->getSceneHistory()->undo() :
            history->getSceneHistory()->redo();
    }
    return Result(command, operation,
                  describe(command, operation, queue, target));
}

String UndoRedoInteractionTechnique::describe(
    UndoRedoCommand::Value command, const UndoableOperation* operation,
    const UndoQueue* queue, const String& target)
{
    BOOLEAN undo = UndoRedoCommand::isUndoCommand(command);
    String verb = undo ? "undo" : "redo";

    if ( operation == NULL ) {
        return String("Nothing to ") + verb + " in the " + target;
    }
    return String(undo ? "Undo" : "Redo") + " in the " + target +
        ": " + operation->getName() + " (" +
        String::valueOf(queue->getUndoCount()) + " to undo, " +
        String::valueOf(queue->getRedoCount()) + " to redo)";
}
