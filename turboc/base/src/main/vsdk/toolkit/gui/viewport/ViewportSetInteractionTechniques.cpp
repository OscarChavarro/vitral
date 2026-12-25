#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionListener.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h"

ViewportSetInteractionTechniques::ViewportSetInteractionTechniques(
    ViewportSet* viewportSetRef)
    : viewportSetRef(viewportSetRef), listenerRef(NULL), titlePressArmed(FALSE)
{
}

void ViewportSetInteractionTechniques::setListener(
    ViewportSetInteractionListener* listenerRef)
{
    this->listenerRef = listenerRef;
}

ViewportSet* ViewportSetInteractionTechniques::getViewportSet() const
{
    return viewportSetRef;
}

BOOLEAN ViewportSetInteractionTechniques::processCommand(
    const String& command)
{
    return processCommand(command, viewportSetRef->getSelectedViewport());
}

BOOLEAN ViewportSetInteractionTechniques::processCommand(
    const String& command, Viewport* viewportRef)
{
    if ( viewportRef == NULL ) {
        return FALSE;
    }
    if ( viewportRef->selectProjectionLocation(command) ) return TRUE;
    int mode = Viewport::renderModeForCommand(command);
    if ( mode == 0 || !viewportSetRef->isRenderModeAvailable(mode) ) return FALSE;
    viewportRef->setRenderMode(mode);
    return TRUE;
}

BOOLEAN ViewportSetInteractionTechniques::processKeyPressedEvent(
    const KeyEvent& event)
{
    switch ( event.getUnicodeId() ) {
      case ';':
        viewportSetRef->selectNextViewport();
        return TRUE;
      case ',':
        viewportSetRef->selectNextLayoutStyle();
        return TRUE;
      case 'w':
        if ( (event.getModifierMask() & KeyEvent::MASK_ALT) != 0 ) {
            viewportSetRef->toggleFullViewport();
            return TRUE;
        }
        return FALSE;
      default:
        return processSelectedViewportCommand(event);
    }
}

BOOLEAN ViewportSetInteractionTechniques::processSelectedViewportCommand(
    const KeyEvent& event)
{
    /// BORROW: result of `ViewportSet::getSelectedViewport`; valid in this function; never deleted
    /// here.
    Viewport* viewportRef = viewportSetRef->getSelectedViewport();

    if ( viewportRef == NULL ) {
        return FALSE;
    }

    if ( event.getKeycode() == KeyEvent::KEY_9 ) {
        viewportRef->toggleRenderMode();
        return TRUE;
    }
    if ( event.getKeycode() == KeyEvent::KEY_NUM0 ) {
        viewportRef->cycleRequestedSize();
        return TRUE;
    }

    switch ( event.getUnicodeId() ) {
      case '.':
        viewportRef->toggleRenderMode();
        return TRUE;
      case 'g':
        viewportRef->toggleGrid();
        return TRUE;
      case 't':
        viewportRef->setActiveCamera(viewportRef->getTopCamera());
        return TRUE;
      case 'l':
        viewportRef->setActiveCamera(viewportRef->getLeftCamera());
        return TRUE;
      case 'f':
        viewportRef->setActiveCamera(viewportRef->getFrontCamera());
        return TRUE;
      case 'b':
        viewportRef->setActiveCamera(viewportRef->getBottomCamera());
        return TRUE;
      case 'p':
        viewportRef->setActiveCamera(viewportRef->getPerspectiveCamera());
        return TRUE;
      case '0':
        viewportRef->cycleRequestedSize();
        return TRUE;
      default:
        return FALSE;
    }
}

Viewport* ViewportSetInteractionTechniques::findViewportAt(
    const MouseEvent& event) const
{
    return viewportSetRef->findViewportAt(event.getX(), event.getY());
}

BOOLEAN ViewportSetInteractionTechniques::isPointerOverTitle(
    const MouseEvent& event) const
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    return viewportRef != NULL && isOverTitle(event, viewportRef);
}

BOOLEAN ViewportSetInteractionTechniques::processMousePressedEvent(
    const MouseEvent& event)
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    // Must be evaluated before the selection changes
    titlePressArmed = viewportRef != NULL &&
        event.getButton() == MouseEvent::BUTTON1 &&
        viewportSetRef->isSelected(viewportRef) &&
        isOverTitle(event, viewportRef);

    return selectViewportUnderPointer(event);
}

BOOLEAN ViewportSetInteractionTechniques::processMouseReleasedEvent(
    const MouseEvent& event)
{
    BOOLEAN titleClick = titlePressArmed;
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    titlePressArmed = FALSE;
    BOOLEAN selected = selectViewportUnderPointer(event);

    if ( titleClick && viewportRef != NULL && listenerRef != NULL &&
         viewportSetRef->isSelected(viewportRef) && isOverTitle(event, viewportRef) ) {
        // Just below the title, aligned with it
        int x = viewportRef->getPixelStartX() + viewportRef->getTitleAreaStartX();
        int viewportTop = viewportSetRef->getSizeYInPixels() -
            (viewportRef->getPixelStartY() + viewportRef->getPixelSizeY());
        int y = viewportTop + viewportRef->getTitleAreaStartY() +
            viewportRef->getTitleAreaSizeY();
        listenerRef->projectionLocationMenuRequested(viewportRef, x, y);
    }
    return selected;
}

BOOLEAN ViewportSetInteractionTechniques::processMouseClickedEvent(
    const MouseEvent& event)
{
    titlePressArmed = FALSE;
    return selectViewportUnderPointer(event);
}

BOOLEAN ViewportSetInteractionTechniques::processMouseDraggedEvent(
    const MouseEvent& event)
{
    return selectViewportUnderPointer(event);
}

BOOLEAN ViewportSetInteractionTechniques::selectViewportUnderPointer(
    const MouseEvent& event)
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    if ( viewportRef == NULL ) {
        return FALSE;
    }
    return viewportSetRef->selectViewport(viewportRef);
}

BOOLEAN ViewportSetInteractionTechniques::isOverTitle(
    const MouseEvent& event, const Viewport* viewportRef) const
{
    return viewportRef->isOverTitle(
        viewportSetRef->toViewportX(viewportRef, event.getX()),
        viewportSetRef->toViewportY(viewportRef, event.getY()));
}

MouseEvent ViewportSetInteractionTechniques::toViewportEvent(
    const MouseEvent& event, const Viewport* viewportRef) const
{
    MouseEvent translated;

    translated.setX(viewportSetRef->toViewportX(viewportRef, event.getX()));
    translated.setY(viewportSetRef->toViewportY(viewportRef, event.getY()));
    translated.setButton(event.getButton());
    translated.setModifiers(event.getModifiers());
    translated.setClicks(event.getClicks());
    return translated;
}
