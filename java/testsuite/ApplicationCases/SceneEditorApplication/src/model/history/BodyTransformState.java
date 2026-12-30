package model.history;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.scene.SimpleBody;
import model.BodyPlacement;

/**
Position, orientation and scale of a body, or its affine placement when it
has a shear (see `BodyPlacement`). Vectors and matrices of vitral are
immutable, so they are kept without copying them.
*/
public final class BodyTransformState implements EntityTransformState
{
    private final SimpleBody body;
    private final Vector3Dd position;
    private final Matrix4x4d rotation;
    private final Vector3Dd scale;
    private final boolean affine;
    private final Matrix4x4d forward;
    private final Matrix4x4d inverse;

    private BodyTransformState(SimpleBody body)
    {
        this.body = body;
        this.position = body.getPosition();
        this.rotation = BodyPlacement.editableRotation(body);
        this.scale = BodyPlacement.editableScale(body);
        this.affine = !BodyPlacement.isEditable(body);
        Matrix4x4d[] forwardOut = {new Matrix4x4d()};
        Matrix4x4d[] inverseOut = {new Matrix4x4d()};
        if ( affine ) {
            body.queryAffinePlacement(forwardOut, inverseOut);
        }
        this.forward = forwardOut[0];
        this.inverse = inverseOut[0];
    }

    /**
    @param body body whose placement is captured
    @return the current placement of the body
    */
    public static BodyTransformState capture(SimpleBody body)
    {
        return new BodyTransformState(body);
    }

    @Override
    public Entity getEntity()
    {
        return body;
    }

    @Override
    public void restore()
    {
        if ( affine ) {
            body.setAffinePlacement(forward, inverse);
            return;
        }
        if ( !BodyPlacement.isEditable(body) ) {
            body.resetAffinePlacement();
        }
        body.setScale(scale);
        if ( rotation != null ) {
            // The inverse rotation is derived from this one
            body.setRotation(rotation);
        }
        body.setPosition(position);
    }

    @Override
    public boolean isSameState(EntityTransformState other)
    {
        if ( !(other instanceof BodyTransformState state) ) {
            return false;
        }
        if ( state.affine || affine ) {
            return state.body == body && state.affine == affine &&
                state.forward.equals(forward) && state.inverse.equals(inverse);
        }
        return state.body == body &&
            equal(state.position, position) &&
            equal(state.rotation, rotation) &&
            equal(state.scale, scale);
    }

    private static boolean equal(Object a, Object b)
    {
        return a == null ? b == null : a.equals(b);
    }
}
