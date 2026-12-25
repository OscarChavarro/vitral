#include <gtest/gtest.h>
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.h"

TEST(ParallelProgressMonitorProducerTest, given_operation_when_reported_then_queueHasItsEventsInOrder) {
    // 1. Arrange
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue;
    ParallelProgressMonitorProducer producer(&queue);
    ParallelProgressMonitorEvent first;
    ParallelProgressMonitorEvent second;
    ParallelProgressMonitorEvent third;

    // Action
    producer.init(4);
    producer.begin();
    producer.update(0, 4, 1);
    producer.end();
    producer.finish();

    // Assert
    ASSERT_TRUE(queue.poll(&first));
    ASSERT_TRUE(queue.poll(&second));
    ASSERT_TRUE(queue.poll(&third));
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(first.getCommandType(), INIT);
    EXPECT_EQ(first.getNumberOfElementsToProcess(), 4);
    EXPECT_EQ(second.getCommandType(), PROCESS_NEXT_ELEMENT);
    EXPECT_EQ(third.getCommandType(), FINISH);
}

TEST(ParallelProgressMonitorProducerTest, given_updatesInAnyOrder_when_getCurrentPercent_then_elementsAreCounted) {
    // 1. Arrange
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue;
    ParallelProgressMonitorProducer producer(&queue);
    const double beforeInit = producer.getCurrentPercent();

    // Action
    producer.init(4);
    producer.update(0, 4, 4);
    producer.update(0, 4, 1);
    producer.update(0, 4, 2);
    const double afterThree = producer.getCurrentPercent();
    producer.init(8);
    const double afterNewInit = producer.getCurrentPercent();

    // Assert
    EXPECT_EQ(beforeInit, 0);
    EXPECT_EQ(afterThree, 75.0);
    EXPECT_EQ(afterNewInit, 0);
}
