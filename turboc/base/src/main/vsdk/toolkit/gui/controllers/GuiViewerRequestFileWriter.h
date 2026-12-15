#ifndef __GUI_VIEWER_REQ_FILE_WRITER__
#define __GUI_VIEWER_REQ_FILE_WRITER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"

class GuiViewerRequest;

/**
A `GuiViewerListener` that appends each request of its viewer to an NDJSON
file, as a `GuiViewerRequest` line, for a host in another process that reads
the lines it does not know yet (the converse of
`GuiViewerCommandFilePoller`). Each request opens the file to append, writes
its line and closes it, so the host sees whole lines and no file stays open
(as DOS likes it). It needs no threads nor network, so it works on every
platform of Vitral: it is the only transport of the Turbo C++ port.

A request that can not be written is lost, with a warning in `Logger`: the
viewer goes on.

C++ port note: the file is given by its name.
*/
class GuiViewerRequestFileWriter : public GuiViewerListener {
private:
    String fileName;

public:
    explicit GuiViewerRequestFileWriter(const String &fileName);

    const String &getFileName() const;

    /** Appends the line of a request, `toJson()` and `\n`, to the file */
    void write(const GuiViewerRequest &request);

    virtual void unselectAllElementsRequested();

    virtual void selectElementRequested(const String &elementName, const String &type);
};

#endif
