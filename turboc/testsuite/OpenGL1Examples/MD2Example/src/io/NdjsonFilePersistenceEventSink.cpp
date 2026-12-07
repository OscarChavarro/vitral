#include <stddef.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceEvent.h"
#include "io/NdjsonFilePersistenceEventSink.h"

NdjsonFilePersistenceEventSink::NdjsonFilePersistenceEventSink():
    out(NULL), buffer(CAPACITY), writtenCount(0)
{
}

NdjsonFilePersistenceEventSink::~NdjsonFilePersistenceEventSink()
{
    close();
}

BOOLEAN
NdjsonFilePersistenceEventSink::open(const char *fileName)
{
    close();
    out = fopen(fileName, "wb");
    return out != NULL;
}

void
NdjsonFilePersistenceEventSink::accept(const PersistenceEvent &event)
{
    buffer.accept(event);
    if ( buffer.getSize() >= buffer.getCapacity() ) {
        drain();
    }
}

void
NdjsonFilePersistenceEventSink::drain()
{
    PersistenceEvent event;

    while ( buffer.poll(&event) ) {
        if ( out != NULL ) {
            String line = event.toJson();
            fwrite(line.c_str(), 1, (size_t)line.length(), out);
            fputc('\n', out);
            writtenCount++;
        }
    }
}

void
NdjsonFilePersistenceEventSink::close()
{
    drain();
    if ( out != NULL ) {
        fclose(out);
        out = NULL;
    }
}

long
NdjsonFilePersistenceEventSink::getWrittenCount() const
{
    return writtenCount;
}
