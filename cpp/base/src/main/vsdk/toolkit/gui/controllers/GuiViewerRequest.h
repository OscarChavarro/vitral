#ifndef __GUI_VIEWER_REQUEST__
#define __GUI_VIEWER_REQUEST__

#include "java/lang/String.h"

class GuiViewerListener;

/**
One request of a viewer to its host, the converse of `GuiViewerCommand`, as
it travels between processes: one JSON object per line (NDJSON, UTF-8, `\n`
after it):

    {"request":"unselectAllElementsRequested"}

`fromJson` never throws: a line that is not a JSON object, has no request
or names an unknown request gives null and a warning in `Logger`, so every
port of Vitral behaves the same with a malformed line.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerRequest`. C++
port notes: requests are values; `fromJson` gives a new request, owned by
the caller; and there is no null line (Java's `fromJson(null)` gives null,
as an empty line does here).
*/
class GuiViewerRequest {
private:
    java::String request;

    explicit GuiViewerRequest(const java::String& request);

    static GuiViewerRequest* reject(const java::String& line,
                                    const char* reason);

public:
    /// The name of `GuiViewerListener::unselectAllElementsRequested` in the messages
    static const char* const UNSELECT_ALL_ELEMENTS_REQUESTED;

    /// The request that calls `unselectAllElementsRequested()`
    static GuiViewerRequest unselectAllElementsRequested();

    /// `UNSELECT_ALL_ELEMENTS_REQUESTED`
    const java::String& getRequest() const;

    /// Calls the method of the listener this request names
    void applyTo(GuiViewerListener* listener) const;

    /// The request as a JSON object in one line, without its line end
    java::String toJson() const;

    /**
    @param line one line of NDJSON, with or without its line end
    @return the request of the line (new, owned by the caller), or null
    (with a warning in `Logger`) when it is not a JSON object, has no
    request or names an unknown one
    */
    static GuiViewerRequest* fromJson(const java::String& line);

    bool equals(const GuiViewerRequest& other) const;
    bool operator==(const GuiViewerRequest& other) const;
    java::String toString() const;
};

#endif
