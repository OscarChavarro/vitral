#ifndef __GUI_VIEWER_COMMAND__
#define __GUI_VIEWER_COMMAND__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class GuiViewerController;

/**
One command of a host to a `GuiViewerController`, as it travels between
processes: one JSON object per line (NDJSON, UTF-8, `\n` after it), with its
fields in this order:

<pre>
{"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}
{"command":"unselectAllElements"}
</pre>

`fromJson` never fails with an exception: a line that is not a JSON object,
an unknown command or a missing field give NULL and a warning in `Logger`,
so every port of Vitral behaves the same with a malformed line.

C++ port notes: commands are values (copied, as the queue keeps them); the
element name and the type of `UNSELECT_ALL_ELEMENTS` are empty texts (null
in Java), and `fromJson` returns a new command owned by the caller.
*/
class GuiViewerCommand {
private:
    String command;
    String elementName;
    String type;

    /// BORROW: `commandRef`: valid during the call; never deleted here.
    GuiViewerCommand(const char *commandRef, const String &elementName, const String &type);
    /// BORROW: `reasonRef`: valid during the call; never deleted here.
    /// BORROW (return): always null.
    static GuiViewerCommand *reject(const String &line, const char *reasonRef);

public:
    /** The name of `GuiViewerController::selectElement` in the messages */
    /// BORROW: string constant; never deleted.
    static const char *const SELECT_ELEMENT;
    /** The name of `GuiViewerController::unselectAllElements` in the messages */
    /// BORROW: string constant; never deleted.
    static const char *const UNSELECT_ALL_ELEMENTS;

    /** An `UNSELECT_ALL_ELEMENTS` command */
    GuiViewerCommand();

    /** The command that calls `selectElement(elementName, type)` */
    static GuiViewerCommand selectElement(const String &elementName, const String &type);

    /** The command that calls `unselectAllElements()` */
    static GuiViewerCommand unselectAllElements();

    /** `SELECT_ELEMENT` or `UNSELECT_ALL_ELEMENTS` */
    const String &getCommand() const;

    /** The path of the element; empty for `UNSELECT_ALL_ELEMENTS` */
    const String &getElementName() const;

    /** The type of the element; empty for `UNSELECT_ALL_ELEMENTS` */
    const String &getType() const;

    /** Calls the method of the controller this command names */
    /// BORROW: `controllerRef`: valid during the call; never deleted here.
    void applyTo(GuiViewerController *controllerRef) const;

    /** The command as a JSON object in one line, without its line end */
    String toJson() const;

    /**
    @param line one line of NDJSON, with or without its line end
    @return the command of the line (new, owned by the caller), or NULL (with
    a warning in `Logger`) when it is not a JSON object, names an unknown
    command or lacks a field
    */
    /// OWN (return): new object; the caller deletes it.
    static GuiViewerCommand *fromJson(const String &line);

    /**
    Appends a text to a JSON line, between quotes and with its escapes. It is
    for this class and `GuiViewerRequest` (Java: package access)
    */
    static void appendText(String &json, const String &text);

    BOOLEAN equals(const GuiViewerCommand &other) const;

    /** @return the command as `toJson` writes it */
    String toString() const;
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const GuiViewerCommand &a, const GuiViewerCommand &b)
{
    return a.equals(b);
}

#endif
