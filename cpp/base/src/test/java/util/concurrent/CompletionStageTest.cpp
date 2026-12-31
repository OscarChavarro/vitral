#include <memory>

#include <gtest/gtest.h>
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/CompletionStage.h"
#include "java/util/concurrent/ExecutionException.h"

class Completer : public java::Runnable {
  private:
    /// SHARED: the test keeps its reference while the thread runs.
    java::_CompletionState<int> *stateRef;

  public:
    /// SHARED: `stateRef`: the test keeps its reference while the thread runs.
    explicit Completer(java::_CompletionState<int> *stateRef) : stateRef(stateRef) {}

    void
    run() override
    {
        java::Thread::sleep(20);
        stateRef->complete(20);
    }
};

TEST(CompletionStageTest, given_aStageOfAnotherThread_when_chaining_then_theResultsFollow)
{
    // Arrange
    java::_CompletionState<int> *stateRef = new java::_CompletionState<int>();
    const java::CompletionStage<int> first(stateRef);
    int accepted = 0;
    const java::CompletionStage<java::String> second =
        first.thenApply<java::String>(java::Function<int, java::String>([](int value) {
            return java::String::valueOf(value + 1);
        }));
    const java::CompletionStage<java::Void *> last = second.thenAccept(
        java::Consumer<java::String>([&accepted](const java::String &text) { accepted = text.length(); }));
    Completer completer(stateRef);
    java::Thread thread(&completer);

    // Action
    thread.start();

    // Assert
    EXPECT_STREQ("21", second.toCompletableFuture().get().c_str());
    EXPECT_EQ(nullptr, last.toCompletableFuture().get());
    EXPECT_EQ(2, accepted);
    thread.join();
    stateRef->complete(99);
    EXPECT_EQ(20, first.toCompletableFuture().get());
    stateRef->release();
}

TEST(CompletionStageTest, given_aFailure_when_chaining_then_onlyExceptionallyRuns)
{
    // Arrange
    int calls = 0;
    const java::CompletionStage<int> failed =
        java::CompletionStage<int>::completedFuture(1).thenApply<int>(java::Function<int, int>([](int) -> int {
            throw java::IllegalStateException("bad");
        }));

    // Action
    const java::CompletionStage<int> next =
        failed.thenApply<int>(java::Function<int, int>([&calls](int value) { calls++; return value; }));
    const java::CompletionStage<int> recovered = next.exceptionally(
        java::Function<const java::Throwable &, int>([](const java::Throwable &problem) {
            return problem.getMessage().length();
        }));

    // Assert
    EXPECT_THROW(next.toCompletableFuture().get(), java::ExecutionException);
    EXPECT_EQ(0, calls);
    EXPECT_EQ(3, recovered.toCompletableFuture().get());
    EXPECT_EQ(3, recovered.exceptionally(java::Function<const java::Throwable &, int>(
        [](const java::Throwable &) { return 0; })).toCompletableFuture().get());
    EXPECT_THROW(java::CompletionStage<int>::failedFuture(java::IllegalStateException("x")).toCompletableFuture().get(),
        java::ExecutionException);
}

TEST(CompletionStageTest, given_anExceptionOfAnyType_when_chaining_then_theStageFails)
{
    // Arrange
    const java::CompletionStage<int> first = java::CompletionStage<int>::completedFuture(1);

    // Action
    const java::CompletionStage<int> applied = first.thenApply<int>(
        java::Function<int, int>([](int value) -> int { throw value; }));
    const java::CompletionStage<java::Void *> accepted = first.thenAccept(
        java::Consumer<int>([](const int &value) { throw value; }));
    const java::CompletionStage<int> recovered = applied.exceptionally(
        java::Function<const java::Throwable &, int>([](const java::Throwable &) -> int { throw 2; }));

    // Assert
    EXPECT_THROW(applied.toCompletableFuture().get(), java::ExecutionException);
    EXPECT_THROW(accepted.toCompletableFuture().get(), java::ExecutionException);
    EXPECT_THROW(recovered.toCompletableFuture().get(), java::ExecutionException);
}

TEST(CompletionStageTest, given_exceptionsOfJava_when_chaining_then_theStagesHaveTheirMessages)
{
    // Arrange
    const java::CompletionStage<int> first = java::CompletionStage<int>::completedFuture(1);

    // Action
    const java::CompletionStage<java::Void *> accepted = first.thenAccept(
        java::Consumer<int>([](const int &) { throw java::IllegalStateException("not accepted"); }));
    const java::CompletionStage<int> recovered =
        java::CompletionStage<int>::failedFuture(java::IllegalStateException("x")).exceptionally(
            java::Function<const java::Throwable &, int>([](const java::Throwable &) -> int {
                throw java::IllegalStateException("not recovered");
            }));

    // Assert
    try {
        accepted.toCompletableFuture().get();
        FAIL();
    }
    catch ( const java::ExecutionException &problem ) {
        EXPECT_STREQ("not accepted", problem.getMessage().c_str());
    }
    try {
        recovered.toCompletableFuture().get();
        FAIL();
    }
    catch ( const java::ExecutionException &problem ) {
        EXPECT_STREQ("not recovered", problem.getMessage().c_str());
    }
}

/// The state deletes the functions that never ran, with what they have inside
TEST(CompletionStageTest, given_aStageThatIsNeverCompleted_when_itEnds_then_itsActionsAreDeletedWithoutRunning)
{
    // Arrange
    int calls = 0;
    const std::shared_ptr<int> shared = std::make_shared<int>(0);
    java::_CompletionState<int> *stateRef = new java::_CompletionState<int>();

    // Action
    {
        const java::CompletionStage<int> first(stateRef);
        stateRef->release();
        first.thenApply<int>(java::Function<int, int>([&calls, shared](int value) { calls++; return value; }));
        EXPECT_GT(shared.use_count(), 1);
    }

    // Assert
    EXPECT_EQ(1, shared.use_count());
    EXPECT_EQ(0, calls);
}

TEST(CompletionStageTest, given_stages_when_copyingAndAssigning_then_theyShareTheResult)
{
    java::CompletionStage<int> stage = java::CompletionStage<int>::completedFuture(1);
    const java::CompletionStage<int> copy(stage);
    stage = java::CompletionStage<int>::completedFuture(2);
    EXPECT_EQ(1, copy.toCompletableFuture().get());
    EXPECT_EQ(2, stage.toCompletableFuture().get());
    stage = copy;
    EXPECT_EQ(1, stage.toCompletableFuture().get());
}
