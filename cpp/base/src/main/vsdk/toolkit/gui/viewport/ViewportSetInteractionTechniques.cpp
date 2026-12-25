#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionListener.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h"

ViewportSetInteractionTechniques::ViewportSetInteractionTechniques(
    ViewportSet* viewportSetRef)
    : viewportSetRef(viewportSetRef), listenerRef(nullptr), titlePressArmed(false)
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

bool ViewportSetInteractionTechniques::processCommand(
    const java::String& command)
{
    return processCommand(command, viewportSetRef->getSelectedViewport());
}

bool ViewportSetInteractionTechniques::processCommand(
    const java::String& command, Viewport* viewportRef)
{
    if ( viewportRef == nullptr ) {
        return false;
    }
    if ( viewportRef->selectProjectionLocation(command) ) return true;
    int mode = Viewport::renderModeForCommand(command);
    if ( mode == 0 || !viewportSetRef->isRenderModeAvailable(mode) ) return false;
    viewportRef->setRenderMode(mode);
    return true;
}

bool ViewportSetInteractionTechniques::processKeyPressedEvent(
    const KeyEvent& event)
{
    switch ( event.getUnicodeId() ) {
      case ';':
        viewportSetRef->selectNextViewport();
        return true;
      case ',':
        viewportSetRef->selectNextLayoutStyle();
        return true;
      case 'w':
        if ( (event.getModifierMask() & KeyEvent::MASK_ALT) != 0 ) {
            viewportSetRef->toggleFullViewport();
            return true;
        }
        return false;
      default:
        return processSelectedViewportCommand(event);
    }
}

bool ViewportSetInteractionTechniques::processSelectedViewportCommand(
    const KeyEvent& event)
{
    /// BORROW: result of `ViewportSet::getSelectedViewport`; valid in this function; never deleted
    /// here.
    Viewport* viewportRef = viewportSetRef->getSelectedViewport();

    if ( viewportRef == nullptr ) {
        return false;
    }

    if ( event.getKeycode() == KeyEvent::KEY_9 ) {
        viewportSetRef->cycleRenderMode(viewportRef);
        return true;
    }
    if ( event.getKeycode() == KeyEvent::KEY_NUM0 ) {
        viewportRef->cycleRequestedSize();
        return true;
    }

    switch ( event.getUnicodeId() ) {
      case '.':
        viewportSetRef->cycleRenderMode(viewportRef);
        return true;
      case 'g':
        viewportRef->toggleGrid();
        return true;
      case 't':
        viewportRef->setActiveCamera(viewportRef->getTopCamera());
        return true;
      case 'l':
        viewportRef->setActiveCamera(viewportRef->getLeftCamera());
        return true;
      case 'f':
        viewportRef->setActiveCamera(viewportRef->getFrontCamera());
        return true;
      case 'b':
        viewportRef->setActiveCamera(viewportRef->getBottomCamera());
        return true;
      case 'p':
        viewportRef->setActiveCamera(viewportRef->getPerspectiveCamera());
        return true;
      case '0':
        viewportRef->cycleRequestedSize();
        return true;
      default:
        return false;
    }
}

Viewport* ViewportSetInteractionTechniques::findViewportAt(
    const MouseEvent& event) const
{
    return viewportSetRef->findViewportAt(event.getX(), event.getY());
}

bool ViewportSetInteractionTechniques::isPointerOverTitle(
    const MouseEvent& event) const
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    return viewportRef != nullptr && isOverTitle(event, viewportRef);
}

bool ViewportSetInteractionTechniques::processMousePressedEvent(
    const MouseEvent& event)
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    // Must be evaluated before the selection changes
    titlePressArmed = viewportRef != nullptr &&
        event.getButton() == MouseEvent::BUTTON1 &&
        viewportSetRef->isSelected(viewportRef) &&
        isOverTitle(event, viewportRef);

    return selectViewportUnderPointer(event);
}

bool ViewportSetInteractionTechniques::processMouseReleasedEvent(
    const MouseEvent& event)
{
    bool titleClick = titlePressArmed;
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    titlePressArmed = false;
    bool selected = selectViewportUnderPointer(event);

    if ( titleClick && viewportRef != nullptr && listenerRef != nullptr &&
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

bool ViewportSetInteractionTechniques::processMouseClickedEvent(
    const MouseEvent& event)
{
    titlePressArmed = false;
    return selectViewportUnderPointer(event);
}

bool ViewportSetInteractionTechniques::processMouseDraggedEvent(
    const MouseEvent& event)
{
    return selectViewportUnderPointer(event);
}

bool ViewportSetInteractionTechniques::selectViewportUnderPointer(
    const MouseEvent& event)
{
    /// BORROW: result of `ViewportSetInteractionTechniques::findViewportAt`; valid in this
    /// function; never deleted here.
    Viewport* viewportRef = findViewportAt(event);

    if ( viewportRef == nullptr ) {
        return false;
    }
    return viewportSetRef->selectViewport(viewportRef);
}

bool ViewportSetInteractionTechniques::isOverTitle(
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
