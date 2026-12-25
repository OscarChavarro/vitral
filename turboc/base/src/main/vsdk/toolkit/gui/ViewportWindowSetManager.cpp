#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/ViewportWindowSetManager.h"

static const double THIRD = 1.0 / 3.0;
static const double TWO_THIRDS = 2.0 / 3.0;

/**
Arrangements of two views: for each style, the start x, start y, size x and
size y of each view
*/
static const double LAYOUTS_2[2 * 2][4] = {
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, 1},
    {0, 0.5, 1, 0.5}, {0, 0, 1, 0.5}
};

/** Arrangements of three views, as `LAYOUTS_2` */
static const double LAYOUTS_3[6 * 3][4] = {
    {0, 0, 0.5, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0, 0.5, 1},
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5}, {0, 0.5, 1, 0.5},
    {0, 0, 1, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, THIRD, 1}, {THIRD, 0, THIRD, 1}, {TWO_THIRDS, 0, THIRD, 1},
    {0, 0, 1, THIRD}, {0, THIRD, 1, THIRD}, {0, TWO_THIRDS, 1, THIRD}
};

/** Arrangements of four views, as `LAYOUTS_2` */
static const double LAYOUTS_4[5 * 4][4] = {
    {0, 0, THIRD, THIRD}, {THIRD, 0, TWO_THIRDS, 1},
    {0, TWO_THIRDS, THIRD, THIRD}, {0, THIRD, THIRD, THIRD},
    {0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5},
    {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, THIRD},
    {0.5, THIRD, 0.5, THIRD}, {0.5, TWO_THIRDS, 0.5, THIRD},
    {0, 0, THIRD, 0.5}, {THIRD, 0, THIRD, 0.5},
    {TWO_THIRDS, 0, THIRD, 0.5}, {0, 0.5, 1, 0.5},
    {0, 0, 1, 0.5}, {0, 0.5, THIRD, 0.5},
    {THIRD, 0.5, THIRD, 0.5}, {TWO_THIRDS, 0.5, THIRD, 0.5}
};

static const double FULL[4] = {0, 0, 1, 1};

ViewportWindowSetManager::ViewportWindowSetManager() :
    selectedViewIndex(0), globalViewportXSize(0), globalViewportYSize(0),
    viewOrderStyle(0), fullViewport(FALSE)
{
}

ViewportWindowSetManager::~ViewportWindowSetManager()
{
    long i;
    for ( i = 0; i < views.size(); i++ ) {
        delete views.get(i);
    }
}

ArrayList<ViewportWindow*>& ViewportWindowSetManager::getViews()
{
    return views;
}

int ViewportWindowSetManager::getViewOrderStyle() const { return viewOrderStyle; }
void ViewportWindowSetManager::setViewOrderStyle(int o) { viewOrderStyle = o; }
BOOLEAN ViewportWindowSetManager::isFullViewportScreen() const { return fullViewport; }
void ViewportWindowSetManager::setFullViewportScreen(BOOLEAN val) { fullViewport = val; }
void ViewportWindowSetManager::toogleFullViewportScreen() { fullViewport = !fullViewport; }
int ViewportWindowSetManager::getSelectedViewIndex() const { return selectedViewIndex; }
void ViewportWindowSetManager::setSelectedViewIndex(int i) { selectedViewIndex = i; }
void ViewportWindowSetManager::setGlobalViewportXSize(int x) { globalViewportXSize = x; }
void ViewportWindowSetManager::setGlobalViewportYSize(int y) { globalViewportYSize = y; }
int ViewportWindowSetManager::getGlobalViewportXSize() const { return globalViewportXSize; }
int ViewportWindowSetManager::getGlobalViewportYSize() const { return globalViewportYSize; }

ViewportWindow* ViewportWindowSetManager::getSelectedViewFromPointerPosition(
    int x, int y, BOOLEAN changeSelection)
{
    /// BORROW: `viewRef`; valid in this function; never deleted here.
    ViewportWindow* theViewRef = NULL;
    double xpercent = ((double)x) / ((double)getGlobalViewportXSize());
    double ypercent = 1 - ((double)y) / ((double)getGlobalViewportYSize());
    long i;

    for ( i = 0; i < views.size(); i++ ) {
        /// BORROW: element of `views`; valid in this function; never deleted here.
        ViewportWindow* viewRef = views.get(i);
        BOOLEAN under = viewRef->isActive() && viewRef->inside(xpercent, ypercent);
        if ( under ) {
            theViewRef = viewRef;
        }
        if ( changeSelection ) {
            viewRef->setSelected(under);
            if ( under ) {
                setSelectedViewIndex((int)i);
            }
        }
    }
    return theViewRef;
}

void ViewportWindowSetManager::place(ViewportWindow* viewRef, const double rectangleRef[4])
{
    viewRef->setActive(TRUE);
    viewRef->setViewportStartXPercent(rectangleRef[0]);
    viewRef->setViewportStartYPercent(rectangleRef[1]);
    viewRef->setViewportSizeXPercent(rectangleRef[2]);
    viewRef->setViewportSizeYPercent(rectangleRef[3]);
}

void ViewportWindowSetManager::placeAll(ArrayList<ViewportWindow*>& views,
    const double (*layoutsRef)[4], int count, int styles, int style)
{
    // Java's Math.floorMod
    int chosen = ((style % styles) + styles) % styles;
    int i;
    for ( i = 0; i < count; i++ ) {
        place(views.get(i), layoutsRef[chosen * count + i]);
    }
}

int ViewportWindowSetManager::keepOneSelected(ArrayList<ViewportWindow*>& views)
{
    int selected = -1;
    long i;
    for ( i = 0; i < views.size(); i++ ) {
        /// BORROW: element of `views`; valid in this function; never deleted here.
        ViewportWindow* viewRef = views.get(i);
        if ( selected < 0 && viewRef->getSelected() ) {
            selected = (int)i;
        }
        else {
            viewRef->setSelected(FALSE);
        }
    }
    if ( selected < 0 && !views.isEmpty() ) {
        views.get(0)->setSelected(TRUE);
        selected = 0;
    }
    return selected > 0 ? selected : 0;
}

int ViewportWindowSetManager::doLayout(ArrayList<ViewportWindow*>& views,
    int selectedForFullScreen, int style)
{
    long i;
    if ( selectedForFullScreen >= 0 && selectedForFullScreen < views.size() ) {
        for ( i = 0; i < views.size(); i++ ) {
            /// BORROW: element of `views`; valid in this function; never deleted here.
            ViewportWindow* viewRef = views.get(i);
            BOOLEAN full = i == selectedForFullScreen;
            viewRef->setActive(full);
            viewRef->setSelected(full);
            if ( full ) {
                place(viewRef, FULL);
            }
        }
        return selectedForFullScreen;
    }

    int selected = keepOneSelected(views);
    switch ( views.size() ) {
      case 0:
        Logger::reportMessage("ViewportWindowSetManager", Logger::WARNING,
            "ViewportWindowSetManager.updateLayout", "No views to order.");
        break;
      case 1:
        place(views.get(0), FULL);
        break;
      case 2:
        placeAll(views, LAYOUTS_2, 2, 2, style);
        break;
      case 3:
        placeAll(views, LAYOUTS_3, 3, 6, style);
        break;
      case 4:
        placeAll(views, LAYOUTS_4, 4, 5, style);
        break;
      default:
        Logger::reportMessage("ViewportWindowSetManager", Logger::WARNING,
            "ViewportWindowSetManager.updateLayout",
            String("No layout for ") + String::valueOf((int)views.size()) +
            " views, the first one covers the canvas.");
        place(views.get(0), FULL);
        break;
    }
    return selected;
}

void ViewportWindowSetManager::updateLayout()
{
    setSelectedViewIndex(doLayout(views,
        fullViewport ? selectedViewIndex : -1, viewOrderStyle));
}

int ViewportWindowSetManager::countActiveViews() const
{
    int n = 0;
    long i;
    for ( i = 0; i < views.size(); i++ ) {
        if ( views.get(i)->isActive() ) {
            n++;
        }
    }
    return n;
}

const Class ViewportWindowSetManager::CLASS = { "ViewportWindowSetManager", &PresentationElement::CLASS };

const Class *
ViewportWindowSetManager::getClass() const
{
    return &CLASS;
}
