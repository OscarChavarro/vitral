#ifndef __GUI_VIEWER_REQUEST__
#define __GUI_VIEWER_REQUEST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class GuiViewerListener;

/**
One request of a viewer to the `GuiViewerListener` of its host, as it travels
between processes: one JSON object per line (NDJSON, UTF-8, `\n` after it),
the converse of `GuiViewerCommand`:

<pre>
{"request":"unselectAllElementsRequested"}
{"request":"selectElementRequested","elementName":"wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]","type":"Vector2Di"}
</pre>

`fromJson` never fails with an exception: a line that is not a JSON object,
has no textual request, names an unknown request or lacks a field gives NULL
and a warning in `Logger`, so every port of Vitral behaves the same with a
malformed line.

C++ port notes: requests are values (copied); the element name and the type
of `UNSELECT_ALL_ELEMENTS_REQUESTED` are empty texts (null in Java), and
`fromJson` returns a new request owned by the caller.
*/
class GuiViewerRequest {
private:
    String request;
    String elementName;
    String type;

    /// BORROW: `requestRef`: valid during the call; never deleted here.
    GuiViewerRequest(const char *requestRef, const String &elementName, const String &type);
    /// BORROW: `reasonRef`: valid during the call; never deleted here.
    /// BORROW (return): always null.
    static GuiViewerRequest *reject(const String &line, const char *reasonRef);

public:
    /** The name of `GuiViewerListener::unselectAllElementsRequested` in the messages */
    /// BORROW: string constant; never deleted.
    static const char *const UNSELECT_ALL_ELEMENTS_REQUESTED;
    /** The name of `GuiViewerListener::selectElementRequested` in the messages */
    /// BORROW: string constant; never deleted.
    static const char *const SELECT_ELEMENT_REQUESTED;

    /** An `UNSELECT_ALL_ELEMENTS_REQUESTED` request */
    GuiViewerRequest();

    /** The request that calls `unselectAllElementsRequested()` */
    static GuiViewerRequest unselectAllElementsRequested();

    /** The request that calls `selectElementRequested(elementName, type)` */
    static GuiViewerRequest selectElementRequested(const String &elementName, const String &type);

    /** `UNSELECT_ALL_ELEMENTS_REQUESTED` or `SELECT_ELEMENT_REQUESTED` */
    const String &getRequest() const;

    /** The path of the element; empty for `UNSELECT_ALL_ELEMENTS_REQUESTED` */
    const String &getElementName() const;

    /** The type of the element; empty for `UNSELECT_ALL_ELEMENTS_REQUESTED` */
    const String &getType() const;

    /** Calls the method of the listener this request names */
    /// BORROW: `listenerRef`: valid during the call; never deleted here.
    void applyTo(GuiViewerListener *listenerRef) const;

    /** The request as a JSON object in one line, without its line end */
    String toJson() const;

    /**
    @param line one line of NDJSON, with or without its line end
    @return the request of the line (new, owned by the caller), or NULL (with
    a warning in `Logger`) when it is not a JSON object, has no textual
    request, names an unknown request or lacks a field
    */
    /// OWN (return): new object; the caller deletes it.
    static GuiViewerRequest *fromJson(const String &line);

    BOOLEAN equals(const GuiViewerRequest &other) const;

    /** @return the request as `toJson` writes it */
    String toString() const;
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const GuiViewerRequest &a, const GuiViewerRequest &b)
{
    return a.equals(b);
}

#endif
