#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetCommands.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionListener.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h"

/**
Exercises the keyboard and mouse interaction over a `ViewportSet`: selection,
arrangement, display commands and the request of the projection location menu.

C++ counterpart of Java's `ViewportSetInteractionTechniquesTest`.
*/

namespace {

/// Keeps the last menu requested, and how many were
class RecordingListener : public ViewportSetInteractionListener {
public:
    RecordingListener() : count(0), viewport(nullptr), x(0), y(0) {}

    int count;
    Viewport* viewport;
    int x;
    int y;

    virtual void projectionLocationMenuRequested(Viewport* viewport, int x, int y) override
    {
        count++;
        this->viewport = viewport;
        this->x = x;
        this->y = y;
    }
};

KeyEvent typed(char character)
{
    KeyEvent event;

    event.setUnicodeId(character);
    return event;
}

KeyEvent pressed(int keycode)
{
    KeyEvent event;

    event.setKeycode(keycode);
    return event;
}

MouseEvent mouse(int x, int y)
{
    MouseEvent event;

    event.setX(x);
    event.setY(y);
    event.setButton(MouseEvent::BUTTON1);
    return event;
}

/// Two columns, of 200 x 200 pixels each, with their titles at (10, 20)
void prepareTwoColumns(ViewportSet& set)
{
    set.addViewport(new Viewport());
    set.addViewport(new Viewport());
    set.resize(400, 200);
    set.getViewport(0)->setTitleArea(10, 20, 50, 12);
    set.getViewport(1)->setTitleArea(10, 20, 50, 12);
}

} // namespace

TEST(ViewportSetInteractionTechniquesTest, given_cameraKeys_when_typed_then_theSelectedViewportChangesItsCamera)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    const char keys[] = {'t', 'l', 'f', 'b', 'p'};
    const char* titles[] = {"Top", "Left", "Front", "Bottom", "Perspective"};

    set.setSelectedViewportIndex(1);
    for ( int i = 0; i < 5; i++ ) {
        // Action
        bool processed = techniques.processKeyPressedEvent(typed(keys[i]));

        // Assert
        EXPECT_TRUE(processed) << titles[i];
        EXPECT_STREQ(set.getViewport(1)->getTitle().c_str(), titles[i]);
        EXPECT_STREQ(set.getViewport(0)->getTitle().c_str(), "Perspective");
    }
    EXPECT_EQ(techniques.getViewportSet(), &set);
}

TEST(ViewportSetInteractionTechniquesTest, given_displayKeys_when_pressed_then_gridModeAndSizeChange)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    Viewport* viewport = set.getSelectedViewport();

    // Action
    bool gridProcessed = techniques.processKeyPressedEvent(typed('g'));
    bool modeProcessed = techniques.processKeyPressedEvent(pressed(KeyEvent::KEY_9));
    bool sizeProcessed = techniques.processKeyPressedEvent(typed('0'));
    int firstSize = viewport->getRequestedSizeXInPixels();
    bool numericPadProcessed = techniques.processKeyPressedEvent(pressed(KeyEvent::KEY_NUM0));
    int secondSize = viewport->getRequestedSizeXInPixels();

    // Assert
    EXPECT_TRUE(gridProcessed);
    EXPECT_FALSE(viewport->isShowGrid());
    EXPECT_TRUE(modeProcessed);
    EXPECT_EQ(viewport->getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_RAYTRACING));
    EXPECT_TRUE(sizeProcessed);
    EXPECT_EQ(firstSize, 320);
    EXPECT_TRUE(numericPadProcessed);
    EXPECT_EQ(secondSize, 640);
    EXPECT_TRUE(techniques.processKeyPressedEvent(typed('.')));
    EXPECT_EQ(viewport->getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
}

TEST(ViewportSetInteractionTechniquesTest, given_arrangementKeys_when_typed_then_selectionAndLayoutChange)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    KeyEvent altW = typed('w');

    altW.setModifierMask(KeyEvent::MASK_ALT);

    // Action
    bool nextProcessed = techniques.processKeyPressedEvent(typed(';'));
    bool layoutProcessed = techniques.processKeyPressedEvent(typed(','));
    bool plainWProcessed = techniques.processKeyPressedEvent(typed('w'));
    bool fullAfterPlainW = set.isFullViewport();
    bool altWProcessed = techniques.processKeyPressedEvent(altW);

    // Assert
    EXPECT_TRUE(nextProcessed);
    EXPECT_EQ(set.getSelectedViewportIndex(), 1);
    EXPECT_TRUE(layoutProcessed);
    EXPECT_EQ(set.getLayoutStyle(), 1);
    EXPECT_FALSE(plainWProcessed);
    EXPECT_FALSE(fullAfterPlainW);
    EXPECT_TRUE(altWProcessed);
    EXPECT_TRUE(set.isFullViewport());
    EXPECT_EQ(set.countActiveViewports(), 1);
}

TEST(ViewportSetInteractionTechniquesTest, given_otherKeysOrAnEmptySet_when_typed_then_theyAreNotProcessed)
{
    // 1. Arrange
    ViewportSet set;
    ViewportSet emptySet;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    ViewportSetInteractionTechniques emptyTechniques(&emptySet);

    // Action / Assert
    EXPECT_FALSE(techniques.processKeyPressedEvent(typed('q')));
    EXPECT_FALSE(emptyTechniques.processKeyPressedEvent(typed('g')));
    EXPECT_FALSE(emptyTechniques.processCommand(ViewportSetCommands::IDV_PROJECTION_LOCATION_TOP));
}

TEST(ViewportSetInteractionTechniquesTest, given_commands_when_processed_then_theyApplyToTheirViewport)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);

    // Action
    bool location = techniques.processCommand(ViewportSetCommands::IDV_PROJECTION_LOCATION_TOP);
    bool mode = techniques.processCommand(ViewportSetCommands::IDV_RENDER_MODE_CPU, set.getViewport(1));
    bool unknown = techniques.processCommand("IDC_FILE_OPEN");

    // Assert
    EXPECT_TRUE(location);
    EXPECT_STREQ(set.getViewport(0)->getTitle().c_str(), "Top");
    EXPECT_STREQ(set.getViewport(1)->getTitle().c_str(), "Perspective");
    EXPECT_TRUE(mode);
    EXPECT_EQ(set.getViewport(0)->getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
    EXPECT_EQ(set.getViewport(1)->getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_RAYTRACING));
    EXPECT_FALSE(unknown);
}

TEST(ViewportSetInteractionTechniquesTest, given_aPressOverAViewport_when_processed_then_itIsSelected)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);

    // Action
    bool pressedRight = techniques.processMousePressedEvent(mouse(300, 150));
    int afterPress = set.getSelectedViewportIndex();
    bool clickedLeft = techniques.processMouseClickedEvent(mouse(100, 150));
    int afterClick = set.getSelectedViewportIndex();
    bool draggedRight = techniques.processMouseDraggedEvent(mouse(300, 150));
    int afterDrag = set.getSelectedViewportIndex();
    bool outside = techniques.processMousePressedEvent(mouse(500, 150));

    // Assert
    EXPECT_TRUE(pressedRight);
    EXPECT_EQ(afterPress, 1);
    EXPECT_TRUE(clickedLeft);
    EXPECT_EQ(afterClick, 0);
    EXPECT_TRUE(draggedRight);
    EXPECT_EQ(afterDrag, 1);
    EXPECT_FALSE(outside);
    EXPECT_EQ(set.getSelectedViewportIndex(), 1);
}

TEST(ViewportSetInteractionTechniquesTest, given_theTitleOfTheSelectedViewport_when_clicked_then_theMenuIsRequestedBelowIt)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    RecordingListener listener;

    techniques.setListener(&listener);
    set.setSelectedViewportIndex(1);

    // Action
    // (the second viewport starts at the pixel (203, 3) of the set)
    bool overTitle = techniques.isPointerOverTitle(mouse(203 + 15, 3 + 25));
    techniques.processMousePressedEvent(mouse(203 + 15, 3 + 25));
    int countAfterPress = listener.count;
    bool released = techniques.processMouseReleasedEvent(mouse(203 + 16, 3 + 25));

    // Assert
    EXPECT_TRUE(overTitle);
    EXPECT_EQ(countAfterPress, 0);
    EXPECT_TRUE(released);
    EXPECT_EQ(listener.count, 1);
    EXPECT_EQ(listener.viewport, set.getViewport(1));
    EXPECT_EQ(listener.x, 203 + 10);
    EXPECT_EQ(listener.y, 3 + 20 + 12);
    // The request is made once
    techniques.processMouseReleasedEvent(mouse(203 + 16, 3 + 25));
    EXPECT_EQ(listener.count, 1);
}

TEST(ViewportSetInteractionTechniquesTest, given_otherClicks_when_processed_then_noMenuIsRequested)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    RecordingListener listener;
    MouseEvent rightButton = mouse(18, 28);

    techniques.setListener(&listener);
    rightButton.setButton(MouseEvent::BUTTON3);

    // Action
    // The title of a viewport that was not selected
    techniques.processMousePressedEvent(mouse(218, 28));
    techniques.processMouseReleasedEvent(mouse(218, 28));
    set.setSelectedViewportIndex(0);
    // Another button
    techniques.processMousePressedEvent(rightButton);
    techniques.processMouseReleasedEvent(rightButton);
    // Released out of the title
    techniques.processMousePressedEvent(mouse(18, 28));
    techniques.processMouseReleasedEvent(mouse(18, 100));
    // Released out of the set
    techniques.processMousePressedEvent(mouse(18, 28));
    bool releasedOutside = techniques.processMouseReleasedEvent(mouse(900, 28));

    // Assert
    EXPECT_EQ(listener.count, 0);
    EXPECT_FALSE(releasedOutside);
    EXPECT_FALSE(techniques.isPointerOverTitle(mouse(18, 100)));
    EXPECT_FALSE(techniques.isPointerOverTitle(mouse(900, 28)));
}

TEST(ViewportSetInteractionTechniquesTest, given_anEventOfTheSet_when_translatedToAViewport_then_onlyItsCoordinatesChange)
{
    // 1. Arrange
    ViewportSet set;
    prepareTwoColumns(set);
    ViewportSetInteractionTechniques techniques(&set);
    MouseEvent event = mouse(250, 60);

    event.setModifiers(MouseEvent::BUTTON1_DOWN_MASK);
    event.setClicks(-2);

    // Action
    MouseEvent translated = techniques.toViewportEvent(event, set.getViewport(1));

    // Assert
    EXPECT_EQ(techniques.findViewportAt(event), set.getViewport(1));
    EXPECT_EQ(translated.getX(), 250 - 203);
    EXPECT_EQ(translated.getY(), 60 - 3);
    EXPECT_EQ(translated.getButton(), static_cast<int>(MouseEvent::BUTTON1));
    EXPECT_EQ(translated.getModifiers(), static_cast<int>(MouseEvent::BUTTON1_DOWN_MASK));
    EXPECT_EQ(translated.getClicks(), -2);
}
