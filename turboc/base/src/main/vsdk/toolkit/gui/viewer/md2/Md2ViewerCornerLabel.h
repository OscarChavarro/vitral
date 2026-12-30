#ifndef __MD2_VIEWER_CORNER_LABEL__
#define __MD2_VIEWER_CORNER_LABEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A text of the HUD of an MD2 viewer attached to a vertex of the selection.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerCornerLabel`. C++
port note: the default constructor (an empty label at the origin) and
`equals` are for the containers.
*/
class Md2ViewerCornerLabel {
private:
    Vector3Dd position;
    String text;
    BOOLEAN emphasized;

public:
    // Only used by ArrayList
    Md2ViewerCornerLabel();
    Md2ViewerCornerLabel(const Vector3Dd &position, const String &text, BOOLEAN emphasized);

    /// The vertex, in the pose being shown
    const Vector3Dd &getPosition() const;

    const String &getText() const;

    /// TRUE for the corner the path names, drawn in red
    BOOLEAN isEmphasized() const;

    BOOLEAN equals(const Md2ViewerCornerLabel &other) const;
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const Md2ViewerCornerLabel &a, const Md2ViewerCornerLabel &b)
{
    return a.equals(b);
}

#endif
