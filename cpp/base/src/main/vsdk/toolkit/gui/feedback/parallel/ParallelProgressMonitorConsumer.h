#ifndef __PARALLEL_PROGRESS_MONITOR_CONSUMER__
#define __PARALLEL_PROGRESS_MONITOR_CONSUMER__

#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
class ParallelProgressMonitorConsumer {
private:
    ProgressMonitorConsoleLongFormat concreteProgressMonitor;
    /// BORROW: event queue of the caller, shared with the producers; must outlive this consumer;
    /// never deleted here.
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef;
    bool stillProcessingEvents;
    long long totalElementsToProcess;
    long long currentProcessedElements;

public:
    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef` (see its owner);
    /// never deleted here.
    explicit ParallelProgressMonitorConsumer(
        java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef);
    virtual ~ParallelProgressMonitorConsumer() {}

    void run();
};

#endif
