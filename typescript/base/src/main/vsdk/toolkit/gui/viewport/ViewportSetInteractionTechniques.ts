import { KeyEvent } from "../KeyEvent.js";
import { MouseEvent } from "../MouseEvent.js";
import { Viewport } from "./Viewport.js";
import type { ViewportSet } from "./ViewportSet.js";
import type { ViewportSetInteractionListener } from "./ViewportSetInteractionListener.js";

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
export class ViewportSetInteractionTechniques {
    /// BORROW: viewport set of the caller; must outlive this object
    private readonly viewportSetRef: ViewportSet;
    /// BORROW: listener of the caller, may be null; must outlive this object or be replaced before
    private listenerRef: ViewportSetInteractionListener | null;
    private titlePressArmed: boolean;

    /// BORROW: `viewportSetRef`: kept in attribute `viewportSetRef`
    public constructor(viewportSetRef: ViewportSet) {
        this.viewportSetRef = viewportSetRef;
        this.listenerRef = null;
        this.titlePressArmed = false;
    }

    /**
    @param listenerRef who receives the requests derived from interaction, or
    null for none
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef`
    public setListener(listenerRef: ViewportSetInteractionListener | null): void {
        this.listenerRef = listenerRef;
    }

    /// BORROW (return): attribute `viewportSetRef`
    public getViewportSet(): ViewportSet {
        return this.viewportSetRef;
    }

    /**
    Processes one of the standard commands of the viewport set (see
    `ViewportSetCommands`), i.e. from its popup menus. Java's overload without
    a viewport works over the selected one; the one with a viewport, over the
    given one.
    @param command the id of the command, starting with `IDV_`
    @param viewportRef viewport to work over; the selected one when not given
    @return true if the command was a viewport set one and was processed
    */
    /// BORROW: `viewportRef`: valid during the call
    public processCommand(command: string, viewportRef?: Viewport | null): boolean {
        /// BORROW: result of `ViewportSet.getSelectedViewport`, parameter `viewportRef`; valid in this function
        const targetRef: Viewport | null =
            viewportRef === undefined ? this.viewportSetRef.getSelectedViewport() : viewportRef;

        if (targetRef === null) {
            return false;
        }
        const renderMode: number = Viewport.renderModeForCommand(command);
        if (renderMode !== 0 && !this.viewportSetRef.isRenderModeAvailable(renderMode)) {
            return false;
        }
        return targetRef.selectProjectionLocation(command) || targetRef.selectRenderMode(command);
    }

    /**
    @return true if the event was a viewport set command and was processed
    */
    public processKeyPressedEvent(event: KeyEvent | null): boolean {
        if (event === null) {
            return false;
        }

        switch (event.getUnicodeId()) {
            case KeyEvent.charCode(";"):
                this.viewportSetRef.selectNextViewport();
                return true;
            case KeyEvent.charCode(","):
                this.viewportSetRef.selectNextLayoutStyle();
                return true;
            case KeyEvent.charCode("w"):
                if ((event.getModifierMask() & KeyEvent.MASK_ALT) !== 0) {
                    this.viewportSetRef.toggleFullViewport();
                    return true;
                }
                return false;
            default:
                return this.processSelectedViewportCommand(event);
        }
    }

    private processSelectedViewportCommand(event: KeyEvent): boolean {
        /// BORROW: result of `ViewportSet.getSelectedViewport`; valid in this function
        const viewportRef: Viewport | null = this.viewportSetRef.getSelectedViewport();

        if (viewportRef === null) {
            return false;
        }

        if (event.getKeycode() === KeyEvent.KEY_9) {
            this.viewportSetRef.cycleRenderMode(viewportRef);
            return true;
        }
        if (event.getKeycode() === KeyEvent.KEY_NUM0) {
            viewportRef.cycleRequestedSize();
            return true;
        }

        switch (event.getUnicodeId()) {
            case KeyEvent.charCode("."):
                this.viewportSetRef.cycleRenderMode(viewportRef);
                return true;
            case KeyEvent.charCode("g"):
                viewportRef.toggleGrid();
                return true;
            case KeyEvent.charCode("t"):
                viewportRef.setActiveCamera(viewportRef.getTopCamera());
                return true;
            case KeyEvent.charCode("l"):
                viewportRef.setActiveCamera(viewportRef.getLeftCamera());
                return true;
            case KeyEvent.charCode("f"):
                viewportRef.setActiveCamera(viewportRef.getFrontCamera());
                return true;
            case KeyEvent.charCode("b"):
                viewportRef.setActiveCamera(viewportRef.getBottomCamera());
                return true;
            case KeyEvent.charCode("p"):
                viewportRef.setActiveCamera(viewportRef.getPerspectiveCamera());
                return true;
            case KeyEvent.charCode("0"):
                viewportRef.cycleRequestedSize();
                return true;
            default:
                return false;
        }
    }

    /**
    @return the active viewport under the pointer, or null if none
    */
    /// BORROW (return): result of `ViewportSet.findViewportAt`
    public findViewportAt(event: MouseEvent): Viewport | null {
        return this.viewportSetRef.findViewportAt(event.getX(), event.getY());
    }

    /**
    @param event pointer position, in the `ViewportSet` area
    @return true if the pointer is over the title (HUD) of a viewport, that
    is, over an area where clicking has an effect
    */
    public isPointerOverTitle(event: MouseEvent): boolean {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this function
        const viewportRef: Viewport | null = this.findViewportAt(event);

        return viewportRef !== null && this.isOverTitle(event, viewportRef);
    }

    /**
    Selects the viewport under the pointer. If it was already the selected
    one and the press is over its title, the following click over the title
    will request the projection location menu.
    @return true if there is a viewport under the pointer
    */
    public processMousePressedEvent(event: MouseEvent): boolean {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this function
        const viewportRef: Viewport | null = this.findViewportAt(event);

        // Must be evaluated before the selection changes
        this.titlePressArmed =
            viewportRef !== null &&
            event.getButton() === MouseEvent.BUTTON1 &&
            this.viewportSetRef.isSelected(viewportRef) &&
            this.isOverTitle(event, viewportRef);

        return this.selectViewportUnderPointer(event);
    }

    /**
    Selects the viewport under the pointer. If the press was over the title
    of the already selected viewport and the button is released over it too,
    the projection location menu is requested. (It is done on the release, and
    not on the click event, because GUI technologies do not generate clicks if
    the pointer moves slightly between the press and the release.)
    @return true if there is a viewport under the pointer
    */
    public processMouseReleasedEvent(event: MouseEvent): boolean {
        const titleClick: boolean = this.titlePressArmed;
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this function
        const viewportRef: Viewport | null = this.findViewportAt(event);

        this.titlePressArmed = false;
        const selected: boolean = this.selectViewportUnderPointer(event);

        if (
            titleClick &&
            viewportRef !== null &&
            this.listenerRef !== null &&
            this.viewportSetRef.isSelected(viewportRef) &&
            this.isOverTitle(event, viewportRef)
        ) {
            // Just below the title, aligned with it
            const x: number = viewportRef.getPixelStartX() + viewportRef.getTitleAreaStartX();
            const viewportTop: number =
                this.viewportSetRef.getSizeYInPixels() - (viewportRef.getPixelStartY() + viewportRef.getPixelSizeY());
            const y: number = viewportTop + viewportRef.getTitleAreaStartY() + viewportRef.getTitleAreaSizeY();
            this.listenerRef.projectionLocationMenuRequested(viewportRef, x, y);
        }
        return selected;
    }

    public processMouseClickedEvent(event: MouseEvent): boolean {
        this.titlePressArmed = false;
        return this.selectViewportUnderPointer(event);
    }

    public processMouseDraggedEvent(event: MouseEvent): boolean {
        return this.selectViewportUnderPointer(event);
    }

    private selectViewportUnderPointer(event: MouseEvent): boolean {
        /// BORROW: result of `ViewportSetInteractionTechniques.findViewportAt`; valid in this function
        const viewportRef: Viewport | null = this.findViewportAt(event);

        if (viewportRef === null) {
            return false;
        }
        return this.viewportSetRef.selectViewport(viewportRef);
    }

    /// BORROW: `viewportRef`: valid during the call
    private isOverTitle(event: MouseEvent, viewportRef: Viewport): boolean {
        return viewportRef.isOverTitle(
            this.viewportSetRef.toViewportX(viewportRef, event.getX()),
            this.viewportSetRef.toViewportY(viewportRef, event.getY()),
        );
    }

    /**
    Creates a copy of a mouse event, with its coordinates translated from the
    `ViewportSet` area to the given viewport (both with origin at the upper
    left corner).
    @return the translated event
    */
    /// BORROW: `viewportRef`: valid during the call
    public toViewportEvent(event: MouseEvent, viewportRef: Viewport): MouseEvent {
        const translated = new MouseEvent();

        translated.setX(this.viewportSetRef.toViewportX(viewportRef, event.getX()));
        translated.setY(this.viewportSetRef.toViewportY(viewportRef, event.getY()));
        translated.setButton(event.getButton());
        translated.setModifiers(event.getModifiers());
        translated.setClicks(event.getClicks());
        return translated;
    }
}
