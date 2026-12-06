//=   previous "ViewportOrganizer" class at SceneEditorApplication example).=

package vsdk.toolkit.gui;

// Basic Java classes
import java.util.ArrayList;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
Arranges a set of `ViewportWindow`s over a canvas, and tracks which of them
is selected.

The layout depends on the number of views (1 to 4) and on the view order
style, which chooses among the arrangements for that number: 2 for two
views, 6 for three and 5 for four (the style wraps around). In full
viewport mode only the selected view is active, covering the canvas.

Positions are fractions of the canvas, with y growing upwards; pointer
positions are pixels with y growing downwards.
*/
public class ViewportWindowSetManager extends PresentationElement
{
    /**
    Arrangements of two views: for each style, the start x, start y, size x
    and size y of each view
    */
    private static final double[][][] LAYOUTS_2 = {
        {{0, 0, 0.5, 1}, {0.5, 0, 0.5, 1}},
        {{0, 0.5, 1, 0.5}, {0, 0, 1, 0.5}}
    };

    private static final double THIRD = 1.0 / 3.0;
    private static final double TWO_THIRDS = 2.0 / 3.0;

    /** Arrangements of three views, as `LAYOUTS_2` */
    private static final double[][][] LAYOUTS_3 = {
        {{0, 0, 0.5, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0, 0.5, 1}},
        {{0, 0, 0.5, 1}, {0.5, 0, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5}},
        {{0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5}, {0, 0.5, 1, 0.5}},
        {{0, 0, 1, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5}},
        {{0, 0, THIRD, 1}, {THIRD, 0, THIRD, 1}, {TWO_THIRDS, 0, THIRD, 1}},
        {{0, 0, 1, THIRD}, {0, THIRD, 1, THIRD}, {0, TWO_THIRDS, 1, THIRD}}
    };

    /** Arrangements of four views, as `LAYOUTS_2` */
    private static final double[][][] LAYOUTS_4 = {
        {{0, 0, THIRD, THIRD}, {THIRD, 0, TWO_THIRDS, 1},
         {0, TWO_THIRDS, THIRD, THIRD}, {0, THIRD, THIRD, THIRD}},
        {{0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5},
         {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5}},
        {{0, 0, 0.5, 1}, {0.5, 0, 0.5, THIRD},
         {0.5, THIRD, 0.5, THIRD}, {0.5, TWO_THIRDS, 0.5, THIRD}},
        {{0, 0, THIRD, 0.5}, {THIRD, 0, THIRD, 0.5},
         {TWO_THIRDS, 0, THIRD, 0.5}, {0, 0.5, 1, 0.5}},
        {{0, 0, 1, 0.5}, {0, 0.5, THIRD, 0.5},
         {THIRD, 0.5, THIRD, 0.5}, {TWO_THIRDS, 0.5, THIRD, 0.5}}
    };

    private int selectedViewIndex;
    private int globalViewportXSize;
    private int globalViewportYSize;
    private int viewOrderStyle;
    private boolean fullViewport;
    private final ArrayList<ViewportWindow> views;

    public ViewportWindowSetManager()
    {
        globalViewportXSize = 0;
        globalViewportYSize = 0;
        fullViewport = false;
        viewOrderStyle = 0;
        selectedViewIndex = 0;
        views = new ArrayList<ViewportWindow>();
    }

    public ArrayList<ViewportWindow> getViews()
    {
        return views;
    }

    public int getViewOrderStyle()
    {
        return viewOrderStyle;
    }

    public void setViewOrderStyle(int o)
    {
        viewOrderStyle = o;
    }

    public boolean isFullViewportScreen()
    {
        return fullViewport;
    }

    public void setFullViewportScreen(boolean val)
    {
        fullViewport = val;
    }

    public void toogleFullViewportScreen()
    {
        fullViewport = !fullViewport;
    }

    public int getSelectedViewIndex()
    {
        return selectedViewIndex;
    }

    public void setSelectedViewIndex(int i)
    {
        selectedViewIndex = i;
    }

    public void setGlobalViewportXSize(int x)
    {
        globalViewportXSize = x;
    }

    public void setGlobalViewportYSize(int y)
    {
        globalViewportYSize = y;
    }

    public int getGlobalViewportXSize()
    {
        return globalViewportXSize;
    }

    public int getGlobalViewportYSize()
    {
        return globalViewportYSize;
    }

    /**
    Finds the active view under a pointer position.
    @param x horizontal pixel, from the left border of the canvas
    @param y vertical pixel, from the top border of the canvas
    @param changeSelection if true, the view found (the last one, when
    several overlap) becomes the selected one and the others are deselected
    @return the view under the position, or null if no active view is there
    */
    public ViewportWindow getSelectedViewFromPointerPosition(int x, int y, boolean changeSelection)
    {
        ViewportWindow theView = null;
        double xpercent = ((double)x) / ((double)getGlobalViewportXSize());
        double ypercent = 1 - ((double)y) / ((double)getGlobalViewportYSize());
        int i;

        for ( i = 0; i < views.size(); i++ ) {
            ViewportWindow view = views.get(i);
            boolean under = view.isActive() && view.inside(xpercent, ypercent);
            if ( under ) {
                theView = view;
            }
            if ( changeSelection ) {
                view.setSelected(under);
                if ( under ) {
                    setSelectedViewIndex(i);
                }
            }
        }
        return theView;
    }

    private static void place(ViewportWindow view, double[] rectangle)
    {
        view.setActive(true);
        view.setViewportStartXPercent(rectangle[0]);
        view.setViewportStartYPercent(rectangle[1]);
        view.setViewportSizeXPercent(rectangle[2]);
        view.setViewportSizeYPercent(rectangle[3]);
    }

    private static void placeAll(ArrayList<ViewportWindow> views,
        double[][][] layouts, int style)
    {
        double[][] layout = layouts[Math.floorMod(style, layouts.length)];
        int i;
        for ( i = 0; i < layout.length; i++ ) {
            place(views.get(i), layout[i]);
        }
    }

    /**
    Leaves selected only the first selected view, or the first view if none
    is.
    @return the index of the selected view
    */
    private static int keepOneSelected(ArrayList<ViewportWindow> views)
    {
        int selected = -1;
        int i;
        for ( i = 0; i < views.size(); i++ ) {
            ViewportWindow view = views.get(i);
            if ( selected < 0 && view.getSelected() ) {
                selected = i;
            }
            else {
                view.setSelected(false);
            }
        }
        if ( selected < 0 && !views.isEmpty() ) {
            views.get(0).setSelected(true);
            selected = 0;
        }
        return Math.max(selected, 0);
    }

    private static int doLayout(ArrayList<ViewportWindow> views,
        int selectedForFullScreen, int style)
    {
        int i;

        if ( selectedForFullScreen >= 0 &&
             selectedForFullScreen < views.size() ) {
            for ( i = 0; i < views.size(); i++ ) {
                ViewportWindow view = views.get(i);
                boolean full = i == selectedForFullScreen;
                view.setActive(full);
                view.setSelected(full);
                if ( full ) {
                    place(view, new double[] {0, 0, 1, 1});
                }
            }
            return selectedForFullScreen;
        }

        int selected = keepOneSelected(views);
        switch ( views.size() ) {
          case 0:
            Logger.reportMessage(null, VSDK.WARNING,
                "ViewportWindowSetManager.updateLayout", "No views to order.");
            break;
          case 1:
            place(views.get(0), new double[] {0, 0, 1, 1});
            break;
          case 2:
            placeAll(views, LAYOUTS_2, style);
            break;
          case 3:
            placeAll(views, LAYOUTS_3, style);
            break;
          case 4:
            placeAll(views, LAYOUTS_4, style);
            break;
          default:
            Logger.reportMessage(null, VSDK.WARNING,
                "ViewportWindowSetManager.updateLayout",
                "No layout for " + views.size() +
                " views, the first one covers the canvas.");
            place(views.get(0), new double[] {0, 0, 1, 1});
            break;
        }
        return selected;
    }

    /**
    Arranges the views for their number and the view order style, or only
    the selected one in full viewport mode, and updates the selected view
    index.
    */
    public void updateLayout()
    {
        setSelectedViewIndex(doLayout(views,
            fullViewport ? selectedViewIndex : -1, viewOrderStyle));
    }

    /**
    @return the number of active views
    */
    public int countActiveViews()
    {
        int n = 0;
        for ( ViewportWindow view : views ) {
            if ( view.isActive() ) {
                n++;
            }
        }
        return n;
    }
}
