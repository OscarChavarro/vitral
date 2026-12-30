#include <gtest/gtest.h>

#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmoInteractionTechniques.h"

/**
Exercises the keyboard control of a ray gizmo: its activation, the commands
of the numeric pad and the edition of its five numbers.

C++ counterpart of Java's `RayGizmoInteractionTechniquesTest`.
*/

namespace {

const double EPS = 1.0e-9;

KeyEvent key(int keycode)
{
    KeyEvent event;

    event.setKeycode(keycode);
    return event;
}

KeyEvent typed(char character)
{
    KeyEvent event;

    event.setUnicodeId(character);
    return event;
}

/// Gives the technique a ray that starts at (1, 2, 3) and points to +X
void pointToX(RayGizmoInteractionTechniques& technique)
{
    Ray ray(Vector3Dd(1, 2, 3), Vector3Dd(1, 0, 0));

    technique.setRay(&ray);
}

/// Unit vector from its yaw and pitch, in degrees
Vector3Dd direction(double yaw, double pitch)
{
    double y = yaw * M_PI / 180.0;
    double p = pitch * M_PI / 180.0;

    return Vector3Dd(std::cos(p) * std::cos(y), std::cos(p) * std::sin(y), std::sin(p));
}

} // namespace

TEST(RayGizmoInteractionTechniquesTest, given_aVisibleGizmo_when_created_then_isActiveWithTheRayOfTheGizmo)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);

    // Action
    RayGizmoInteractionTechniques technique(&gizmo);

    // Assert
    // (the gizmo points up; the pitch is limited to 89 degrees)
    EXPECT_TRUE(technique.isActive());
    EXPECT_EQ(technique.getInputGizmo(), gizmo.getInputGizmo());
    EXPECT_NEAR(technique.getInputGizmo()->getValue(4), 89.0, EPS);
}

TEST(RayGizmoInteractionTechniquesTest, given_theActivationKeys_when_pressed_then_theGizmoIsToggled)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo, KeyEvent::KEY_F5, KeyEvent::KEY_F6);

    // Action
    bool first = technique.processKeyPressedEvent(key(KeyEvent::KEY_F5));
    bool visibleAfterFirst = gizmo.isVisible();
    double secondsWhenInactive = gizmo.getDisableAfterElapsedSeconds();
    bool ignored = technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM6));
    bool second = technique.processKeyPressedEvent(key(KeyEvent::KEY_F6));
    bool visibleAfterSecond = gizmo.isVisible();
    double secondsWhenActive = gizmo.getDisableAfterElapsedSeconds();
    technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM5));

    // Assert
    EXPECT_TRUE(first);
    EXPECT_FALSE(visibleAfterFirst);
    EXPECT_NEAR(secondsWhenInactive, 2.0, EPS);
    // An inactive gizmo does not use the other keys
    EXPECT_FALSE(ignored);
    EXPECT_TRUE(second);
    EXPECT_TRUE(visibleAfterSecond);
    // While it is active it never hides by itself
    EXPECT_GT(secondsWhenActive, 1.0e300);
    EXPECT_FALSE(technique.isActive());
}

TEST(RayGizmoInteractionTechniquesTest, given_oneActivationKey_when_anotherIsPressed_then_nothingChanges)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo, KeyEvent::KEY_F5);

    // Action
    bool other = technique.processKeyPressedEvent(key(KeyEvent::KEY_F6));
    bool activeAfterOther = technique.isActive();
    technique.processKeyPressedEvent(key(KeyEvent::KEY_F5));

    // Assert
    EXPECT_FALSE(other);
    EXPECT_TRUE(activeAfterOther);
    EXPECT_FALSE(technique.isActive());
}

TEST(RayGizmoInteractionTechniquesTest, given_theNumericPad_when_movementKeysArePressed_then_theOriginMovesATenth)
{
    // 1. Arrange
    const int keys[] = {
        KeyEvent::KEY_NUM4, KeyEvent::KEY_NUM6, KeyEvent::KEY_NUM2,
        KeyEvent::KEY_NUM8, KeyEvent::KEY_NUM1, KeyEvent::KEY_NUM7
    };
    const Vector3Dd expected[] = {
        Vector3Dd(0.9, 2, 3), Vector3Dd(1.1, 2, 3), Vector3Dd(1, 1.9, 3),
        Vector3Dd(1, 2.1, 3), Vector3Dd(1, 2, 2.9), Vector3Dd(1, 2, 3.1)
    };

    for ( int i = 0; i < 6; i++ ) {
        RayGizmo gizmo(nullptr, 0);
        RayGizmoInteractionTechniques technique(&gizmo);
        pointToX(technique);

        // Action
        bool processed = technique.processKeyPressedEvent(key(keys[i]));
        gizmo.acquireSnapshot();

        // Assert
        EXPECT_TRUE(processed) << i;
        EXPECT_NEAR(gizmo.getPosition().distance(expected[i]), 0.0, EPS) << i;
        EXPECT_NEAR(gizmo.getDirection().distance(Vector3Dd(1, 0, 0)), 0.0, EPS) << i;
    }
}

TEST(RayGizmoInteractionTechniquesTest, given_theNumericPad_when_turningKeysArePressed_then_theDirectionTurnsFiveDegrees)
{
    // 1. Arrange
    const int keys[] = {
        KeyEvent::KEY_NUMASTERISK, KeyEvent::KEY_NUMSLASH,
        KeyEvent::KEY_NUMPLUS, KeyEvent::KEY_NUMMINUS
    };
    const double angles[][2] = {{-5, 0}, {5, 0}, {0, 5}, {0, -5}};

    for ( int i = 0; i < 4; i++ ) {
        RayGizmo gizmo(nullptr, 0);
        RayGizmoInteractionTechniques technique(&gizmo);
        pointToX(technique);

        // Action
        bool processed = technique.processKeyPressedEvent(key(keys[i]));
        gizmo.acquireSnapshot();

        // Assert
        EXPECT_TRUE(processed) << i;
        EXPECT_NEAR(gizmo.getDirection().distance(direction(angles[i][0], angles[i][1])), 0.0, EPS) << i;
        EXPECT_NEAR(gizmo.getPosition().distance(Vector3Dd(1, 2, 3)), 0.0, EPS) << i;
    }
}

TEST(RayGizmoInteractionTechniquesTest, given_manyPitchSteps_when_applied_then_thePitchStopsBeforeTheVertical)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo);

    pointToX(technique);

    // Action
    for ( int i = 0; i < 30; i++ ) {
        technique.processKeyPressedEvent(key(KeyEvent::KEY_NUMPLUS));
    }
    double highest = technique.getInputGizmo()->getValue(4);
    for ( int i = 0; i < 60; i++ ) {
        technique.processKeyPressedEvent(key(KeyEvent::KEY_NUMMINUS));
    }
    double lowest = technique.getInputGizmo()->getValue(4);

    // Assert
    EXPECT_NEAR(highest, 89.0, EPS);
    EXPECT_NEAR(lowest, -89.0, EPS);
}

TEST(RayGizmoInteractionTechniquesTest, given_theNumericPad_when_reflectionKeysArePressed_then_theirMaximumChanges)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 1);
    RayGizmoInteractionTechniques technique(&gizmo);

    // Action
    technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM9));
    int afterMore = gizmo.getMaxNumOfReflections();
    for ( int i = 0; i < 4; i++ ) {
        technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM3));
    }

    // Assert
    EXPECT_EQ(afterMore, 2);
    EXPECT_EQ(gizmo.getMaxNumOfReflections(), 0);
}

TEST(RayGizmoInteractionTechniquesTest, given_typedNumbers_when_enterIsPressed_then_theyAreApplied)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo);

    pointToX(technique);
    gizmo.acquireSnapshot();

    // Action
    // x = 7, and a pitch of 95 degrees that is limited
    technique.processKeyPressedEvent(typed('7'));
    for ( int i = 0; i < 4; i++ ) {
        technique.processKeyPressedEvent(key(KeyEvent::KEY_TAB));
    }
    technique.processKeyPressedEvent(typed('9'));
    bool digitProcessed = technique.processKeyPressedEvent(typed('5'));
    bool pendingBeforeEnter = gizmo.acquireSnapshot() != nullptr;
    bool editingBeforeEnter = technique.getInputGizmo()->isEditing();
    technique.processKeyPressedEvent(key(KeyEvent::KEY_ENTER));
    gizmo.acquireSnapshot();

    // Assert
    EXPECT_TRUE(digitProcessed);
    EXPECT_FALSE(pendingBeforeEnter);
    EXPECT_TRUE(editingBeforeEnter);
    EXPECT_FALSE(technique.getInputGizmo()->isEditing());
    EXPECT_NEAR(gizmo.getPosition().distance(Vector3Dd(7, 2, 3)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getDirection().distance(direction(0, 89)), 0.0, EPS);
}

TEST(RayGizmoInteractionTechniquesTest, given_aTypedNumber_when_theNumericPadIsUsed_then_theEditionIsDiscarded)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo);

    pointToX(technique);

    // Action
    technique.processKeyPressedEvent(typed('7'));
    technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM6));

    // Assert
    EXPECT_FALSE(technique.getInputGizmo()->isEditing());
    EXPECT_NEAR(technique.getInputGizmo()->getValue(0), 1.1, EPS);
}

TEST(RayGizmoInteractionTechniquesTest, given_anUnrelatedKeyOrNoRay_when_processed_then_nothingChanges)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    RayGizmoInteractionTechniques technique(&gizmo);

    pointToX(technique);
    gizmo.acquireSnapshot();

    // Action
    bool processed = technique.processKeyPressedEvent(typed('q'));
    technique.setRay(nullptr);

    // Assert
    EXPECT_FALSE(processed);
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
}

/// C++ only: the technique accepts a null gizmo
TEST(RayGizmoInteractionTechniquesTest, given_noGizmo_when_used_then_nothingIsProcessed)
{
    // 1. Arrange
    RayGizmoInteractionTechniques technique(nullptr);

    // Action
    bool activeAtTheStart = technique.isActive();
    technique.setActive(true);
    pointToX(technique);

    // Assert
    EXPECT_FALSE(activeAtTheStart);
    EXPECT_EQ(technique.getInputGizmo(), nullptr);
    EXPECT_FALSE(technique.processKeyPressedEvent(key(KeyEvent::KEY_NUM5)));
}
