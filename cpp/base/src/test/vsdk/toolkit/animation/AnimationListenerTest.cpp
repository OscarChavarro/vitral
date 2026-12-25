#include <gtest/gtest.h>
#include "vsdk/toolkit/animation/AnimationListener.h"

namespace {

class SilentListener : public AnimationListener {
  public:
    void tick(const AnimationEvent & /*e*/) override {}
};

}

TEST(AnimationListenerTest, given_listenerWithoutPauseSupport_when_setPaused_then_itKeepsRunning) {
    // 1. Arrange
    SilentListener listener;

    // Action
    listener.setPaused(true);

    // Assert
    EXPECT_FALSE(listener.isPaused());
}
