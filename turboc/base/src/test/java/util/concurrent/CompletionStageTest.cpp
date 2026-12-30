#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/CompletionStage.h"
#include "java/util/concurrent/ExecutionException.h"

class Completer : public Runnable {
  private:
    SharedPointer<_CompletionState<int> > state;

  public:
    explicit Completer(const SharedPointer<_CompletionState<int> > &state) : state(state) {}

    void
    run()
    {
        state->complete(20);
    }
};

class NextText : public Function<int, String> {
  public:
    virtual String apply(int value) { return String::valueOf(value + 1); }
};

class LengthConsumer : public Consumer<String> {
  private:
    int accepted;

  public:
    LengthConsumer() : accepted(0) {}
    virtual void accept(String text) { accepted = text.length(); }
    int getAccepted() const { return accepted; }
};

class FailingFunction : public Function<int, int> {
  public:
    virtual int
    apply(int value)
    {
        if ( value >= 0 ) {
            throw IllegalStateException("bad");
        }
        return value;
    }
};

class CountingFunction : public Function<int, int> {
  private:
    int calls;

  public:
    CountingFunction() : calls(0) {}
    virtual int apply(int value) { calls++; return value; }
    int getCalls() const { return calls; }
};

class MessageLength : public Function<const Throwable &, int> {
  public:
    virtual int apply(const Throwable &problem) { return problem.getMessage().length(); }
};

TEST(CompletionStageTest, given_aStageOfAnotherThread_when_chaining_then_theResultsFollow)
{
    // Arrange
    NextText mapper;
    LengthConsumer consumer;
    SharedPointer<_CompletionState<int> > state(new _CompletionState<int>());
    const CompletionStage<int> first(state);
    const CompletionStage<String> second = thenApply(first, &mapper);
    const CompletionStage<void *> last = second.thenAccept(&consumer);
    Completer completer(state);

    // Action
#ifndef VITRAL_WITHOUT_PTHREADS
    Thread thread(&completer);
    thread.start();
#else
    completer.run();
#endif

    // Assert
    EXPECT_STREQ("21", second.toCompletableFuture().get().c_str());
    EXPECT_TRUE(last.toCompletableFuture().get() == NULL);
    EXPECT_EQ(2, consumer.getAccepted());
#ifndef VITRAL_WITHOUT_PTHREADS
    thread.join();
#endif
    state->complete(99);
    EXPECT_EQ(20, first.toCompletableFuture().get());
}

TEST(CompletionStageTest, given_aFailure_when_chaining_then_onlyExceptionallyRuns)
{
    // Arrange
    FailingFunction failing;
    CountingFunction counting;
    MessageLength recover;
    const CompletionStage<int> failed = thenApply(CompletionStage<int>::completedFuture(1), &failing);

    // Action
    const CompletionStage<int> next = thenApply(failed, &counting);
    const CompletionStage<int> recovered = next.exceptionally(&recover);

    // Assert
    EXPECT_THROW(next.toCompletableFuture().get(), ExecutionException);
    EXPECT_EQ(0, counting.getCalls());
    EXPECT_EQ(3, recovered.toCompletableFuture().get());
    EXPECT_EQ(3, recovered.exceptionally(&recover).toCompletableFuture().get());
    EXPECT_THROW(CompletionStage<int>::failedFuture(IllegalStateException("x")).toCompletableFuture().get(),
        ExecutionException);
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
class ThrowingFunction : public Function<int, int> {
  public:
    virtual int
    apply(int value)
    {
        if ( value >= 0 ) {
            throw value;
        }
        return value;
    }
};

TEST(CompletionStageTest, given_anExceptionOfAnyType_when_chaining_then_theStageFails)
{
    // Arrange
    const CompletionStage<int> first = CompletionStage<int>::completedFuture(1);
    ThrowingFunction function;

    // Action
    const CompletionStage<int> applied = thenApply(first, &function);

    // Assert
    EXPECT_THROW(applied.toCompletableFuture().get(), ExecutionException);
}
#endif

VITRAL_TEST_MAIN()
