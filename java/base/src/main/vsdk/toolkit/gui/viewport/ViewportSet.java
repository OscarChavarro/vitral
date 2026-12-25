package vsdk.toolkit.gui.viewport;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetCommand;
import vsdk.toolkit.gui.widget.WidgetMenu;
import vsdk.toolkit.gui.widget.WidgetMenuElement;
import vsdk.toolkit.gui.widget.WidgetMenuItem;

/**
A `ViewportSet` models one rectangular drawing area of the application (for
example one canvas / one display / one screen) that is partitioned in one or
more `Viewport`s. The set knows which viewport is selected (the one receiving
interaction), how the viewports are arranged (layout style, or one viewport
maximized) and the size in pixels of the whole area.

An application can have several `ViewportSet`s, conceptually one for each
display available to the user (see `ApplicationModel`).

This class is a plain model object: it depends only on JDK and vitral-base
classes, and knows nothing about the GUI or rendering technology used to
present it.

The layout arrangements are the ones defined for 2, 3 and 4 viewports, plus a
last one for each of them where only the selected viewport is visible (see
`getLayoutStyleCount`); the percent-based area of each viewport has its origin
at the lower left corner of the set area. If the set has more viewports than the supported layouts, only
the first one is shown, maximized.

The technology presenting the set decides which render modes its viewports
can use (i.e. a 2D canvas without a 3D API has no GPU z-buffer): they are
given with `setAvailableRenderModes`, and the viewports of the set are kept
in one of them.
*/
public class ViewportSet
{
    private static final double T1 = 1.0 / 3.0;
    private static final double T2 = 2.0 / 3.0;
    private static final double H = 0.5;

    // Each layout has one {startX, startY, sizeX, sizeY} row per viewport
    private static final double[][][] LAYOUTS_2 = {
        {{0, 0, H, 1}, {H, 0, H, 1}},
        {{0, H, 1, H}, {0, 0, 1, H}}
    };

    private static final double[][][] LAYOUTS_3 = {
        {{0, 0, H, H}, {0, H, H, H}, {H, 0, H, 1}},
        {{0, 0, H, 1}, {H, 0, H, H}, {H, H, H, H}},
        {{0, 0, H, H}, {H, 0, H, H}, {0, H, 1, H}},
        {{0, 0, 1, H}, {0, H, H, H}, {H, H, H, H}},
        {{0, 0, T1, 1}, {T1, 0, T1, 1}, {T2, 0, T1, 1}},
        {{0, 0, 1, T1}, {0, T1, 1, T1}, {0, T2, 1, T1}}
    };

    private static final double[][][] LAYOUTS_4 = {
        {{0, 0, T1, T1}, {T1, 0, T2, 1}, {0, T2, T1, T1}, {0, T1, T1, T1}},
        {{0, 0, H, H}, {H, 0, H, H}, {0, H, H, H}, {H, H, H, H}},
        {{0, 0, H, 1}, {H, 0, H, T1}, {H, T1, H, T1}, {H, T2, H, T1}},
        {{0, 0, T1, H}, {T1, 0, T1, H}, {T2, 0, T1, H}, {0, H, 1, H}},
        {{0, 0, 1, H}, {0, H, T1, H}, {T1, H, T1, H}, {T2, H, T1, H}}
    };

    private String name;
    /// OWN: the elements belong to this object; released with it.
    private final List<Viewport> viewports;
    private int selectedViewportIndex;
    private int layoutStyle;
    private boolean fullViewport;
    private int sizeXInPixels;
    private int sizeYInPixels;
    private ColorRgb titleColor;
    private ColorRgb selectedTitleColor;
    /// BORROW: the scaler made by this set, or one of the caller that must outlive this set.
    private ViewportElementScaler elementScalerRef;
    /// BORROW: widget context of the application, may be null; must outlive this set or be replaced
    /// before.
    private Widget i18nContextRef;
    private int[] availableRenderModes;

    public ViewportSet()
    {
        name = "Viewport set";
        viewports = new ArrayList<Viewport>();
        selectedViewportIndex = 0;
        layoutStyle = 0;
        fullViewport = false;
        sizeXInPixels = 0;
        sizeYInPixels = 0;
        titleColor = new ColorRgb(1, 1, 1);
        selectedTitleColor = new ColorRgb(1, 1, 0);
        elementScalerRef = new ViewportElementScaler();
        i18nContextRef = null;
        availableRenderModes = new int[] {
            Viewport.RENDER_MODE_Z_BUFFER, Viewport.RENDER_MODE_RAYTRACING
        };
    }

    /**
    Creates a set with the standard four viewports arrangement: Left,
    Perspective, Top and Front, with the perspective one selected.
    @param name
    @return a new set, with its layout already updated
    */
    /// OWN (return): new object; the caller holds it.
    public static ViewportSet createStandardSet(String name)
    {
        /// OWN: returned to the caller.
        ViewportSet set = new ViewportSet();
        int numViews = 4;
        int i;

        set.setName(name);
        for ( i = 0; i < numViews; i++ ) {
            /// OWN: handed to list `viewports`.
            Viewport viewport = new Viewport();
            viewport.applyDefaultConfiguration(numViews, i);
            set.addViewport(viewport);
        }
        set.setSelectedViewportIndex(1);
        set.updateLayout();
        return set;
    }

    public String getName()
    {
        return name;
    }

    public void setName(String name)
    {
        this.name = name;
    }

    /**
    @return a read-only view of the viewports; use `addViewport` and
    `removeViewport` to change the list
    */
    public List<Viewport> getViewports()
    {
        return Collections.unmodifiableList(viewports);
    }

    public int getViewportCount()
    {
        return viewports.size();
    }

    /// BORROW (return): element of `viewports`.
    public Viewport getViewport(int index)
    {
        return viewports.get(index);
    }

    /**
    Adds a viewport at the end of the set and updates the layout.
    @param viewport
    */
    /// OWN: `viewport`: ownership passes to `viewports`; released with this set.
    public void addViewport(Viewport viewport)
    {
        if ( viewport == null ) {
            return;
        }
        viewports.add(viewport);
        coerceRenderMode(viewport);
        updateLayout();
    }

    /**
    @return the render modes (`Viewport.RENDER_MODE_*`) the viewports of this
    set can use, in the order they are cycled; the first one is the default
    */
    public int[] getAvailableRenderModes()
    {
        return availableRenderModes.clone();
    }

    /**
    Sets the render modes the viewports of this set can use, as given by the
    technology presenting the set. Viewports in a mode that is no longer
    available change to the first given mode.
    @param modes render modes (`Viewport.RENDER_MODE_*`), the default first;
    null or empty is ignored
    */
    public void setAvailableRenderModes(int... modes)
    {
        if ( modes == null || modes.length == 0 ) {
            return;
        }
        availableRenderModes = modes.clone();
        enforceAvailableRenderModes();
    }

    /**
    Changes to the default render mode the viewports whose mode is not
    available (i.e. restored from a view history recorded while the set was
    presented by other technology). Renderers call it before each frame.
    */
    public void enforceAvailableRenderModes()
    {
        /// BORROW: element of `viewports`; valid in this loop.
        for ( Viewport viewportRef : viewports ) {
            coerceRenderMode(viewportRef);
        }
    }

    /**
    @param renderMode one of the `Viewport.RENDER_MODE_*` constants
    @return true if the viewports of this set can use the given render mode
    */
    public boolean isRenderModeAvailable(int renderMode)
    {
        for ( int mode : availableRenderModes ) {
            if ( mode == renderMode ) {
                return true;
            }
        }
        return false;
    }

    /**
    Changes the render mode of a viewport to the next available one.
    @param viewportRef
    */
    /// BORROW: `viewportRef`: valid during the call.
    public void cycleRenderMode(Viewport viewportRef)
    {
        if ( viewportRef == null ) {
            return;
        }
        int next = availableRenderModes[0];
        for ( int i = 0; i < availableRenderModes.length; i++ ) {
            if ( availableRenderModes[i] == viewportRef.getRenderMode() ) {
                next = availableRenderModes[(i + 1) % availableRenderModes.length];
                break;
            }
        }
        viewportRef.setRenderMode(next);
    }

    /// BORROW: `viewportRef`: valid during the call.
    private void coerceRenderMode(Viewport viewportRef)
    {
        if ( !isRenderModeAvailable(viewportRef.getRenderMode()) ) {
            viewportRef.setRenderMode(availableRenderModes[0]);
        }
    }

    /**
    Removes the viewport at the given index (if any) and updates the layout.
    @param index
    @return the removed viewport, or null if the index is not valid
    */
    /// OWN (return): viewport taken out of `viewports`, or null; the caller holds it.
    public Viewport removeViewport(int index)
    {
        if ( index < 0 || index >= viewports.size() ) {
            return null;
        }
        /// BORROW: element of `viewports`; valid in this method.
        Viewport removedRef = viewports.remove(index);
        updateLayout();
        return removedRef;
    }

    public int getSelectedViewportIndex()
    {
        return selectedViewportIndex;
    }

    public void setSelectedViewportIndex(int selectedViewportIndex)
    {
        this.selectedViewportIndex = selectedViewportIndex;
    }

    /**
    @return the selected viewport, or null if the set is empty
    */
    /// BORROW (return): element of `viewports`.
    public Viewport getSelectedViewport()
    {
        if ( viewports.isEmpty() ) {
            return null;
        }
        clampSelection();
        return viewports.get(selectedViewportIndex);
    }

    /// BORROW: `viewportRef`: valid during the call.
    public boolean isSelected(Viewport viewportRef)
    {
        return viewportRef != null && viewportRef == getSelectedViewport();
    }

    /**
    Makes the given viewport the selected one, if it belongs to this set.
    @param viewportRef
    @return true if the selection was applied
    */
    /// BORROW: `viewportRef`: valid during the call.
    public boolean selectViewport(Viewport viewportRef)
    {
        int index = viewports.indexOf(viewportRef);
        if ( index < 0 ) {
            return false;
        }
        selectedViewportIndex = index;
        return true;
    }

    /**
    Selects the next viewport, cyclically, and updates the layout (which, if
    a viewport is maximized, shows the new selected one).
    */
    public void selectNextViewport()
    {
        if ( viewports.isEmpty() ) {
            return;
        }
        selectedViewportIndex = (selectedViewportIndex + 1) % viewports.size();
        updateLayout();
    }

    public int getLayoutStyle()
    {
        return layoutStyle;
    }

    public void setLayoutStyle(int layoutStyle)
    {
        this.layoutStyle = Math.max(0, layoutStyle);
    }

    /**
    @return the number of layout styles available for the current number of
    viewports: the defined arrangements plus the one showing only the selected
    viewport (a set with a single viewport has just one)
    */
    public int getLayoutStyleCount()
    {
        switch ( viewports.size() ) {
          case 2:
            return LAYOUTS_2.length + 1;
          case 3:
            return LAYOUTS_3.length + 1;
          case 4:
            return LAYOUTS_4.length + 1;
          default:
            return 1;
        }
    }

    /**
    Selects the next arrangement of the viewports and updates the layout.
    The last arrangement shows only the selected viewport.
    */
    public void selectNextLayoutStyle()
    {
        layoutStyle++;
        if ( layoutStyle < 0 ) {
            layoutStyle = 0;
        }
        updateLayout();
    }

    public boolean isFullViewport()
    {
        return fullViewport;
    }

    public void setFullViewport(boolean fullViewport)
    {
        this.fullViewport = fullViewport;
    }

    /**
    Maximizes the selected viewport, or restores the layout if it is already
    maximized, and updates the layout.
    */
    public void toggleFullViewport()
    {
        fullViewport = !fullViewport;
        updateLayout();
    }

    /**
    @return the color used to draw the name of the viewports that are not
    selected (white by default)
    */
    public ColorRgb getTitleColor()
    {
        return titleColor;
    }

    /**
    @param titleColor the color for the names of non selected viewports; a
    null value is ignored
    */
    public void setTitleColor(ColorRgb titleColor)
    {
        if ( titleColor != null ) {
            this.titleColor = titleColor;
        }
    }

    /**
    @return the color used to draw the name of the selected viewport (yellow
    by default)
    */
    public ColorRgb getSelectedTitleColor()
    {
        return selectedTitleColor;
    }

    /**
    @param selectedTitleColor the color for the name of the selected viewport;
    a null value is ignored
    */
    public void setSelectedTitleColor(ColorRgb selectedTitleColor)
    {
        if ( selectedTitleColor != null ) {
            this.selectedTitleColor = selectedTitleColor;
        }
    }

    /**
    @return the I18N context (the GUI definition, in the language currently
    selected by the user) used to present the texts of this set, or null if
    there is none
    */
    /// BORROW (return): attribute `i18nContextRef`.
    public Widget getI18nContext()
    {
        return i18nContextRef;
    }

    /**
    Sets the I18N context used to present the texts of this set. It must be
    updated whenever the user changes the language, so the set is presented
    with the messages of the new one. With a null context the default texts
    are used.
    @param i18nContextRef
    */
    /// BORROW: `i18nContextRef`: kept in attribute `i18nContextRef` (see its owner).
    public void setI18nContext(Widget i18nContextRef)
    {
        this.i18nContextRef = i18nContextRef;
    }

    /**
    @param viewportRef a viewport of this set
    @return the name to present for the viewport: the text of its projection
    location in the `VIEWPORT_SET_PROJECTION_LOCATION` popup of the I18N
    context (falling back to the text of the command, and to the default name
    of the camera if the context does not define them)
    */
    /// BORROW: `viewportRef`: valid during the call.
    public String getTitleFor(Viewport viewportRef)
    {
        String command = viewportRef.getProjectionLocationCommand();
        String name = findMenuItemName(ViewportSetCommands.POPUP_PROJECTION_LOCATION, command);

        if ( name == null && i18nContextRef != null ) {
            /// BORROW: result of `Widget.getCommandByName`; valid in this method.
            WidgetCommand widgetCommandRef = i18nContextRef.getCommandByName(command);
            if ( widgetCommandRef != null ) {
                name = widgetCommandRef.getName();
            }
        }
        if ( name == null || name.length() == 0 ) {
            return viewportRef.getTitle();
        }
        return name;
    }

    private String findMenuItemName(String popupName, String command)
    {
        if ( i18nContextRef == null ) {
            return null;
        }

        /// BORROW: result of `Widget.getPopup`; valid in this method.
        WidgetMenu popupRef = i18nContextRef.getPopup(popupName);
        if ( popupRef == null ) {
            return null;
        }

        /// ARENA: added to `children`; released with the widget that holds this menu.
        for ( WidgetMenuElement elementRef : popupRef.getChildren() ) {
            if ( elementRef instanceof WidgetMenuItem ) {
                /// BORROW: element of a list; valid in this method.
                WidgetMenuItem itemRef = (WidgetMenuItem)elementRef;
                if ( !itemRef.isSeparator() && command.equals(itemRef.getCommandName()) ) {
                    return itemRef.getName();
                }
            }
        }
        return null;
    }

    /**
    @return the scaler that gives the size of the texts of this set for the
    resolution of the screen where the set is presented
    */
    /// BORROW (return): attribute `elementScalerRef`.
    public ViewportElementScaler getElementScaler()
    {
        return elementScalerRef;
    }

    /**
    @param elementScalerRef the scaler for the elements of this set; a null value is
    ignored
    */
    /// BORROW: `elementScalerRef`: kept in attribute `elementScalerRef` (see its owner).
    public void setElementScaler(ViewportElementScaler elementScalerRef)
    {
        if ( elementScalerRef != null ) {
            this.elementScalerRef = elementScalerRef;
        }
    }

    /**
    @param viewportRef a viewport of this set
    @return the color to draw the name of the given viewport, depending on
    whether it is the selected one
    */
    /// BORROW: `viewportRef`: valid during the call.
    public ColorRgb getTitleColorFor(Viewport viewportRef)
    {
        if ( isSelected(viewportRef) ) {
            return selectedTitleColor;
        }
        return titleColor;
    }

    public int getSizeXInPixels()
    {
        return sizeXInPixels;
    }

    public void setSizeXInPixels(int sizeXInPixels)
    {
        this.sizeXInPixels = sizeXInPixels;
    }

    public int getSizeYInPixels()
    {
        return sizeYInPixels;
    }

    public void setSizeYInPixels(int sizeYInPixels)
    {
        this.sizeYInPixels = sizeYInPixels;
    }

    /**
    Sets the size in pixels of the area containing the viewports and updates
    the pixel area of each one.
    @param sizeXInPixels
    @param sizeYInPixels
    */
    public void resize(int sizeXInPixels, int sizeYInPixels)
    {
        this.sizeXInPixels = sizeXInPixels;
        this.sizeYInPixels = sizeYInPixels;
        updatePixelAreas();
    }

    /**
    Recalculates the pixel area of every viewport from the current size in
    pixels of the set.
    */
    public void updatePixelAreas()
    {
        /// BORROW: element of `viewports`; valid in this loop.
        for ( Viewport viewportRef : viewports ) {
            viewportRef.updatePixelArea(sizeXInPixels, sizeYInPixels);
        }
    }

    public int countActiveViewports()
    {
        int n = 0;

        /// BORROW: element of `viewports`; valid in this loop.
        for ( Viewport viewportRef : viewports ) {
            if ( viewportRef.isActive() ) {
                n++;
            }
        }
        return n;
    }

    /**
    Finds the active viewport under a point given in pixels of the set area,
    with origin at the upper left corner. If several viewports contain the
    point (points over shared borders), the last one in the list is returned.
    @param x
    @param y
    @return the viewport under the point, or null if none
    */
    /// BORROW (return): viewport of `viewports` under the point, or null.
    public Viewport findViewportAt(int x, int y)
    {
        if ( sizeXInPixels <= 0 || sizeYInPixels <= 0 ) {
            return null;
        }

        double xPercent = ((double)x) / ((double)sizeXInPixels);
        double yPercent = 1 - ((double)y) / ((double)sizeYInPixels);
        /// BORROW: `viewportRef`; valid in this method.
        Viewport foundRef = null;

        /// BORROW: element of `viewports`; valid in this method.
        for ( Viewport viewportRef : viewports ) {
            if ( viewportRef.isActive() && viewportRef.contains(xPercent, yPercent) ) {
                foundRef = viewportRef;
            }
        }
        return foundRef;
    }

    /**
    Translates a x coordinate given in pixels of the set area to pixels of the
    given viewport.
    @param viewportRef
    @param x
    @return x relative to the left of the viewport
    */
    /// BORROW: `viewportRef`: valid during the call.
    public int toViewportX(Viewport viewportRef, int x)
    {
        return x - viewportRef.getPixelStartX();
    }

    /**
    Translates a y coordinate given in pixels of the set area (origin at the
    upper left corner) to pixels of the given viewport (same convention).
    @param viewportRef
    @param y
    @return y relative to the top of the viewport
    */
    /// BORROW: `viewportRef`: valid during the call.
    public int toViewportY(Viewport viewportRef, int y)
    {
        return y + viewportRef.getPixelSizeY() -
            (sizeYInPixels - viewportRef.getPixelStartY());
    }

    /**
    Translates a x coordinate given in pixels of the given viewport to pixels
    of the set area. It is the inverse of `toViewportX`.
    @param viewportRef
    @param x x relative to the left of the viewport
    @return x in the set area
    */
    /// BORROW: `viewportRef`: valid during the call.
    public int toSetX(Viewport viewportRef, int x)
    {
        return x + viewportRef.getPixelStartX();
    }

    /**
    Translates a y coordinate given in pixels of the given viewport (origin
    at its upper left corner) to pixels of the set area (same convention). It
    is the inverse of `toViewportY`.
    @param viewportRef
    @param y y relative to the top of the viewport
    @return y in the set area
    */
    /// BORROW: `viewportRef`: valid during the call.
    public int toSetY(Viewport viewportRef, int y)
    {
        return y - viewportRef.getPixelSizeY() +
            (sizeYInPixels - viewportRef.getPixelStartY());
    }

    /**
    Updates the percent-based area and the active status of the viewports
    according to the selection, the maximized status and the layout style.
    */
    public void updateLayout()
    {
        int n = viewports.size();
        int i;

        clampSelection();
        if ( n == 0 ) {
            return;
        }

        if ( fullViewport ) {
            showOnlySelectedViewport();
            return;
        }

        switch ( n ) {
          case 1:
            viewports.get(0).setActive(true);
            viewports.get(0).setPercentArea(0, 0, 1, 1);
            break;
          case 2:
            applyLayout(LAYOUTS_2);
            break;
          case 3:
            applyLayout(LAYOUTS_3);
            break;
          case 4:
            applyLayout(LAYOUTS_4);
            break;
          default:
            // Not supported layout: first viewport is shown maximized
            selectedViewportIndex = 0;
            for ( i = 0; i < n; i++ ) {
                viewports.get(i).setActive(i == 0);
            }
            viewports.get(0).setPercentArea(0, 0, 1, 1);
            break;
        }
    }

    /**
    Applies the layout selected by `layoutStyle` among the given ones. After
    the last defined layout there is one more style, where only the selected
    viewport is visible.
    */
    /// BORROW: `layoutsRef`: valid during the call.
    private void applyLayout(double[][][] layoutsRef)
    {
        int style = layoutStyle % (layoutsRef.length + 1);

        if ( style == layoutsRef.length ) {
            showOnlySelectedViewport();
        }
        else {
            applyLayout(layoutsRef[style]);
        }
    }

    /**
    Shows the selected viewport using all the area, hiding the others.
    */
    private void showOnlySelectedViewport()
    {
        int i;

        for ( i = 0; i < viewports.size(); i++ ) {
            /// BORROW: element of `viewports`; valid in this method.
            Viewport viewportRef = viewports.get(i);
            viewportRef.setActive(i == selectedViewportIndex);
            if ( i == selectedViewportIndex ) {
                viewportRef.setPercentArea(0, 0, 1, 1);
            }
        }
    }

    private void applyLayout(double[][] areas)
    {
        int i;

        for ( i = 0; i < areas.length; i++ ) {
            /// BORROW: element of `viewports`; valid in this method.
            Viewport viewportRef = viewports.get(i);
            viewportRef.setActive(true);
            viewportRef.setPercentArea(areas[i][0], areas[i][1], areas[i][2], areas[i][3]);
        }
    }

    private void clampSelection()
    {
        if ( selectedViewportIndex < 0 || selectedViewportIndex >= viewports.size() ) {
            selectedViewportIndex = 0;
        }
    }
}
