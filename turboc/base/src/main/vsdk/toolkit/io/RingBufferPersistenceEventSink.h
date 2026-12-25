#ifndef __RING_BUFFER_EVENT_SINK__
#define __RING_BUFFER_EVENT_SINK__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"

/**
The Turbo C++ counterpart of Java's `QueuePersistenceEventSink`: a ring
buffer of a fixed number of `PersistenceEvent`s, allocated once, without
threads (DOS has none). The code that runs the monitored reader takes the
events out with `poll` between its reads, or after them. When the buffer is
full, new events are dropped and counted, as Java's `DROP_NEWEST` policy
does.
*/
class RingBufferPersistenceEventSink : public PersistenceEventSink {
  private:
    /// OWN: deleted in `RingBufferPersistenceEventSink::~RingBufferPersistenceEventSink`.
    PersistenceEvent *events;
    int capacity;
    int first;
    int size;
    long droppedCount;

  public:
    RingBufferPersistenceEventSink(int capacity);
    virtual ~RingBufferPersistenceEventSink();

    virtual void accept(const PersistenceEvent &event);
    /// The oldest event; FALSE when the buffer is empty
    /// BORROW: `eventRef`: valid during the call; never deleted here.
    BOOLEAN poll(PersistenceEvent *eventRef);
    BOOLEAN isEmpty() const;
    int getSize() const;
    int getCapacity() const;
    /// The events dropped because the buffer was full
    long getDroppedCount() const;
};

#endif
