#ifndef __PRLLL_PRGRSS_MNTR_CNSMR__
#define __PRLLL_PRGRSS_MNTR_CNSMR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
class ParallelProgressMonitorConsumer {
private:
    ProgressMonitorConsoleLongFormat concreteProgressMonitor;
    /// BORROW: event queue of the caller, shared with the producers; must outlive this consumer;
    /// never deleted here.
    ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef;
    BOOLEAN stillProcessingEvents;
    long long totalElementsToProcess;
    long long currentProcessedElements;

public:
    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef` (see its owner);
    /// never deleted here.
    explicit ParallelProgressMonitorConsumer(
        ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef);
    virtual ~ParallelProgressMonitorConsumer() {}

    void run();
};

#endif
