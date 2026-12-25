package vsdk.toolkit.gui.viewport;

import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

/**
Interaction techniques over a `ViewportSet`: selection of the viewport under
the pointer, layout control and per-viewport display commands. It processes
only vitral events, so callers must convert events from the GUI technology
in use (i.e. with `AwtSystem`) before calling it.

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
    `9`) cycles the render modes available in the technology presenting the
    set (GPU z-buffer, CPU raytracing, CPU hidden lines) and `0` cycles the
    requested size.
*/
public class ViewportSetInteractionTechniques
{
    /// BORROW: viewport set of the caller; must outlive this object.
    private final ViewportSet viewportSetRef;
    /// BORROW: listener of the caller, may be null; must outlive this object or be replaced before.
    private ViewportSetInteractionListener listenerRef;
    private boolean titlePressArmed;

    /// BORROW: `viewportSetRef`: kept in attribute `viewportSetRef` (see its owner).
    public ViewportSetInteractionTechniques(ViewportSet viewportSetRef)
    {
        this.viewportSetRef = viewportSetRef;
        this.listenerRef = null;
        this.titlePressArmed = false;
    }

    /**
    @param listenerRef who receives the requests derived from interaction, or
    null for none
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner).
    public void setListener(ViewportSetInteractionListener listenerRef)
    {
        this.listenerRef = listenerRef;
    }

    /// BORROW (return): attribute `viewportSetRef`.
    public ViewportSet getViewportSet()
    {
        return viewportSetRef;
    }

    /**
    Processes one of the standard commands of the viewport set (see
    `ViewportSetCommands`), i.e. from its popup menus, over the selected
    viewport.
    @param command the id of the command, starting with `IDV_`
    @return true if the command was a viewport set one and was processed
    */
    public boolean processCommand(String command)
    {
        return processCommand(command, viewportSetRef.getSelectedViewport());
    }

    /**
    Processes one of the standard commands of the viewport set (projection
    location or render mode) over the given viewport.
    @param command the id of the command, starting with `IDV_`
    @param viewportRef
    @return true if the command was a viewport set one and was processed
    */
    /// BORROW: `viewportRef`: valid during the call.
    public boolean processCommand(String command, Viewport viewportRef)
    {
        if ( viewportRef == null ) {
            return false;
        }
        int renderMode = Viewport.renderModeForCommand(command);
        if ( renderMode != 0 && !viewportSetRef.isRenderModeAvailable(renderMode) ) {
            return false;
        }
        return viewportRef.selectProjectionLocation(command) ||
            viewportRef.selectRenderMode(command);
    }

    /**
    @param event
    @return true if the event was a viewport set command and was processed
    */
    public boolean processKeyPressedEvent(KeyEvent event)
    {
        if ( event == null ) {
            return false;
        }

        switch ( event.getUnicodeId() ) {
          case ';':
            viewportSetRef.selectNextViewport();
            return true;
          case ',':
            viewportSetRef.selectNextLayoutStyle();
            return true;
          case 'w':
            if ( (event.getModifierMask() & KeyEvent.MASK_ALT) != 0 ) {
                viewportSetRef.toggleFullViewport();
                return true;
            }
            return false;
          default:
            return processSelectedViewportCommand(event);
        }
    }

    private boolean processSelectedViewportCommand(KeyEvent event)
    {
        /// BORROW: result of `ViewportSet.getSelectedViewport`; valid in this method.
        Viewport viewportRef = viewportSetRef.getSelectedViewport();

        if ( viewportRef == null ) {
            return false;
        }

        if ( event.getKeycode() == KeyEvent.KEY_9 ) {
            viewportSetRef.cycleRenderMode(viewportRef);
            return true;
        }
        if ( event.getKeycode() == KeyEvent.KEY_NUM0 ) {
            viewportRef.cycleRequestedSize();
            return true;
        }

        switch ( event.getUnicodeId() ) {
          case '.':
            viewportSetRef.cycleRenderMode(viewportRef);
            return true;
          case 'g':
            viewportRef.toggleGrid();
            return true;
          case 't':
            viewportRef.setActiveCamera(viewportRef.getTopCamera());
            return true;
          case 'l':
            viewportRef.setActiveCamera(viewportRef.getLeftCamera());
            return true;
          case 'f':
            viewportRef.setActiveCamera(viewportRef.getFrontCamera());
            return true;
          case 'b':
            viewportRef.setActiveCamera(viewportRef.getBottomCamera());
            return true;
          case 'p':
            viewportRef.setActiveCamera(viewportRef.getPerspectiveCamera());
            return true;
          case '0':
            viewportRef.cycleRequestedSize();
            return true;
          default:
            return false;
        }
    }

    /**
    @param event
    @return the active viewport under the pointer, or null if none
    */
    /// BORROW (return): result of `ViewportSet.findViewportAt`.
    public Viewport findViewportAt(MouseEvent event)
    {
        return viewportSetRef.findViewportAt(event.getX(), event.getY());
    }

    /**
    @param event pointer position, in the `ViewportSet` area
    @return true if the pointer is over the title (HUD) of a viewport, that
    is, over an area where clicking has an effect
    */
    public boolean isPointerOverTitle(MouseEvent event)
    {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this
        /// method.
        Viewport viewportRef = findViewportAt(event);

        return viewportRef != null && isOverTitle(event, viewportRef);
    }

    /**
    Selects the viewport under the pointer. If it was already the selected
    one and the press is over its title, the following click over the title
    will request the projection location menu.
    @param event
    @return true if there is a viewport under the pointer
    */
    public boolean processMousePressedEvent(MouseEvent event)
    {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this
        /// method.
        Viewport viewportRef = findViewportAt(event);

        // Must be evaluated before the selection changes
        titlePressArmed = viewportRef != null &&
            event.getButton() == MouseEvent.BUTTON1 &&
            viewportSetRef.isSelected(viewportRef) &&
            isOverTitle(event, viewportRef);

        return selectViewportUnderPointer(event);
    }

    /**
    Selects the viewport under the pointer. If the press was over the title
    of the already selected viewport and the button is released over it too,
    the projection location menu is requested. (It is done on the release, and
    not on the click event, because GUI technologies do not generate clicks if
    the pointer moves slightly between the press and the release.)
    @param event
    @return true if there is a viewport under the pointer
    */
    public boolean processMouseReleasedEvent(MouseEvent event)
    {
        boolean titleClick = titlePressArmed;
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this
        /// method.
        Viewport viewportRef = findViewportAt(event);

        titlePressArmed = false;
        boolean selected = selectViewportUnderPointer(event);

        if ( titleClick && viewportRef != null && listenerRef != null &&
             viewportSetRef.isSelected(viewportRef) && isOverTitle(event, viewportRef) ) {
            // Just below the title, aligned with it
            int x = viewportRef.getPixelStartX() + viewportRef.getTitleAreaStartX();
            int viewportTop = viewportSetRef.getSizeYInPixels() -
                (viewportRef.getPixelStartY() + viewportRef.getPixelSizeY());
            int y = viewportTop + viewportRef.getTitleAreaStartY() +
                viewportRef.getTitleAreaSizeY();
            listenerRef.projectionLocationMenuRequested(viewportRef, x, y);
        }
        return selected;
    }

    public boolean processMouseClickedEvent(MouseEvent event)
    {
        titlePressArmed = false;
        return selectViewportUnderPointer(event);
    }

    public boolean processMouseDraggedEvent(MouseEvent event)
    {
        return selectViewportUnderPointer(event);
    }

    private boolean selectViewportUnderPointer(MouseEvent event)
    {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this
        /// method.
        Viewport viewportRef = findViewportAt(event);

        if ( viewportRef == null ) {
            return false;
        }
        return viewportSetRef.selectViewport(viewportRef);
    }

    /// BORROW: `viewportRef`: valid during the call.
    private boolean isOverTitle(MouseEvent event, Viewport viewportRef)
    {
        return viewportRef.isOverTitle(
            viewportSetRef.toViewportX(viewportRef, event.getX()),
            viewportSetRef.toViewportY(viewportRef, event.getY()));
    }

    /**
    Creates a copy of a mouse event, with its coordinates translated from the
    `ViewportSet` area to the given viewport (both with origin at the upper
    left corner).
    @param event
    @param viewportRef
    @return the translated event
    */
    /// BORROW: `viewportRef`: valid during the call.
    public MouseEvent toViewportEvent(MouseEvent event, Viewport viewportRef)
    {
        MouseEvent translated = new MouseEvent();

        translated.setX(viewportSetRef.toViewportX(viewportRef, event.getX()));
        translated.setY(viewportSetRef.toViewportY(viewportRef, event.getY()));
        translated.setButton(event.getButton());
        translated.setModifiers(event.getModifiers());
        translated.setClicks(event.getClicks());
        return translated;
    }
}
