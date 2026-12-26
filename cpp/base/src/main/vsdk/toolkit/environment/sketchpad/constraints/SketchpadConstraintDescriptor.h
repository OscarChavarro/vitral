#ifndef __SKETCHPAD_CONSTRAINT_DESCRIPTOR__
#define __SKETCHPAD_CONSTRAINT_DESCRIPTOR__

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintType.h"

/**
What the program knows of a type of constraint. An entry of the table of
`SketchpadConstraintCatalog`.

`rolesRef` has a letter for each variable, in order: `p` a point or the position
of a 4-thing, `h` a point only, `i` an instance, `4` a 4-thing, `s` a scalar,
`q` a 3D point, `j` a 3D instance.
*/
struct SketchpadConstraintDescriptor {
    SketchpadConstraintType::Value type;
    /// Name for files and tools
    /// BORROW: string constant; never deleted.
    const char *nameRef;
    /// Octal code of the thesis, 0 for the 3D ones
    int code;
    char glyph;
    /// BORROW: string constant; never deleted.
    const char *rolesRef;
    /// Bit of each variable that the solver never changes
    int referenceOnlyMask;
    int degreesOfFreedom;
    int residualCount;
    int variationCount;
    /// Meaning of the variations, separated by commas
    /// BORROW: string constant; never deleted.
    const char *variationsRef;
    /// BORROW: string constant; never deleted.
    const char *descriptionRef;
};

#endif
