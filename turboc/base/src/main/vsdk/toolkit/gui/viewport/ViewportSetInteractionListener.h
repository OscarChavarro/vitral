#ifndef __VWPRT_ST_INTRCTN_LSTNR__
#define __VWPRT_ST_INTRCTN_LSTNR__

class Viewport;

/**
Receives the requests that `ViewportSetInteractionTechniques` derives from
user interaction, so the GUI technology in use can present them (i.e. a popup
menu).
*/
class ViewportSetInteractionListener {
public:
    virtual ~ViewportSetInteractionListener() {}

    /**
    The user clicked the title of the selected viewport: the menu to change its
    projection location should be presented.
    @param viewportRef the viewport whose title was clicked
    @param x horizontal position where the menu should appear, in pixels of
    the viewport set area (origin at its upper left corner)
    @param y vertical position where the menu should appear, in the same
    coordinates: just below the title
    */
    /// BORROW: `viewportRef`: kept in attribute `menuViewport` (see its owner); never deleted here.
    virtual void projectionLocationMenuRequested(Viewport* viewportRef,
                                                 int x, int y) = 0;
};

#endif
