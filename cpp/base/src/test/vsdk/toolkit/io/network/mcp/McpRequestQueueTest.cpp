#include <gtest/gtest.h>

#include "java/lang/Runnable.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/io/network/mcp/McpRequestQueue.h"
#include "McpTestTools.h"

using jackson::databind::JsonNode;

namespace {

JsonNode twoNumbers(double a, double b)
{
    JsonNode arguments = JsonNode::newObject();
    arguments.put("a", JsonNode::newNumber(a));
    arguments.put("b", JsonNode::newNumber(b));
    return arguments;
}

java::String textOf(const McpToolResult &result)
{
    return result.getContent().path(0L).path("text").asText();
}

/// A tool that runs a task of the test
class TaskTool : public McpTool {
private:
    java::Runnable &task;

public:
    explicit TaskTool(java::Runnable &task) : McpTool("task", "", "", false, false), task(task) {}
    McpToolResult call(const JsonNode &) override
    {
        task.run();
        return McpToolResult::text("done");
    }
};

}

TEST(McpRequestQueueTest, given_callsOfSeveralThreads_when_processed_then_theToolRunsInTheMainThread)
{
    // 1. Arrange
    const int THREADS = 8;
    const int CALLS = 20;
    McpAddTestTool tool;
    McpRequestQueue queue(30000);
    double sums[THREADS] = {};
    java::ArrayList<java::Runnable *> tasks;
    java::ArrayList<java::Thread *> threads;
    for ( int i = 0; i < THREADS; i++ ) {
        tasks.add(new java::Runnable([&, i]() {
            for ( int j = 0; j < CALLS; j++ ) {
                sums[i] += queue.call(&tool, twoNumbers(i, 1)).getStructuredContent().path("sum").asDouble();
            }
        }));
        threads.add(new java::Thread(tasks.get(i)));
        threads.get(i)->start();
    }

    // Action
    int count = 0;
    while ( count < THREADS * CALLS && queue.waitForPending(30000) ) {
        count += queue.processPending();
    }

    // Assert
    for ( int i = 0; i < THREADS; i++ ) {
        threads.get(i)->join();
        delete threads.get(i);
        delete tasks.get(i);
        EXPECT_DOUBLE_EQ(CALLS * (i + 1.0), sums[i]);
    }
    EXPECT_EQ(THREADS * CALLS, count);
    EXPECT_EQ(THREADS * CALLS, tool.getCalls());
    EXPECT_TRUE(pthread_equal(pthread_self(), tool.getLastThread()));
}

TEST(McpRequestQueueTest, given_aBusyApplication_when_theTimeEnds_then_theToolIsNeverExecuted)
{
    // 1. Arrange
    McpAddTestTool tool;
    McpRequestQueue queue(30);

    // Action: nobody processes the queue
    const McpToolResult result = queue.call(&tool, twoNumbers(1, 1));

    // Assert
    EXPECT_TRUE(result.isError());
    EXPECT_TRUE(textOf(result).contains("was not executed"));
    EXPECT_EQ(0, queue.processPending());
    EXPECT_EQ(0, tool.getCalls());
}

TEST(McpRequestQueueTest, given_aLongTool_when_theTimeEnds_then_theAnswerSaysThatItStarted)
{
    // 1. Arrange
    McpRequestQueue queue(200);
    McpToolResult result;
    java::Thread *threadRef = nullptr;
    // The tool ends after its caller
    java::Runnable longTask = [&]() { threadRef->join(); };
    TaskTool tool(longTask);
    java::Runnable client = [&]() { result = queue.call(&tool, JsonNode::newObject()); };
    java::Thread thread(&client);
    threadRef = &thread;
    thread.start();

    // Action
    int count = 0;
    if ( queue.waitForPending(10000) ) {
        count = queue.processPending();
    }
    thread.join();

    // Assert: a machine with a lot of work may not start it in time
    EXPECT_TRUE(result.isError());
    if ( count == 1 ) {
        EXPECT_TRUE(textOf(result).contains("started"));
    }
}

TEST(McpRequestQueueTest, given_waitingCalls_when_theQueueCloses_then_theyEndWithoutRunning)
{
    // 1. Arrange
    McpAddTestTool tool;
    McpRequestQueue queue(60000);
    McpToolResult result;
    java::Runnable client = [&]() { result = queue.call(&tool, twoNumbers(1, 1)); };
    java::Thread thread(&client);
    thread.start();
    ASSERT_TRUE(queue.waitForPending(30000));

    // Action
    queue.close();
    thread.join();

    // Assert
    EXPECT_TRUE(result.isError());
    EXPECT_TRUE(queue.call(&tool, twoNumbers(1, 1)).isError());
    EXPECT_FALSE(queue.waitForPending(10000));
    EXPECT_EQ(0, queue.processPending());
    EXPECT_EQ(0, tool.getCalls());
}

TEST(McpRequestQueueTest, given_aFullQueue_when_aCallArrives_then_itIsRefused)
{
    McpAddTestTool tool;
    McpRequestQueue queue(60000, 0);
    EXPECT_TRUE(textOf(queue.call(&tool, twoNumbers(1, 1))).contains("Too many calls"));
}

/// A tool may open a dialog, with its own loop of events
TEST(McpRequestQueueTest, given_aToolThatProcessesTheQueue_when_itRuns_then_noOtherToolRunsInside)
{
    // 1. Arrange
    McpRequestQueue queue(30000);
    int inside = -1;
    java::Runnable nested = [&]() { inside = queue.processPending(); };
    TaskTool tool(nested);
    int wakeUps = 0;
    java::Runnable wakeUp = [&]() { wakeUps++; };
    queue.setWakeUp(&wakeUp);
    java::Runnable client = [&]() { queue.call(&tool, JsonNode::newObject()); };
    java::Thread thread(&client);
    thread.start();

    // Action
    ASSERT_TRUE(queue.waitForPending(30000));
    const int count = queue.processPending();
    thread.join();

    // Assert
    EXPECT_EQ(1, count);
    EXPECT_EQ(0, inside);
    EXPECT_EQ(1, wakeUps);
}
