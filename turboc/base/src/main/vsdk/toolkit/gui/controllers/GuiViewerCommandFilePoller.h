#ifndef __GUI_VIEWER_CMD_FILE_POLLER__
#define __GUI_VIEWER_CMD_FILE_POLLER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class GuiViewerCommandQueue;

/**
Reads the `GuiViewerCommand` lines a host appends to an NDJSON file: each
`poll` reads the complete lines written since the previous one and pushes
their commands into a queue. A last line without its `\n` is still being
written, so it waits for the next poll. It needs no threads nor network, so
it works on every platform of Vitral (DOS has TCP/IP only under Windows for
Workgroups): it is the only transport of the Turbo C++ port.

A missing file has no commands yet. A file shorter than what was already
read was written again from its start, and is read again from it.

C++ port notes: the file is given by its name, and `poll` reports a failure
to read an existing file with `getLastStatus` (Java throws an
`IOException`). The appended bytes are read in small blocks, so a long file
does not need memory of its size.
*/
class GuiViewerCommandFilePoller {
private:
    String fileName;
    long consumedBytes;
    int lastStatus;

public:
    GuiViewerCommandFilePoller(const String &fileName);

    const String &getFileName() const;

    /** The bytes of the file read so far, up to the end of a line */
    long getConsumedBytes() const;

    /**
    @return the `PersistenceStatus` of the last `poll`: `PERSISTENCE_OK`
    unless the file exists and could not be read
    */
    int getLastStatus() const;

    /**
    Pushes into the queue the commands of the complete lines appended to the
    file since the previous poll. Malformed lines are skipped (see
    `GuiViewerCommand::fromJson`).
    @return how many commands were pushed; a failure to read the file stops
    the poll after the lines read before it (see `getLastStatus`)
    */
    /// BORROW: `queueRef`: valid during the call; never deleted here.
    int poll(GuiViewerCommandQueue *queueRef);
};

#endif
