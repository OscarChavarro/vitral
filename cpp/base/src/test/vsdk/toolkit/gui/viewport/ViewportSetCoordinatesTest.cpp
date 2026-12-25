#include <gtest/gtest.h>

#include <memory>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"

/**
Exercises the translation of pixel coordinates between a `ViewportSet` and
its viewports.

C++ counterpart of Java's `ViewportSetCoordinatesTest`.
*/

TEST(ViewportSetCoordinatesTest, given_everyViewportOfTheStandardSet_when_convertingBackAndForth_then_coordinatesAreKept)
{
    // 1. Arrange
    std::unique_ptr<ViewportSet> set(ViewportSet::createStandardSet("test"));

    set->resize(1600, 900);

    for ( int i = 0; i < set->getViewportCount(); i++ ) {
        Viewport* viewport = set->getViewport(i);

        for ( int x : {-20, 0, 37, 400} ) {
            for ( int y : {-20, 0, 55, 300} ) {
                // Action
                int setX = set->toSetX(viewport, x);
                int setY = set->toSetY(viewport, y);

                // Assert
                EXPECT_EQ(set->toViewportX(viewport, setX), x);
                EXPECT_EQ(set->toViewportY(viewport, setY), y);
            }
        }
    }
}

TEST(ViewportSetCoordinatesTest, given_aViewport_when_convertingItsUpperLeftCorner_then_itIsInsideTheViewportArea)
{
    // 1. Arrange
    std::unique_ptr<ViewportSet> set(ViewportSet::createStandardSet("test"));
    set->resize(1600, 900);
    Viewport* viewport = set->getViewport(1);

    // Action
    Viewport* found = set->findViewportAt(
        set->toSetX(viewport, 1), set->toSetY(viewport, 1));

    // Assert
    EXPECT_EQ(found, viewport);
}
