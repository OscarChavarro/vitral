package vsdk.toolkit.gui.viewport;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetCommand;
import vsdk.toolkit.gui.widget.WidgetMenu;
import vsdk.toolkit.gui.widget.WidgetMenuItem;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the arrangement, the selection and the titles of the viewports of
a `ViewportSet`.
*/
class ViewportSetTest
{
    private static final double EPS = 1.0e-9;

    private static void addViewports(ViewportSet set, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            set.addViewport(new Viewport());
        }
    }

    /// The active viewports that contain the point, given in percentages
    private static int countViewportsAt(ViewportSet set, double x, double y)
    {
        int count = 0;

        for ( int i = 0; i < set.getViewportCount(); i++ ) {
            if ( set.getViewport(i).isActive() && set.getViewport(i).contains(x, y) ) {
                count++;
            }
        }
        return count;
    }

    /// Checks that every point is inside exactly one active viewport
    private static void expectActiveViewportsTileTheSet(ViewportSet set)
    {
        // (these samples are never over a border: borders are at halves and thirds)
        for ( int i = 0; i < 10; i++ ) {
            for ( int j = 0; j < 10; j++ ) {
                assertThat(countViewportsAt(set, 0.05 + 0.1 * i, 0.05 + 0.1 * j)).as("" + set.getLayoutStyle() + ": " + i + ", " + j).isEqualTo(1);
            }
        }
    }

    @Test
    void given_anEmptySet_when_used_then_nothingIsSelected()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        // Action
        set.selectNextViewport();
        set.updateLayout();
        set.resize(100, 100);

        // Assert
        assertThat(set.getName()).isEqualTo("Viewport set");
        assertThat(set.getViewportCount()).isEqualTo(0);
        assertThat(set.getSelectedViewport()).isNull();
        assertThat(set.isSelected(null)).isFalse();
        assertThat(set.countActiveViewports()).isEqualTo(0);
        assertThat(set.getLayoutStyleCount()).isEqualTo(1);
        assertThat(set.findViewportAt(50, 50)).isNull();
    }

    @Test
    void given_theStandardSet_when_created_then_hasFourViewsWithThePerspectiveOneSelected()
    {
        // Action
        ViewportSet set = ViewportSet.createStandardSet("Main");

        // Assert
        assertThat(set.getName()).isEqualTo("Main");
        assertThat(set.getViewportCount()).isEqualTo(4);
        assertThat(set.countActiveViewports()).isEqualTo(4);
        assertThat(set.getSelectedViewportIndex()).isEqualTo(1);
        assertThat(set.getSelectedViewport().getTitle()).isEqualTo("Perspective");
    }

    @Test
    void given_setsOfSeveralViewports_when_cyclingLayouts_then_theyTileTheAreaAndTheLastShowsOnlyTheSelected()
    {
        // 1. Arrange
        // (index: number of viewports; the arrangements, plus the last style)
        int[] styleCounts = {1, 1, 3, 7, 6};

        for ( int n = 1; n <= 4; n++ ) {
            ViewportSet set = new ViewportSet();
            addViewports(set, n);
            set.setSelectedViewportIndex(n - 1);

            // Assert
            assertThat(set.getLayoutStyleCount()).isEqualTo(styleCounts[n]);
            for ( int style = 0; style < styleCounts[n]; style++ ) {
                boolean onlySelected = n > 1 && style == styleCounts[n] - 1;
                assertThat(set.getLayoutStyle()).isEqualTo(style);
                assertThat(set.countActiveViewports()).isEqualTo(onlySelected ? 1 : n);
                assertThat(set.getSelectedViewport().isActive()).isTrue();
                expectActiveViewportsTileTheSet(set);

                // Action
                set.selectNextLayoutStyle();
            }

            // After the last style, the first one again
            assertThat(set.countActiveViewports()).isEqualTo(n);
        }
    }

    @Test
    void given_moreViewportsThanTheLayouts_when_arranged_then_onlyTheFirstOneIsShown()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        // Action
        addViewports(set, 5);
        set.setSelectedViewportIndex(3);
        set.updateLayout();

        // Assert
        assertThat(set.getLayoutStyleCount()).isEqualTo(1);
        assertThat(set.countActiveViewports()).isEqualTo(1);
        assertThat(set.getViewport(0).isActive()).isTrue();
        assertThat(set.getSelectedViewportIndex()).isEqualTo(0);
        expectActiveViewportsTileTheSet(set);
    }

    @Test
    void given_negativeLayoutStyle_when_set_then_theFirstOneIsUsed()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 2);

        // Action
        set.setLayoutStyle(-3);

        // Assert
        assertThat(set.getLayoutStyle()).isEqualTo(0);
        set.setLayoutStyle(1);
        assertThat(set.getLayoutStyle()).isEqualTo(1);
    }

    @Test
    void given_aFullViewport_when_selectingTheNext_then_theNewOneIsMaximized()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 3);

        // Action
        set.toggleFullViewport();
        set.selectNextViewport();

        // Assert
        assertThat(set.isFullViewport()).isTrue();
        assertThat(set.countActiveViewports()).isEqualTo(1);
        assertThat(set.getSelectedViewportIndex()).isEqualTo(1);
        assertThat(set.getViewport(1).isActive()).isTrue();
        expectActiveViewportsTileTheSet(set);
        set.toggleFullViewport();
        assertThat(set.isFullViewport()).isFalse();
        assertThat(set.countActiveViewports()).isEqualTo(3);
        set.setFullViewport(true);
        assertThat(set.isFullViewport()).isTrue();
    }

    @Test
    void given_theLastViewportSelected_when_selectingTheNext_then_theFirstOneIsSelected()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 3);

        // Action
        boolean selected = set.selectViewport(set.getViewport(2));
        set.selectNextViewport();

        // Assert
        assertThat(selected).isTrue();
        assertThat(set.getSelectedViewportIndex()).isEqualTo(0);
        assertThat(set.isSelected(set.getViewport(0))).isTrue();
        assertThat(set.isSelected(set.getViewport(2))).isFalse();
    }

    @Test
    void given_aViewportOfAnotherSet_when_selected_then_theSelectionIsKept()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        Viewport stranger = new Viewport();

        addViewports(set, 2);
        set.setSelectedViewportIndex(1);

        // Action
        boolean selected = set.selectViewport(stranger);

        // Assert
        assertThat(selected).isFalse();
        assertThat(set.getSelectedViewportIndex()).isEqualTo(1);
    }

    @Test
    void given_theSelectedViewport_when_removed_then_theSelectionStaysInsideTheSet()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 3);
        set.setSelectedViewportIndex(2);
        Viewport last = set.getViewport(2);

        // Action
        Viewport removed = set.removeViewport(2);

        // Assert
        assertThat(removed).isEqualTo(last);
        assertThat(set.getViewportCount()).isEqualTo(2);
        assertThat(set.getSelectedViewportIndex()).isEqualTo(0);
        expectActiveViewportsTileTheSet(set);
        assertThat(set.removeViewport(-1)).isNull();
        assertThat(set.removeViewport(2)).isNull();
        assertThat(set.getViewportCount()).isEqualTo(2);
    }

    @Test
    void given_aNullViewport_when_added_then_itIsIgnored()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        // Action
        set.addViewport(null);

        // Assert
        assertThat(set.getViewportCount()).isEqualTo(0);
    }

    @Test
    void given_titleColors_when_askedForAViewport_then_dependOnTheSelection()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        ColorRgb blue = new ColorRgb(0, 0, 1);
        ColorRgb green = new ColorRgb(0, 1, 0);

        addViewports(set, 2);

        // Action
        double defaultBlue = set.getTitleColor().b();
        double defaultSelectedBlue = set.getSelectedTitleColor().b();
        set.setTitleColor(blue);
        set.setSelectedTitleColor(green);

        // Assert
        // (white and yellow by default)
        assertThat(defaultBlue).isCloseTo(1.0, offset(0.0));
        assertThat(defaultSelectedBlue).isCloseTo(0.0, offset(0.0));
        assertThat(set.getTitleColorFor(set.getViewport(0)).g()).isCloseTo(1.0, offset(0.0));
        assertThat(set.getTitleColorFor(set.getViewport(0)).b()).isCloseTo(0.0, offset(0.0));
        assertThat(set.getTitleColorFor(set.getViewport(1)).g()).isCloseTo(0.0, offset(0.0));
        assertThat(set.getTitleColorFor(set.getViewport(1)).b()).isCloseTo(1.0, offset(0.0));
    }

    @Test
    void given_anI18nContext_when_askingForTitles_then_menuCommandAndCameraNamesAreUsedInThatOrder()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        Widget context = new Widget();
        WidgetMenu popup = new WidgetMenu(context);
        WidgetMenuItem item = new WidgetMenuItem(context);
        WidgetCommand topCommand = new WidgetCommand();
        WidgetCommand leftCommand = new WidgetCommand();

        addViewports(set, 1);
        Viewport viewport = set.getViewport(0);

        popup.setName(ViewportSetCommands.POPUP_PROJECTION_LOCATION);
        item.setName("Superior");
        item.setCommandName(ViewportSetCommands.IDV_PROJECTION_LOCATION_TOP);
        popup.addChild(item);
        topCommand.setId(ViewportSetCommands.IDV_PROJECTION_LOCATION_TOP);
        topCommand.setName("Vista superior");
        leftCommand.setId(ViewportSetCommands.IDV_PROJECTION_LOCATION_LEFT);
        leftCommand.setName("Izquierda");
        context.addCommand(topCommand);
        context.addCommand(leftCommand);
        viewport.setActiveCamera(viewport.getTopCamera());

        // Action
        String withoutContext = set.getTitleFor(viewport);
        set.setI18nContext(context);
        String withoutPopup = set.getTitleFor(viewport);
        context.addPopupMenu(popup);
        String fromMenu = set.getTitleFor(viewport);
        viewport.setActiveCamera(viewport.getLeftCamera());
        String fromCommand = set.getTitleFor(viewport);
        viewport.setActiveCamera(viewport.getFrontCamera());
        String fromCamera = set.getTitleFor(viewport);

        // Assert
        assertThat(set.getI18nContext()).isEqualTo(context);
        assertThat(withoutContext).isEqualTo("Top");
        assertThat(withoutPopup).isEqualTo("Vista superior");
        assertThat(fromMenu).isEqualTo("Superior");
        assertThat(fromCommand).isEqualTo("Izquierda");
        assertThat(fromCamera).isEqualTo("Front");
    }

    @Test
    void given_anElementScaler_when_set_then_nullIsIgnored()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        ViewportElementScaler scaler = new ViewportElementScaler();

        // Action
        boolean hasDefault = set.getElementScaler() != null;
        set.setElementScaler(scaler);
        set.setElementScaler(null);

        // Assert
        assertThat(hasDefault).isTrue();
        assertThat(set.getElementScaler()).isEqualTo(scaler);
    }

    @Test
    void given_twoColumns_when_findingAViewport_then_thePixelDecidesIt()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 2);

        // Action
        Viewport beforeTheSize = set.findViewportAt(10, 10);
        set.setSizeXInPixels(200);
        set.setSizeYInPixels(100);
        set.updatePixelAreas();

        // Assert
        assertThat(beforeTheSize).isNull();
        assertThat(set.getSizeXInPixels()).isEqualTo(200);
        assertThat(set.getSizeYInPixels()).isEqualTo(100);
        assertThat(set.findViewportAt(10, 10)).isEqualTo(set.getViewport(0));
        assertThat(set.findViewportAt(190, 10)).isEqualTo(set.getViewport(1));
        // Over the shared border, the last one
        assertThat(set.findViewportAt(100, 50)).isEqualTo(set.getViewport(1));
        assertThat(set.findViewportAt(201, 50)).isNull();
        assertThat(set.getViewport(1).getPixelStartX()).isEqualTo(103);
        assertThat(set.getViewport(1).getPixelSizeX()).isEqualTo(94);
    }

    @Test
    void given_theDefaultModes_when_cyclingTheRenderMode_then_alternatesBetweenGpuAndRaytracing()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();

        addViewports(set, 1);
        Viewport viewport = set.getViewport(0);

        // Action
        set.cycleRenderMode(viewport);
        int first = viewport.getRenderMode();
        set.cycleRenderMode(viewport);
        int second = viewport.getRenderMode();
        set.cycleRenderMode(null);

        // Assert
        assertThat(first).isEqualTo(Viewport.RENDER_MODE_RAYTRACING);
        assertThat(second).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
        assertThat(set.getAvailableRenderModes()).hasSize(2);
    }
}
