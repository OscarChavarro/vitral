#ifndef __GUI_PERSISTENCE__
#define __GUI_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class Widget;

/**
Reads the Vitral widget GUI model (`etc/gui/english.json` and the other
languages) from its JSON representation, as `GuiPersistence` in the Java
and TypeScript ports: its commands (with their icons, relative to the
global data path), variables, menubar, popup menus (the submenus of both
are registered as popups too), button groups, dialogs and messages.

C++ port note: the JSON is read with the emulation of Jackson's
`ObjectMapper` (`jackson/databind`). When a part fails, the elements read
so far are released.

turboc port note: it does not throw (Turbo C++ 3.0 has no exceptions). The
errors that Java throws are reported to the `Logger`, and the import gives
null.
*/
class GuiPersistence : public FilePersistenceElement {
public:
    /**
    Imports the Vitral widget GUI model from the modern JSON representation.

    The public method name is preserved because older applications already
    call this entry point; only the on-disk format changed from Aquynza .gui
    text to JSON.

    @param sourceRef JSON definition (not closed)
    @param globalDataPath folder the paths of the icons are relative to
    @return a new context, owned by the caller; or null (Java throws) if the
    source is not JSON (`JsonProcessingException`), a part lacks its
    required name or id (`ExceptionWidgetBadName`), a boolean variable has a
    range (`UnsupportedOperationException`, as its range is fixed), or there
    is no memory for it
    */
    /// BORROW: `sourceRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it, and with it all its parts.
    static Widget* importAquynzaGui(InputStream* sourceRef,
                                    const String& globalDataPath);

private:
    GuiPersistence();
};

#endif
