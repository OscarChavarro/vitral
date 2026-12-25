#ifndef __VIEWPORT_WINDOW_SET_MGR__
#define __VIEWPORT_WINDOW_SET_MGR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/gui/ViewportWindow.h"

/**
Arranges a set of `ViewportWindow`s over a canvas, and tracks which of them
is selected.

The layout depends on the number of views (1 to 4) and on the view order
style, which chooses among the arrangements for that number: 2 for two
views, 6 for three and 5 for four (the style wraps around). In full
viewport mode only the selected view is active, covering the canvas.

Positions are fractions of the canvas, with y growing upwards; pointer
positions are pixels with y growing downwards.

Turbo C++ port note: the manager owns the views added to `getViews()`, and
deletes them when it is destroyed.
*/
class ViewportWindowSetManager : public PresentationElement {
private:
    int selectedViewIndex;
    int globalViewportXSize;
    int globalViewportYSize;
    int viewOrderStyle;
    BOOLEAN fullViewport;
    /// OWN: elements deleted in `ViewportWindowSetManager::~ViewportWindowSetManager`.
    ArrayList<ViewportWindow*> views;

    ViewportWindowSetManager(const ViewportWindowSetManager& other);
    ViewportWindowSetManager& operator=(const ViewportWindowSetManager& other);

    /// BORROW: `viewRef`, `rectangleRef`: valid during the call; never deleted here.
    static void place(ViewportWindow* viewRef, const double rectangleRef[4]);
    /// BORROW: `layoutsRef`: valid during the call; never deleted here.
    static void placeAll(ArrayList<ViewportWindow*>& views,
        const double (*layoutsRef)[4], int count, int styles, int style);
    static int keepOneSelected(ArrayList<ViewportWindow*>& views);
    static int doLayout(ArrayList<ViewportWindow*>& views,
        int selectedForFullScreen, int style);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    ViewportWindowSetManager();
    virtual ~ViewportWindowSetManager();

    ArrayList<ViewportWindow*>& getViews();
    int getViewOrderStyle() const;
    void setViewOrderStyle(int o);
    BOOLEAN isFullViewportScreen() const;
    void setFullViewportScreen(BOOLEAN val);
    void toogleFullViewportScreen();
    int getSelectedViewIndex() const;
    void setSelectedViewIndex(int i);
    void setGlobalViewportXSize(int x);
    void setGlobalViewportYSize(int y);
    int getGlobalViewportXSize() const;
    int getGlobalViewportYSize() const;

    /**
    Finds the active view under a pointer position.
    @param x horizontal pixel, from the left border of the canvas
    @param y vertical pixel, from the top border of the canvas
    @param changeSelection if TRUE, the view found (the last one, when
    several overlap) becomes the selected one and the others are deselected
    @return the view under the position, or null if no active view is there
    */
    /// BORROW (return): view of `views` under the pointer, or null; owned by this manager; never
    /// deleted by the caller.
    ViewportWindow* getSelectedViewFromPointerPosition(int x, int y,
        BOOLEAN changeSelection);

    /**
    Arranges the views for their number and the view order style, or only
    the selected one in full viewport mode, and updates the selected view
    index.
    */
    void updateLayout();

    /**
    @return the number of active views
    */
    int countActiveViews() const;
};

#endif
