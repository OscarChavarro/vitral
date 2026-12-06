#include "vsdk/toolkit/io/RingBufferPersistenceEventSink.h"

RingBufferPersistenceEventSink::RingBufferPersistenceEventSink(int capacity):
    events(NULL), capacity(capacity > 0 ? capacity : 1), first(0), size(0), droppedCount(0)
{
    events = new PersistenceEvent[this->capacity];
}

RingBufferPersistenceEventSink::~RingBufferPersistenceEventSink()
{
    delete [] events;
}

void
RingBufferPersistenceEventSink::accept(const PersistenceEvent &event)
{
    if ( size == capacity ) {
        droppedCount++;
        return;
    }
    events[(first + size) % capacity] = event;
    size++;
}

BOOLEAN
RingBufferPersistenceEventSink::poll(PersistenceEvent *event)
{
    if ( size == 0 || event == NULL ) {
        return FALSE;
    }
    *event = events[first];
    first = (first + 1) % capacity;
    size--;
    return TRUE;
}

BOOLEAN
RingBufferPersistenceEventSink::isEmpty() const
{
    return size == 0 ? TRUE : FALSE;
}

int
RingBufferPersistenceEventSink::getSize() const
{
    return size;
}

int
RingBufferPersistenceEventSink::getCapacity() const
{
    return capacity;
}

long
RingBufferPersistenceEventSink::getDroppedCount() const
{
    return droppedCount;
}
