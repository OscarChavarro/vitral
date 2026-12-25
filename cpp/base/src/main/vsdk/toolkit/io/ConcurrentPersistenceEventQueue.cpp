#include "vsdk/toolkit/io/ConcurrentPersistenceEventQueue.h"

ConcurrentPersistenceEventQueue::ConcurrentPersistenceEventQueue()
{
}

ConcurrentPersistenceEventQueue::~ConcurrentPersistenceEventQueue()
{
}

void
ConcurrentPersistenceEventQueue::accept(const PersistenceEvent &event)
{
    queue.add(event);
}

bool
ConcurrentPersistenceEventQueue::poll(PersistenceEvent *eventRef)
{
    return queue.poll(eventRef);
}

bool
ConcurrentPersistenceEventQueue::isEmpty() const
{
    return queue.isEmpty();
}

int
ConcurrentPersistenceEventQueue::drainAsNdjson(java::String *linesRef)
{
    PersistenceEvent event;
    int count = 0;

    while ( queue.poll(&event) ) {
        if ( linesRef != nullptr ) {
            *linesRef += event.toJson();
            *linesRef += '\n';
        }
        count++;
    }
    return count;
}
