#ifndef __MATERIAL__
#define __MATERIAL__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Material {
  public:
    virtual ~Material() {}

    /// OWN (return): new object; the caller deletes it.
    virtual Material *copy() const = 0;
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *translate(Vector3Dd *vectorRef) = 0;
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *rotate(Vector3Dd *vectorRef) = 0;
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *scale(Vector3Dd *vectorRef) = 0;
};

#endif
