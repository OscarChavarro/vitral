#ifndef __SKETCHPAD_CONSTRAINT_CATALOG__
#define __SKETCHPAD_CONSTRAINT_CATALOG__

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintDescriptor.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntityKind.h"

/**
The table of the types of constraint.
*/
class SketchpadConstraintCatalog {
  public:
    static const SketchpadConstraintDescriptor &get(int type);
    /**
    @param nameRef name (`collinear`) or letter (`L`) of the type
    @return the type, or -1
    */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static int find(const char *nameRef);
    static int getReferenceCount(int type);
    /** @return true if an entity of that kind can be the variable `index` */
    static bool accepts(int type, int index, SketchpadEntityKind::Value kind);
};

#endif
