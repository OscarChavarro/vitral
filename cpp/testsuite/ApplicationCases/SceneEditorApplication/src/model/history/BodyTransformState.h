#ifndef __BODY_TRANSFORM_STATE__
#define __BODY_TRANSFORM_STATE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "model/history/EntityTransformState.h"

class SimpleBody;

/**
Position, orientation and scale of a body, or its affine placement when it
has a shear (see `BodyPlacement`). Vectors and matrices of vitral are
immutable values, so they are kept by copy.
*/
class BodyTransformState : public EntityTransformState {
private:
    SimpleBody* body;
    Vector3Dd position;
    Matrix4x4d rotation;
    Vector3Dd scale;
    bool affine;
    Matrix4x4d forward;
    Matrix4x4d inverse;

    explicit BodyTransformState(SimpleBody* body);

public:
    /**
    @param body body whose placement is captured
    @return the current placement of the body, owned by the caller
    */
    static BodyTransformState* capture(SimpleBody* body);

    virtual Entity* getEntity() const override;
    virtual void restore() const override;
    virtual bool isSameState(const EntityTransformState* other) const override;
    virtual EntityTransformState* clone() const override;
};

#endif
