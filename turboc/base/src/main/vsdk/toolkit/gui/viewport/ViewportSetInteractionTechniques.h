#ifndef __VWPRT_ST_INTRCTN_TCHNQS__
#define __VWPRT_ST_INTRCTN_TCHNQS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

class Viewport;
class ViewportSet;
class ViewportSetInteractionListener;

/**
Interaction techniques over a `ViewportSet`: selection of the viewport under
the pointer, layout control and per-viewport display commands. It processes
only vitral events, so callers must convert events from the GUI technology
in use before calling it.

Mouse events must have coordinates in pixels of the `ViewportSet` area, with
origin at its upper left corner.

Mouse: pressing over a viewport selects it. If it was already selected,
pressing and releasing over its title requests the menu to change its
projection location, through the `ViewportSetInteractionListener`.

Keyboard commands:
  - `;` selects the next viewport, `,` selects the next layout style (the
    last one shows only the selected viewport) and Alt+`w` maximizes /
    restores the selected viewport.
  - Over the selected viewport: `g` toggles the grid, `t`, `l`, `f`, `b` and
    `p` select the Top, Left, Front, Bottom and Perspective cameras, `.` (and
    `9`) toggles the render mode between GPU (z-buffer) and CPU (raytracing)
    and `0` cycles the requested size.
*/
class ViewportSetInteractionTechniques {
private:
    /// BORROW: viewport set of the caller; must outlive this object; never deleted here.
    ViewportSet* viewportSetRef;
    /// BORROW: listener of the caller, may be null; must outlive this object or be replaced before;
    /// never deleted here.
    ViewportSetInteractionListener* listenerRef;
    BOOLEAN titlePressArmed;

    BOOLEAN processSelectedViewportCommand(const KeyEvent& event);
    BOOLEAN selectViewportUnderPointer(const MouseEvent& event);
    /// BORROW: `viewportRef`: valid during the call; never deleted here.
    BOOLEAN isOverTitle(const MouseEvent& event, const Viewport* viewportRef) const;

public:
    /// BORROW: `viewportSetRef`: kept in attribute `viewportSetRef` (see its owner); never deleted
    /// here.
    explicit ViewportSetInteractionTechniques(ViewportSet* viewportSetRef);
    virtual ~ViewportSetInteractionTechniques() {}

    /**
    @param listenerRef who receives the requests derived from interaction, or
    null for none
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner); never deleted here.
    void setListener(ViewportSetInteractionListener* listenerRef);
    /// BORROW (return): attribute `viewportSetRef`; never deleted by the caller.
    ViewportSet* getViewportSet() const;

    /**
    Processes one of the standard commands of the viewport set (see
    `ViewportSetCommands`), i.e. from its popup menus, over the selected
    viewport.
    @param command the id of the command, starting with `IDV_`
    @return true if the command was a viewport set one and was processed
    */
    BOOLEAN processCommand(const String& command);

    /**
    Processes one of the standard commands of the viewport set (projection
    location or render mode) over the given viewport.
    @return true if the command was a viewport set one and was processed
    */
    /// BORROW: `viewportRef`: valid during the call; never deleted here.
    BOOLEAN processCommand(const String& command, Viewport* viewportRef);

    /**
    @return true if the event was a viewport set command and was processed
    */
    BOOLEAN processKeyPressedEvent(const KeyEvent& event);

    /**
    @return the active viewport under the pointer, or null if none
    */
    /// BORROW (return): result of `ViewportSet::findViewportAt`; never deleted by the caller.
    Viewport* findViewportAt(const MouseEvent& event) const;

    /**
    @param event pointer position, in the `ViewportSet` area
    @return true if the pointer is over the title (HUD) of a viewport, that
    is, over an area where clicking has an effect
    */
    BOOLEAN isPointerOverTitle(const MouseEvent& event) const;

    /**
    Selects the viewport under the pointer. If it was already the selected
    one and the press is over its title, the following click over the title
    will request the projection location menu.
    @return true if there is a viewport under the pointer
    */
    BOOLEAN processMousePressedEvent(const MouseEvent& event);

    /**
    Selects the viewport under the pointer. If the press was over the title
    of the already selected viewport and the button is released over it too,
    the projection location menu is requested. (It is done on the release,
    and not on the click event, because GUI technologies do not generate
    clicks if the pointer moves slightly between the press and the release.)
    @return true if there is a viewport under the pointer
    */
    BOOLEAN processMouseReleasedEvent(const MouseEvent& event);
    BOOLEAN processMouseClickedEvent(const MouseEvent& event);
    BOOLEAN processMouseDraggedEvent(const MouseEvent& event);

    /**
    Creates a copy of a mouse event, with its coordinates translated from the
    `ViewportSet` area to the given viewport (both with origin at the upper
    left corner).
    @return the translated event
    */
    /// BORROW: `viewportRef`: valid during the call; never deleted here.
    MouseEvent toViewportEvent(const MouseEvent& event,
                               const Viewport* viewportRef) const;
};

#endif
