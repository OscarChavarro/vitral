package vsdk.toolkit.gui;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The layouts of one to five viewport windows over a canvas, the full
viewport mode, and the selection of a view with the pointer.
*/
class ViewportWindowSetManagerTest
{
    private static final double EPSILON = 1.0e-12;

    private static ViewportWindowSetManager managerWithViews(int n)
    {
        ViewportWindowSetManager manager = new ViewportWindowSetManager();
        int i;
        for ( i = 0; i < n; i++ ) {
            manager.getViews().add(new ViewportWindow());
        }
        return manager;
    }

    private static void assertRectangle(ViewportWindow view, double startX,
        double startY, double sizeX, double sizeY)
    {
        assertThat(view.getViewportStartXPercent()).isCloseTo(startX, within(EPSILON));
        assertThat(view.getViewportStartYPercent()).isCloseTo(startY, within(EPSILON));
        assertThat(view.getViewportSizeXPercent()).isCloseTo(sizeX, within(EPSILON));
        assertThat(view.getViewportSizeYPercent()).isCloseTo(sizeY, within(EPSILON));
    }

    /**
    @return the sum of the areas of the active views
    */
    private static double activeArea(ViewportWindowSetManager manager)
    {
        double area = 0;
        int i;
        for ( i = 0; i < manager.getViews().size(); i++ ) {
            ViewportWindow view = manager.getViews().get(i);
            if ( view.isActive() ) {
                area += view.getViewportSizeXPercent() * view.getViewportSizeYPercent();
            }
        }
        return area;
    }

    @Test
    void given_newManager_when_created_then_hasNoViewsAndNoCanvas()
    {
        // Action
        ViewportWindowSetManager manager = new ViewportWindowSetManager();

        // Assert
        assertThat(manager.getViews()).isEmpty();
        assertThat(manager.getGlobalViewportXSize()).isEqualTo(0);
        assertThat(manager.getGlobalViewportYSize()).isEqualTo(0);
        assertThat(manager.getViewOrderStyle()).isEqualTo(0);
        assertThat(manager.getSelectedViewIndex()).isEqualTo(0);
        assertThat(manager.isFullViewportScreen()).isFalse();
    }

    @Test
    void given_twoViews_when_laidOut_then_theStyleChoosesColumnsOrRowsAndWrapsAround()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(2);
        int[] styles = {0, 1, 2, 3, -1};
        boolean[] columns = {true, false, true, false, false};
        int i;

        for ( i = 0; i < styles.length; i++ ) {
            // Action
            manager.setViewOrderStyle(styles[i]);
            manager.updateLayout();

            // Assert
            if ( columns[i] ) {
                assertRectangle(manager.getViews().get(0), 0, 0, 0.5, 1);
                assertRectangle(manager.getViews().get(1), 0.5, 0, 0.5, 1);
            }
            else {
                assertRectangle(manager.getViews().get(0), 0, 0.5, 1, 0.5);
                assertRectangle(manager.getViews().get(1), 0, 0, 1, 0.5);
            }
        }
    }

    @Test
    void given_threeOrFourViews_when_laidOutWithEachStyle_then_theyCoverTheCanvas()
    {
        // 1. Arrange
        int[] counts = {3, 4};
        int[] styles = {6, 5};
        int c;
        int style;

        for ( c = 0; c < counts.length; c++ ) {
            ViewportWindowSetManager manager = managerWithViews(counts[c]);
            for ( style = 0; style < styles[c]; style++ ) {
                // Action
                manager.setViewOrderStyle(style);
                manager.updateLayout();

                // Assert
                assertThat(manager.countActiveViews()).isEqualTo(counts[c]);
                assertThat(activeArea(manager)).isCloseTo(1.0, within(EPSILON));
            }
        }
    }

    @Test
    void given_fourViews_when_laidOutWithTheFirstStyle_then_theSecondViewIsTheLargeOne()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(4);
        manager.setViewOrderStyle(5);

        // Action
        manager.updateLayout();

        // Assert
        assertRectangle(manager.getViews().get(0), 0, 0, 1.0/3.0, 1.0/3.0);
        assertRectangle(manager.getViews().get(1), 1.0/3.0, 0, 2.0/3.0, 1);
        assertRectangle(manager.getViews().get(2), 0, 2.0/3.0, 1.0/3.0, 1.0/3.0);
        assertRectangle(manager.getViews().get(3), 0, 1.0/3.0, 1.0/3.0, 1.0/3.0);
    }

    @Test
    void given_oneOrFiveViews_when_laidOut_then_theFirstViewCoversTheCanvas()
    {
        // 1. Arrange
        ViewportWindowSetManager one = managerWithViews(1);
        ViewportWindowSetManager five = managerWithViews(5);
        five.getViews().get(0).setViewportSizeXPercent(0.5);

        // Action
        one.updateLayout();
        five.updateLayout();

        // Assert
        assertRectangle(one.getViews().get(0), 0, 0, 1, 1);
        assertRectangle(five.getViews().get(0), 0, 0, 1, 1);
    }

    @Test
    void given_noViews_when_laidOut_then_nothingChanges()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(0);

        // Action
        manager.updateLayout();

        // Assert
        assertThat(manager.getSelectedViewIndex()).isEqualTo(0);
        assertThat(manager.countActiveViews()).isEqualTo(0);
    }

    @Test
    void given_severalSelectedViews_when_laidOut_then_onlyTheFirstOneStaysSelected()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(3);
        manager.getViews().get(0).setSelected(false);

        // Action
        manager.updateLayout();

        // Assert
        assertThat(manager.getSelectedViewIndex()).isEqualTo(1);
        assertThat(manager.getViews().get(0).getSelected()).isFalse();
        assertThat(manager.getViews().get(1).getSelected()).isTrue();
        assertThat(manager.getViews().get(2).getSelected()).isFalse();
    }

    @Test
    void given_noSelectedView_when_laidOut_then_theFirstOneIsSelected()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(2);
        manager.getViews().get(0).setSelected(false);
        manager.getViews().get(1).setSelected(false);
        manager.setSelectedViewIndex(1);

        // Action
        manager.updateLayout();

        // Assert
        assertThat(manager.getSelectedViewIndex()).isEqualTo(0);
        assertThat(manager.getViews().get(0).getSelected()).isTrue();
    }

    @Test
    void given_fullViewportMode_when_laidOut_then_onlyTheSelectedViewIsActiveAndCoversTheCanvas()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(3);
        manager.setSelectedViewIndex(2);
        manager.setFullViewportScreen(true);

        // Action
        manager.updateLayout();

        // Assert
        assertThat(manager.isFullViewportScreen()).isTrue();
        assertThat(manager.getSelectedViewIndex()).isEqualTo(2);
        assertThat(manager.countActiveViews()).isEqualTo(1);
        assertThat(manager.getViews().get(2).isActive()).isTrue();
        assertThat(manager.getViews().get(2).getSelected()).isTrue();
        assertThat(manager.getViews().get(0).getSelected()).isFalse();
        assertRectangle(manager.getViews().get(2), 0, 0, 1, 1);

        // Action
        manager.toogleFullViewportScreen();
        manager.updateLayout();

        // Assert
        assertThat(manager.isFullViewportScreen()).isFalse();
        assertThat(manager.countActiveViews()).isEqualTo(3);
        assertThat(manager.getSelectedViewIndex()).isEqualTo(2);
    }

    @Test
    void given_twoColumns_when_pointingAtThem_then_findsTheViewUnderThePointer()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(2);
        manager.setGlobalViewportXSize(200);
        manager.setGlobalViewportYSize(100);
        manager.updateLayout();

        // Action
        ViewportWindow right = manager.getSelectedViewFromPointerPosition(150, 30, false);
        int unchangedIndex = manager.getSelectedViewIndex();
        ViewportWindow left = manager.getSelectedViewFromPointerPosition(20, 80, true);
        ViewportWindow outside = manager.getSelectedViewFromPointerPosition(300, 50, false);

        // Assert
        assertThat(right).isSameAs(manager.getViews().get(1));
        assertThat(unchangedIndex).isEqualTo(0);
        assertThat(left).isSameAs(manager.getViews().get(0));
        assertThat(outside).isNull();

        // Action
        ViewportWindow selected = manager.getSelectedViewFromPointerPosition(150, 30, true);

        // Assert
        assertThat(selected).isSameAs(manager.getViews().get(1));
        assertThat(manager.getSelectedViewIndex()).isEqualTo(1);
        assertThat(manager.getViews().get(0).getSelected()).isFalse();
        assertThat(manager.getViews().get(1).getSelected()).isTrue();
    }

    @Test
    void given_inactiveView_when_pointingAtIt_then_itIsNotFound()
    {
        // 1. Arrange
        ViewportWindowSetManager manager = managerWithViews(2);
        manager.setGlobalViewportXSize(200);
        manager.setGlobalViewportYSize(100);
        manager.updateLayout();
        manager.getViews().get(1).setActive(false);

        // Action
        ViewportWindow found = manager.getSelectedViewFromPointerPosition(150, 30, true);

        // Assert
        assertThat(found).isNull();
        assertThat(manager.getViews().get(1).getSelected()).isFalse();
        assertThat(manager.countActiveViews()).isEqualTo(1);
    }
}
