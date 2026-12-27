#ifndef __SKETCHPAD_SOLID_PROBLEM__
#define __SKETCHPAD_SOLID_PROBLEM__

/**
Why a set of faces is not a solid, or not one that an algorithm accepts.
*/
class SketchpadSolidProblem {
  public:
    enum Value {
        NONE = 0,
        /** An id is not of the kind that was expected */
        UNKNOWN_ENTITY,
        /** Less than three points, or no area */
        DEGENERATE_FACE,
        NON_PLANAR_FACE,
        /** An edge with only one face: the boundary is not closed */
        OPEN_LOOP,
        /** An edge with more than two faces */
        NON_MANIFOLD_EDGE,
        /** The faces around a point make more than one fan */
        NON_MANIFOLD_VERTEX,
        /** Two neighbour faces turn in opposite senses */
        INCONSISTENT_ORIENTATION,
        /** The faces agree, but they look to the inside */
        INWARD_ORIENTATION,
        SELF_INTERSECTION,
        /** Only for Roberts' method, that needs convex modules */
        NOT_CONVEX,
        COUNT
    };

    static const char *getName(Value value)
    {
        static const char *const NAMES[] = {"none", "unknown_entity", "degenerate_face", "non_planar_face",
            "open_loop", "non_manifold_edge", "non_manifold_vertex", "inconsistent_orientation",
            "inward_orientation", "self_intersection", "not_convex"};
        return NAMES[value];
    }
};

#endif
