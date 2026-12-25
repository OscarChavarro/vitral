#ifndef __PRLLL_PRGRSS_MNTR_PRDCR__
#define __PRLLL_PRGRSS_MNTR_PRDCR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
class ParallelProgressMonitorProducer : public ProgressMonitor {
private:
    /// BORROW: event queue of the caller, shared with the consumer; must outlive this producer;
    /// never deleted here.
    ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef;
    AtomicLong processedElements;
    volatile long long totalElements;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef` (see its owner);
    /// never deleted here.
    explicit ParallelProgressMonitorProducer(
        ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* sharedEventQueueRef);
    virtual ~ParallelProgressMonitorProducer() {}

    void init(long long totalElementsToProcess);
    void finish();

    virtual void begin();
    virtual void end();
    virtual void update(double minimumValue, double maximumValue, double currentValue);
    virtual double getCurrentPercent();
};

#endif
