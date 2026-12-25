#ifndef __PARALLEL_PROGRESS_MONITOR_PRODUCER__
#define __PARALLEL_PROGRESS_MONITOR_PRODUCER__

#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
class ParallelProgressMonitorProducer : public ProgressMonitor {
private:
    /// BORROW: event queue of the caller, shared with the consumer; must outlive this producer;
    /// never deleted here.
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef;
    java::AtomicLong processedElements;
    volatile long long totalElements;

public:
    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef` (see its owner);
    /// never deleted here.
    explicit ParallelProgressMonitorProducer(
        java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef);
    virtual ~ParallelProgressMonitorProducer() override {}

    void init(long long totalElementsToProcess);
    void finish();

    virtual void begin() override;
    virtual void end() override;
    virtual void update(double minimumValue, double maximumValue, double currentValue) override;
    virtual double getCurrentPercent() override;
};

#endif
