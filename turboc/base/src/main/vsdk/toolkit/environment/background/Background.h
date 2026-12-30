#ifndef __BACKGROUND__
#define __BACKGROUND__

#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Background : public Entity {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~Background() {}
    virtual ColorRgb colorInDireccion(const Vector3Dd& d) = 0;
};

#endif
