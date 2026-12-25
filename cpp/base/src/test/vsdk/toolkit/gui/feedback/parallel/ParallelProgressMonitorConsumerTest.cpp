#include <algorithm>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "vsdk/toolkit/gui/feedback/ConsoleCapture.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorConsumer.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.h"

/**
The consumer is run in the thread of the test, with the events already in the
queue, so it never has to wait for them.
*/
TEST(ParallelProgressMonitorConsumerTest, given_eventsOfTwoProducers_when_run_then_theyAreReportedAsOneOperation) {
    // 1. Arrange
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue;
    ParallelProgressMonitorProducer first(&queue);
    ParallelProgressMonitorProducer second(&queue);
    ParallelProgressMonitorConsumer consumer(&queue);
    first.init(40);
    second.init(160);
    for ( int i = 0; i < 25; i++ ) {
        first.update(0, 40, i);
        second.update(0, 160, i);
    }
    first.finish();
    // Events that were still in the queue when the end was announced
    second.update(0, 160, 25);

    // Action
    const std::string output = outputOf([&]() { consumer.run(); });

    // Assert
    const std::string end = " - [100% / Operation finished!] \n";
    EXPECT_TRUE(queue.isEmpty());
    // One for each element, and the one of the percent
    EXPECT_EQ(std::count(output.begin(), output.end(), '.'), 51 + 1);
    EXPECT_NE(output.find(" - [25.00% of 200]\n"), std::string::npos);
    ASSERT_GE(output.size(), end.size());
    EXPECT_EQ(output.substr(output.size() - end.size()), end);
}

/// There is no interruption of threads in C++: the consumer waits for the events
TEST(ParallelProgressMonitorConsumerTest, given_emptyQueue_when_run_then_itWaitsForTheEndOfTheOperation) {
    // 1. Arrange
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue;
    ParallelProgressMonitorConsumer consumer(&queue);
    java::Runnable operation = [&]() {
        ParallelProgressMonitorProducer producer(&queue);
        java::Thread::sleep(1);
        producer.init(1);
        producer.update(0, 1, 1);
        producer.finish();
    };
    java::Thread thread(&operation);

    // Action
    const std::string output = outputOf([&]() {
        thread.start();
        consumer.run();
        thread.join();
    });

    // Assert
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_NE(output.find("Operation finished!"), std::string::npos);
}
