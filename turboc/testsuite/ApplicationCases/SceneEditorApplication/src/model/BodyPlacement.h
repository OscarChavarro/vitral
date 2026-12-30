#ifndef __BODY_PLACEMENT__
#define __BODY_PLACEMENT__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class SimpleBody;

/**
The placement of the bodies as the editor edits it. Most bodies are placed
by position, rotation and scale, which the gizmos edit. Some imported bodies
(VRML 97 shapes under a non-uniform scale with a `scaleOrientation`, or
under nested rotated scales) have an arbitrary affine placement, with a
shear, which has no rotation nor scale: the editor moves them, but does not
rotate nor scale them.
*/
class BodyPlacement {
private:
    /// Relative tolerance of the orthogonality of the axes of a placement
    static const double ORTHOGONALITY_TOLERANCE;

    BodyPlacement();

public:
    /// @return true when the body has a rotation and a scale to edit
    static BOOLEAN isEditable(const SimpleBody* body);

    /**
    Gives position, rotation and scale to a body with an affine placement
    whose axes are orthogonal and keep their orientation (a rotation of
    axis-aligned scales), so the editor can rotate and scale it.
    @return true when the body has (now) a rotation and a scale
    */
    static BOOLEAN decomposeIfPossible(SimpleBody* body);

    /// @return the rotation of the body; the identity when it has none
    static Matrix4x4d editableRotation(const SimpleBody* body);

    /// @return the scale of the body; (1, 1, 1) when it has none
    static Vector3Dd editableScale(const SimpleBody* body);

    /// Gives `to` the placement of `from`, decomposed or affine
    static void copy(const SimpleBody* from, SimpleBody* to);
};

#endif
