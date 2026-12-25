#ifndef __MD2_VIEWER_ELEMENT_PATH__
#define __MD2_VIEWER_ELEMENT_PATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Md2Mesh;
class Md2ViewerSelection;

/**
The element paths an MD2 viewer understands (see `GuiViewerController`):

| Path (prefix)                                                                      | Selection |
|------------------------------------------------------------------------------------|---|
| `md2`                                                                              | the whole model (nothing to highlight) |
| `md2.triangles.triangle[k]`, `md2.triangles[k]`                                    | triangle k |
| `md2.triangles.triangle[k].vertexIndices.<any>[j]`, `...texCoordIndices.<any>[j]` | triangle k, corner j |
| `md2.glCommands.glCommand[k]`, `md2.glCommands[k]`                                 | OpenGL command k, in the order of the file |

A path that goes deeper than a triangle or a command selects that triangle or
command; any other path selects nothing.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerElementPath`. C++
port notes: `parse` gives a new selection, owned by the caller. The
segments, a name (a letter or `_`, then letters, digits or `_`) with an
optional `[digits]`, are read by hand instead of with a regular expression
(DOS has none), into a list of names and a list of indices (-1 when a
segment has none). The triangle list is never null here, so a triangle
needs its two rows in it.
*/
class Md2ViewerElementPath {
public:
    /// BORROW: string constant; never deleted.
    static const char *const ROOT;

    /// True for the path of the whole model
    static BOOLEAN isRoot(const String &elementName);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @param meshRef the model, to check the indices
    @return the selection the path names (new, owned by the caller), or NULL
    when it names nothing the viewer can show
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelection *parse(const String &elementName, const String &type,
                                     const Md2Mesh *meshRef);

private:
    Md2ViewerElementPath();

    /// @return FALSE when a segment is not a name with an optional index
    /// BORROW: `outNamesRef`, `outIndicesRef`: valid during the call; never deleted here.
    static BOOLEAN segments(const String &elementName, ArrayList<String> *outNamesRef,
                            ArrayList<int> *outIndicesRef);
    /// The value of the digits; one larger than any index when it overflows
    static int indexOf(const String &digits);
    /**
    The index of `md2.<list>.<element>[k]` or `md2.<list>[k]`, and where the
    segments after it start.
    @return FALSE when the segments do not name an element of the list
    */
    /// BORROW: `listRef`, `elementRef`, `outIndexRef`, `outRestRef`: valid during the call; never
    /// deleted here.
    static BOOLEAN element(const ArrayList<String> &names, const ArrayList<int> &indices,
                           const char *listRef, const char *elementRef, int *outIndexRef,
                           int *outRestRef);
    static int corner(const ArrayList<String> &names, const ArrayList<int> &indices, int rest);
};

#endif
