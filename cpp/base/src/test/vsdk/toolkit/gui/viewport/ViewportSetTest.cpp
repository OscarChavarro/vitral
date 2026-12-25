#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetCommands.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

/**
Exercises the arrangement, the selection and the titles of the viewports of
a `ViewportSet`.

C++ counterpart of Java's `ViewportSetTest`.
*/

namespace {

const double EPS = 1.0e-9;

void addViewports(ViewportSet& set, int count)
{
    for ( int i = 0; i < count; i++ ) {
        set.addViewport(new Viewport());
    }
}

/// The active viewports that contain the point, given in percentages
int countViewportsAt(ViewportSet& set, double x, double y)
{
    int count = 0;

    for ( int i = 0; i < set.getViewportCount(); i++ ) {
        if ( set.getViewport(i)->isActive() && set.getViewport(i)->contains(x, y) ) {
            count++;
        }
    }
    return count;
}

/// Checks that every point is inside exactly one active viewport
void expectActiveViewportsTileTheSet(ViewportSet& set)
{
    // (these samples are never over a border: borders are at halves and thirds)
    for ( int i = 0; i < 10; i++ ) {
        for ( int j = 0; j < 10; j++ ) {
            EXPECT_EQ(countViewportsAt(set, 0.05 + 0.1 * i, 0.05 + 0.1 * j), 1)
                << set.getLayoutStyle() << ": " << i << ", " << j;
        }
    }
}

} // namespace

TEST(ViewportSetTest, given_anEmptySet_when_used_then_nothingIsSelected)
{
    // 1. Arrange
    ViewportSet set;

    // Action
    set.selectNextViewport();
    set.updateLayout();
    set.resize(100, 100);

    // Assert
    EXPECT_STREQ(set.getName().c_str(), "Viewport set");
    EXPECT_EQ(set.getViewportCount(), 0);
    EXPECT_EQ(set.getSelectedViewport(), nullptr);
    EXPECT_FALSE(set.isSelected(nullptr));
    EXPECT_EQ(set.countActiveViewports(), 0);
    EXPECT_EQ(set.getLayoutStyleCount(), 1);
    EXPECT_EQ(set.findViewportAt(50, 50), nullptr);
}

TEST(ViewportSetTest, given_theStandardSet_when_created_then_hasFourViewsWithThePerspectiveOneSelected)
{
    // Action
    ViewportSet* set = ViewportSet::createStandardSet("Main");

    // Assert
    EXPECT_STREQ(set->getName().c_str(), "Main");
    EXPECT_EQ(set->getViewportCount(), 4);
    EXPECT_EQ(set->countActiveViewports(), 4);
    EXPECT_EQ(set->getSelectedViewportIndex(), 1);
    EXPECT_STREQ(set->getSelectedViewport()->getTitle().c_str(), "Perspective");
    delete set;
}

TEST(ViewportSetTest, given_setsOfSeveralViewports_when_cyclingLayouts_then_theyTileTheAreaAndTheLastShowsOnlyTheSelected)
{
    // 1. Arrange
    // (index: number of viewports; the arrangements, plus the last style)
    const int styleCounts[] = {1, 1, 3, 7, 6};

    for ( int n = 1; n <= 4; n++ ) {
        ViewportSet set;
        addViewports(set, n);
        set.setSelectedViewportIndex(n - 1);

        // Assert
        EXPECT_EQ(set.getLayoutStyleCount(), styleCounts[n]);
        for ( int style = 0; style < styleCounts[n]; style++ ) {
            bool onlySelected = n > 1 && style == styleCounts[n] - 1;
            EXPECT_EQ(set.getLayoutStyle(), style);
            EXPECT_EQ(set.countActiveViewports(), onlySelected ? 1 : n);
            EXPECT_TRUE(set.getSelectedViewport()->isActive());
            expectActiveViewportsTileTheSet(set);

            // Action
            set.selectNextLayoutStyle();
        }

        // After the last style, the first one again
        EXPECT_EQ(set.countActiveViewports(), n);
    }
}

TEST(ViewportSetTest, given_moreViewportsThanTheLayouts_when_arranged_then_onlyTheFirstOneIsShown)
{
    // 1. Arrange
    ViewportSet set;

    // Action
    addViewports(set, 5);
    set.setSelectedViewportIndex(3);
    set.updateLayout();

    // Assert
    EXPECT_EQ(set.getLayoutStyleCount(), 1);
    EXPECT_EQ(set.countActiveViewports(), 1);
    EXPECT_TRUE(set.getViewport(0)->isActive());
    EXPECT_EQ(set.getSelectedViewportIndex(), 0);
    expectActiveViewportsTileTheSet(set);
}

TEST(ViewportSetTest, given_negativeLayoutStyle_when_set_then_theFirstOneIsUsed)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 2);

    // Action
    set.setLayoutStyle(-3);

    // Assert
    EXPECT_EQ(set.getLayoutStyle(), 0);
    set.setLayoutStyle(1);
    EXPECT_EQ(set.getLayoutStyle(), 1);
}

TEST(ViewportSetTest, given_aFullViewport_when_selectingTheNext_then_theNewOneIsMaximized)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 3);

    // Action
    set.toggleFullViewport();
    set.selectNextViewport();

    // Assert
    EXPECT_TRUE(set.isFullViewport());
    EXPECT_EQ(set.countActiveViewports(), 1);
    EXPECT_EQ(set.getSelectedViewportIndex(), 1);
    EXPECT_TRUE(set.getViewport(1)->isActive());
    expectActiveViewportsTileTheSet(set);
    set.toggleFullViewport();
    EXPECT_FALSE(set.isFullViewport());
    EXPECT_EQ(set.countActiveViewports(), 3);
    set.setFullViewport(true);
    EXPECT_TRUE(set.isFullViewport());
}

TEST(ViewportSetTest, given_theLastViewportSelected_when_selectingTheNext_then_theFirstOneIsSelected)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 3);

    // Action
    bool selected = set.selectViewport(set.getViewport(2));
    set.selectNextViewport();

    // Assert
    EXPECT_TRUE(selected);
    EXPECT_EQ(set.getSelectedViewportIndex(), 0);
    EXPECT_TRUE(set.isSelected(set.getViewport(0)));
    EXPECT_FALSE(set.isSelected(set.getViewport(2)));
}

TEST(ViewportSetTest, given_aViewportOfAnotherSet_when_selected_then_theSelectionIsKept)
{
    // 1. Arrange
    ViewportSet set;
    Viewport stranger;

    addViewports(set, 2);
    set.setSelectedViewportIndex(1);

    // Action
    bool selected = set.selectViewport(&stranger);

    // Assert
    EXPECT_FALSE(selected);
    EXPECT_EQ(set.getSelectedViewportIndex(), 1);
}

TEST(ViewportSetTest, given_theSelectedViewport_when_removed_then_theSelectionStaysInsideTheSet)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 3);
    set.setSelectedViewportIndex(2);
    Viewport* last = set.getViewport(2);

    // Action
    Viewport* removed = set.removeViewport(2);

    // Assert
    EXPECT_EQ(removed, last);
    EXPECT_EQ(set.getViewportCount(), 2);
    EXPECT_EQ(set.getSelectedViewportIndex(), 0);
    expectActiveViewportsTileTheSet(set);
    EXPECT_EQ(set.removeViewport(-1), nullptr);
    EXPECT_EQ(set.removeViewport(2), nullptr);
    EXPECT_EQ(set.getViewportCount(), 2);
    delete removed;
}

TEST(ViewportSetTest, given_aNullViewport_when_added_then_itIsIgnored)
{
    // 1. Arrange
    ViewportSet set;

    // Action
    set.addViewport(nullptr);

    // Assert
    EXPECT_EQ(set.getViewportCount(), 0);
}

TEST(ViewportSetTest, given_titleColors_when_askedForAViewport_then_dependOnTheSelection)
{
    // 1. Arrange
    ViewportSet set;
    ColorRgb blue(0, 0, 1);
    ColorRgb green(0, 1, 0);

    addViewports(set, 2);

    // Action
    double defaultBlue = set.getTitleColor().b();
    double defaultSelectedBlue = set.getSelectedTitleColor().b();
    set.setTitleColor(blue);
    set.setSelectedTitleColor(green);

    // Assert
    // (white and yellow by default)
    EXPECT_NEAR(defaultBlue, 1.0, 0.0);
    EXPECT_NEAR(defaultSelectedBlue, 0.0, 0.0);
    EXPECT_NEAR(set.getTitleColorFor(set.getViewport(0)).g(), 1.0, 0.0);
    EXPECT_NEAR(set.getTitleColorFor(set.getViewport(0)).b(), 0.0, 0.0);
    EXPECT_NEAR(set.getTitleColorFor(set.getViewport(1)).g(), 0.0, 0.0);
    EXPECT_NEAR(set.getTitleColorFor(set.getViewport(1)).b(), 1.0, 0.0);
}

TEST(ViewportSetTest, given_anI18nContext_when_askingForTitles_then_menuCommandAndCameraNamesAreUsedInThatOrder)
{
    // 1. Arrange
    ViewportSet set;
    Widget context;
    WidgetMenu* popup = new WidgetMenu(&context);
    WidgetMenuItem* item = new WidgetMenuItem(&context);
    WidgetCommand* topCommand = new WidgetCommand();
    WidgetCommand* leftCommand = new WidgetCommand();

    addViewports(set, 1);
    Viewport* viewport = set.getViewport(0);

    popup->setName(ViewportSetCommands::POPUP_PROJECTION_LOCATION);
    item->setName("Superior");
    item->setCommandName(ViewportSetCommands::IDV_PROJECTION_LOCATION_TOP);
    popup->addChild(item);
    topCommand->setId(ViewportSetCommands::IDV_PROJECTION_LOCATION_TOP);
    topCommand->setName("Vista superior");
    leftCommand->setId(ViewportSetCommands::IDV_PROJECTION_LOCATION_LEFT);
    leftCommand->setName("Izquierda");
    context.addCommand(topCommand);
    context.addCommand(leftCommand);
    viewport->setActiveCamera(viewport->getTopCamera());

    // Action
    java::String withoutContext = set.getTitleFor(viewport);
    set.setI18nContext(&context);
    java::String withoutPopup = set.getTitleFor(viewport);
    context.addPopupMenu(popup);
    java::String fromMenu = set.getTitleFor(viewport);
    viewport->setActiveCamera(viewport->getLeftCamera());
    java::String fromCommand = set.getTitleFor(viewport);
    viewport->setActiveCamera(viewport->getFrontCamera());
    java::String fromCamera = set.getTitleFor(viewport);

    // Assert
    EXPECT_EQ(set.getI18nContext(), &context);
    EXPECT_STREQ(withoutContext.c_str(), "Top");
    EXPECT_STREQ(withoutPopup.c_str(), "Vista superior");
    EXPECT_STREQ(fromMenu.c_str(), "Superior");
    EXPECT_STREQ(fromCommand.c_str(), "Izquierda");
    EXPECT_STREQ(fromCamera.c_str(), "Front");
}

TEST(ViewportSetTest, given_anElementScaler_when_set_then_nullIsIgnored)
{
    // 1. Arrange
    ViewportSet set;
    ViewportElementScaler scaler;

    // Action
    bool hasDefault = set.getElementScaler() != nullptr;
    set.setElementScaler(&scaler);
    set.setElementScaler(nullptr);

    // Assert
    EXPECT_TRUE(hasDefault);
    EXPECT_EQ(set.getElementScaler(), &scaler);
}

TEST(ViewportSetTest, given_twoColumns_when_findingAViewport_then_thePixelDecidesIt)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 2);

    // Action
    Viewport* beforeTheSize = set.findViewportAt(10, 10);
    set.setSizeXInPixels(200);
    set.setSizeYInPixels(100);
    set.updatePixelAreas();

    // Assert
    EXPECT_EQ(beforeTheSize, nullptr);
    EXPECT_EQ(set.getSizeXInPixels(), 200);
    EXPECT_EQ(set.getSizeYInPixels(), 100);
    EXPECT_EQ(set.findViewportAt(10, 10), set.getViewport(0));
    EXPECT_EQ(set.findViewportAt(190, 10), set.getViewport(1));
    // Over the shared border, the last one
    EXPECT_EQ(set.findViewportAt(100, 50), set.getViewport(1));
    EXPECT_EQ(set.findViewportAt(201, 50), nullptr);
    EXPECT_EQ(set.getViewport(1)->getPixelStartX(), 103);
    EXPECT_EQ(set.getViewport(1)->getPixelSizeX(), 94);
}

TEST(ViewportSetTest, given_theDefaultModes_when_cyclingTheRenderMode_then_alternatesBetweenGpuAndRaytracing)
{
    // 1. Arrange
    ViewportSet set;

    addViewports(set, 1);
    Viewport* viewport = set.getViewport(0);

    // Action
    set.cycleRenderMode(viewport);
    int first = viewport->getRenderMode();
    set.cycleRenderMode(viewport);
    int second = viewport->getRenderMode();
    set.cycleRenderMode(nullptr);

    // Assert
    EXPECT_EQ(first, static_cast<int>(Viewport::RENDER_MODE_RAYTRACING));
    EXPECT_EQ(second, static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
    EXPECT_EQ(viewport->getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
    EXPECT_EQ(set.getAvailableRenderModes().size(), 2);
}
