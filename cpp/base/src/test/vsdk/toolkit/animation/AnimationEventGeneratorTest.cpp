#include <gtest/gtest.h>
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/animation/AnimationEventGenerator.h"

/**
Port of Java's `AnimationEventGeneratorTest`. The case of the interrupted
thread is not here: `java::Thread` has no interruptions, and `stop` ends the
loop instead.
*/

namespace {

class RecordingListener : public AnimationListener {
  private:
    java::String name;
    java::ArrayList<java::String> *calls;
    int lastTick;
    int ticks;

  public:
    double lastTime;

    RecordingListener(const char *name, java::ArrayList<java::String> *calls, int lastTick)
        : name(name), calls(calls), lastTick(lastTick), ticks(0), lastTime(-1.0) {}

    void tick(const AnimationEvent &e) override {
        calls->add(name);
        lastTime = e.getTime();
        ticks++;
        if ( ticks == lastTick ) {
            throw java::IllegalStateException("stop after the last tick");
        }
    }
};

/// Ends the animation in its first tick, as the owner of the generator would
class StoppingListener : public AnimationListener {
  private:
    AnimationEventGenerator *generator;

  public:
    int ticks;

    explicit StoppingListener(AnimationEventGenerator *generator) : generator(generator), ticks(0) {}

    void tick(const AnimationEvent & /*e*/) override {
        ticks++;
        generator->stop();
    }
};

}

TEST(AnimationEventGeneratorTest, given_listeners_when_run_then_eachTickReachesThemInSubscriptionOrder) {
    // 1. Arrange
    java::ArrayList<java::String> calls;
    AnimationEventGenerator generator;
    RecordingListener first("first", &calls, -1);
    RecordingListener second("second", &calls, 2);
    generator.addAnimationListener(&first);
    generator.addAnimationListener(&second);

    // Action / Assert
    EXPECT_THROW(generator.run(), java::IllegalStateException);
    ASSERT_EQ(calls.size(), 4);
    EXPECT_STREQ(calls.get(0).c_str(), "first");
    EXPECT_STREQ(calls.get(1).c_str(), "second");
    EXPECT_STREQ(calls.get(2).c_str(), "first");
    EXPECT_STREQ(calls.get(3).c_str(), "second");
    // Seconds since the start of the animation, not since an epoch
    EXPECT_NEAR(second.lastTime, 0.0, 3600.0);
}

TEST(AnimationEventGeneratorTest, given_listenerThatStops_when_run_then_itEndsAfterThatTick) {
    // 1. Arrange
    AnimationEventGenerator generator;
    StoppingListener listener(&generator);
    generator.addAnimationListener(&listener);

    // Action
    generator.run();

    // Assert
    EXPECT_EQ(listener.ticks, 1);
}

TEST(AnimationEventGeneratorTest, given_stoppedGenerator_when_run_then_nothingTicks) {
    // 1. Arrange
    AnimationEventGenerator generator;
    StoppingListener listener(&generator);
    generator.addAnimationListener(&listener);
    generator.stop();

    // Action
    generator.run();

    // Assert
    EXPECT_EQ(listener.ticks, 0);
}
