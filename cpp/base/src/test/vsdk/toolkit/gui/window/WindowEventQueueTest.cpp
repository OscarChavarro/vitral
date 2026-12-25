#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/WindowEvent.h"
#include "vsdk/toolkit/gui/window/WindowEventQueue.h"

/**
When a device goes away, its pending event is dropped and the later devices move down one index, at the end of
the queue, as SDL_PrivateJoystickRemoved does with SDL_JOYDEVICEADDED
*/
TEST(WindowEventQueueTest, given_addedDevices_when_oneGoesAway_then_theLaterOnesAreRenumberedAtTheEnd)
{
    // Copies, since EXPECT_EQ takes its values by reference (no definition of the constants in C++11)
    const int added = WindowEvent::JOY_DEVICE_ADDED;
    const int controllerAdded = WindowEvent::CONTROLLER_DEVICE_ADDED;
    const int wheel = WindowEvent::MOUSE_WHEEL;
    WindowEventQueue queue;
    WindowEvent event;

    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 0));
    queue.add(WindowEvent::mouseWheel(1, 2));
    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 1));
    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 2));
    queue.add(WindowEvent::joystickDevice(WindowEvent::CONTROLLER_DEVICE_ADDED, 2));

    queue.updateForDeviceRemoval(WindowEvent::JOY_DEVICE_ADDED, 1);

    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(wheel, event.getType());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(controllerAdded, event.getType());
    EXPECT_EQ(2, event.getWhich());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(added, event.getType());
    EXPECT_EQ(0, event.getWhich());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(added, event.getType());
    EXPECT_EQ(1, event.getWhich());
    EXPECT_EQ(0, queue.peep(&event, true, false));
}

TEST(WindowEventQueueTest, given_manyEvents_when_theRingGrows_then_theirOrderStays)
{
    // Arrange: the first event is not at the start of the ring when it grows
    WindowEventQueue queue;
    WindowEvent event;
    int taken = 0;
    int added = 0;
    for (; added < 40; added++)
    {
        queue.add(WindowEvent::mouseWheel(added, 0));
    }
    for (; taken < 30; taken++)
    {
        ASSERT_EQ(1, queue.peep(&event, true, false));
        EXPECT_EQ(taken, event.getWheelX());
    }

    // Action
    for (; added < 300; added++)
    {
        EXPECT_TRUE(queue.add(WindowEvent::mouseWheel(added, 0)));
    }

    // Assert
    EXPECT_EQ(270, queue.peep(nullptr, false, false));
    for (; taken < 300; taken++)
    {
        ASSERT_EQ(1, queue.peep(&event, true, false));
        EXPECT_EQ(taken, event.getWheelX());
    }
    EXPECT_EQ(0, queue.peep(&event, true, false));
}

TEST(WindowEventQueueTest, given_aFullQueue_when_addingAnEvent_then_itIsRefused)
{
    // Arrange
    WindowEventQueue queue;
    const int most = WindowEventQueue::MAX_EVENTS;
    bool added = true;
    for (int i = 0; i < most; i++)
    {
        added = added && queue.add(WindowEvent::quit());
    }

    // Action
    const bool more = queue.add(WindowEvent::quit());

    // Assert
    EXPECT_TRUE(added);
    EXPECT_FALSE(more);
    EXPECT_EQ(most, queue.peep(nullptr, false, false));
}

TEST(WindowEventQueueTest, given_severalTypes_when_removingSome_then_theOthersStayInOrder)
{
    // Arrange
    const int exposed = WindowEvent::WINDOW_EXPOSED;
    const int wheel = WindowEvent::MOUSE_WHEEL;
    WindowEventQueue queue;
    WindowEvent event;
    queue.add(WindowEvent::quit());
    queue.add(WindowEvent::window(WindowEvent::WINDOW_SIZE_CHANGED, 1, 1));
    queue.add(WindowEvent::window(WindowEvent::WINDOW_RESIZED, 1, 1));
    queue.add(WindowEvent::window(WindowEvent::WINDOW_EXPOSED, 0, 0));
    queue.add(WindowEvent::mouseWheel(1, 0));
    queue.add(WindowEvent::quit());

    // Action and assert: the quits, and then the sizes
    queue.flush(WindowEvent::QUIT);
    EXPECT_EQ(4, queue.peep(nullptr, false, false));
    queue.removeWindowEvents(WindowEvent::WINDOW_SIZE_CHANGED, false);
    EXPECT_EQ(3, queue.peep(nullptr, false, false));
    queue.removeWindowEvents(WindowEvent::WINDOW_SIZE_CHANGED, true);
    queue.updateForDeviceRemoval(WindowEvent::JOY_DEVICE_ADDED, 0);
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(exposed, event.getWindowEvent());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(wheel, event.getType());
    EXPECT_EQ(0, queue.peep(&event, true, false));
}
