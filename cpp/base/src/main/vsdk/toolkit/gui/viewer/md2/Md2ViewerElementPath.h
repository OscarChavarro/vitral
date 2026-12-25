#ifndef __MD2_VIEWER_ELEMENT_PATH__
#define __MD2_VIEWER_ELEMENT_PATH__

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
port note: `parse` gives a new selection, owned by the caller.
*/
class Md2ViewerElementPath {
public:
    /// BORROW: string constant; never deleted.
    static const char* const ROOT;

    /// True for the path of the whole model
    static bool isRoot(const java::String& elementName);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @param meshRef the model, to check the indices
    @return the selection the path names (new, owned by the caller), or null
    when it names nothing the viewer can show
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelection* parse(const java::String& elementName,
                                     const java::String& type,
                                     const Md2Mesh* meshRef);

private:
    /// A name and the index after it, -1 when it has none
    class Segment {
    public:
        java::String name;
        int index;

        // Only used by ArrayList
        Segment();
        Segment(const java::String& name, int index);
    };

    /// The index of an element and the segments after it
    class Element {
    public:
        int index;
        java::ArrayList<Segment> rest;

        Element(int index, const java::ArrayList<Segment>& rest);
    };

    Md2ViewerElementPath();

    /// OWN (return): new object; the caller deletes it.
    static Md2ViewerSelection* selection(int index,
                                         const java::String& elementName,
                                         const java::String& type);
    /// @return false when a segment is not a name with an optional index
    /// BORROW: `outSegmentsRef`: valid during the call; never deleted here.
    static bool segments(const java::String& elementName,
                         java::ArrayList<Segment>* outSegmentsRef);
    static int indexOf(const java::String& digits);
    /// @return a new element (owned by the caller), or null
    /// BORROW: `listRef`, `elementRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Element* element(const java::ArrayList<Segment>& segments,
                            const char* listRef, const char* elementRef);
    static int corner(const java::ArrayList<Segment>& rest);
    static java::ArrayList<Segment> subList(
        const java::ArrayList<Segment>& segments, long from);
};

#endif
