
#include "java/lang/Thread.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorConsumer.h"
ParallelProgressMonitorConsumer::ParallelProgressMonitorConsumer(
    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent>* queueRef)
    : concreteProgressMonitor(),
      sharedEventQueueRef(queueRef),
      stillProcessingEvents(true),
      totalElementsToProcess(0),
      currentProcessedElements(0)
{
}

void ParallelProgressMonitorConsumer::run()
{
    concreteProgressMonitor.begin();
    while ( stillProcessingEvents || !sharedEventQueueRef->isEmpty() ) {
        ParallelProgressMonitorEvent nextEvent(FINISH, 0);
        bool hasEvent = sharedEventQueueRef->poll(&nextEvent);

        if ( !hasEvent ) {
            java::Thread::sleep(50);
            continue;
        }

        switch (nextEvent.getCommandType()) {
            case INIT:
                totalElementsToProcess += nextEvent.getNumberOfElementsToProcess();
                break;
            case PROCESS_NEXT_ELEMENT:
                currentProcessedElements++;
                concreteProgressMonitor.update(0, totalElementsToProcess, currentProcessedElements);
                break;
            case FINISH:
                stillProcessingEvents = false;
                break;
            default:
                break;
        }
    }
    concreteProgressMonitor.end();
}
