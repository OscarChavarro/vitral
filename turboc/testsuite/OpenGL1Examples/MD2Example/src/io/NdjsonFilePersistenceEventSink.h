#ifndef __NDJSON_FILE_EVENT_SINK__
#define __NDJSON_FILE_EVENT_SINK__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"
#include "vsdk/toolkit/io/RingBufferPersistenceEventSink.h"

/**
Writes the events of a `MonitoredPersistenceElement` to a file, one JSON
object per line (`doc/persistenceEventFormat.md`).

The events wait in a `RingBufferPersistenceEventSink`, which is written to
the file each time it fills up and when the sink is closed, so none is
dropped.

C++ port note: the counterpart of the `QueuePersistenceEventSink` and
`SocketPersistenceEventReporter` over a `FileOutputStream` of Java's
`Md2MeshExample`, without a thread: the events are written by the thread
that reads the model.
*/
class NdjsonFilePersistenceEventSink : public PersistenceEventSink {
private:
    enum { CAPACITY = 4096 };
    FILE *out;
    RingBufferPersistenceEventSink buffer;
    long writtenCount;

    void drain();

    NdjsonFilePersistenceEventSink(const NdjsonFilePersistenceEventSink &other);
    NdjsonFilePersistenceEventSink &operator=(const NdjsonFilePersistenceEventSink &other);

public:
    NdjsonFilePersistenceEventSink();
    virtual ~NdjsonFilePersistenceEventSink();

    /**
    @param fileName the file, created again
    @return FALSE when it cannot be created
    */
    BOOLEAN open(const char *fileName);

    virtual void accept(const PersistenceEvent &event);

    /** Writes the events that wait and closes the file */
    void close();

    /** @return the events written to the file */
    long getWrittenCount() const;
};

#endif
