#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.h"
ParallelProgressMonitorProducer::ParallelProgressMonitorProducer(
    ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* queueRef)
    : sharedEventQueueRef(queueRef), processedElements(0), totalElements(0)
{
}

void ParallelProgressMonitorProducer::init(long long totalElementsToProcess)
{
    totalElements = totalElementsToProcess;
    processedElements.set(0);
    sharedEventQueueRef->add(ParallelProgressMonitorEvent(INIT, totalElementsToProcess));
}

void ParallelProgressMonitorProducer::finish()
{
    sharedEventQueueRef->add(ParallelProgressMonitorEvent(FINISH, 0));
}

void ParallelProgressMonitorProducer::begin()
{
}

void ParallelProgressMonitorProducer::end()
{
}

void ParallelProgressMonitorProducer::update(double, double, double)
{
    processedElements.incrementAndGet();
    sharedEventQueueRef->add(ParallelProgressMonitorEvent(PROCESS_NEXT_ELEMENT, 0));
}

double ParallelProgressMonitorProducer::getCurrentPercent()
{
    long long total = totalElements;
    if ( total <= 0 ) {
        return 0;
    }
    return 100.0 * ((double)(processedElements.get())) / ((double)(total));
}

const Class ParallelProgressMonitorProducer::CLASS = { "ParallelProgressMonitorProducer", &ProgressMonitor::CLASS };

const Class *
ParallelProgressMonitorProducer::getClass() const
{
    return &CLASS;
}
