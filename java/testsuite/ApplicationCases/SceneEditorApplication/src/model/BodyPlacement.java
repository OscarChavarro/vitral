package model;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.scene.SimpleBody;

/**
The placement of the bodies as the editor edits it. Most bodies are placed
by position, rotation and scale, which the gizmos edit. Some imported bodies
(VRML 97 shapes under a non-uniform scale with a `scaleOrientation`, or
under nested rotated scales) have an arbitrary affine placement, with a
shear, which has no rotation nor scale: the editor moves them, but does not
rotate nor scale them.
*/
public final class BodyPlacement
{
    /** Relative tolerance of the orthogonality of the axes of a placement */
    private static final double ORTHOGONALITY_TOLERANCE = 1.0e-9;

    private BodyPlacement()
    {
    }

    /**
    @return true when the body has a rotation and a scale to edit
    */
    public static boolean isEditable(SimpleBody body)
    {
        return body.supportsDecomposedPlacement();
    }

    /**
    Gives position, rotation and scale to a body with an affine placement
    whose axes are orthogonal and keep their orientation (a rotation of
    axis-aligned scales), so the editor can rotate and scale it.
    @return true when the body has (now) a rotation and a scale
    */
    public static boolean decomposeIfPossible(SimpleBody body)
    {
        if ( isEditable(body) ) {
            return true;
        }
        Matrix4x4d forward = body.getAffinePlacement();
        Vector3Dd[] axes = new Vector3Dd[3];
        double[] scales = new double[3];
        for ( int j = 0; j < 3; j++ ) {
            axes[j] = new Vector3Dd(forward.get(0, j), forward.get(1, j), forward.get(2, j));
            scales[j] = axes[j].length();
            if ( scales[j] <= VSDK.EPSILON ) {
                return false;
            }
        }
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = i + 1; j < 3; j++ ) {
                if ( Math.abs(axes[i].dotProduct(axes[j])) >
                     ORTHOGONALITY_TOLERANCE * scales[i] * scales[j] ) {
                    return false;
                }
            }
        }
        if ( forward.withoutTranslation().determinant() <= 0.0 ) {
            // A mirror: no rotation with positive scales gives it
            return false;
        }
        Matrix4x4d rotation = new Matrix4x4d();
        for ( int j = 0; j < 3; j++ ) {
            rotation = rotation.withVal(0, j, axes[j].x() / scales[j]);
            rotation = rotation.withVal(1, j, axes[j].y() / scales[j]);
            rotation = rotation.withVal(2, j, axes[j].z() / scales[j]);
        }
        Vector3Dd position = forward.extractTranslation();
        body.resetAffinePlacement();
        body.setScale(new Vector3Dd(scales[0], scales[1], scales[2]));
        body.setRotation(rotation);
        body.setPosition(position);
        return true;
    }

    /**
    @return the rotation of the body; the identity when it has none
    */
    public static Matrix4x4d editableRotation(SimpleBody body)
    {
        return isEditable(body) ? body.getRotation() : new Matrix4x4d();
    }

    /**
    @return the scale of the body; (1, 1, 1) when it has none
    */
    public static Vector3Dd editableScale(SimpleBody body)
    {
        return isEditable(body) ? body.getScale() : new Vector3Dd(1, 1, 1);
    }

    /**
    Gives `to` the placement of `from`, decomposed or affine
    */
    public static void copy(SimpleBody from, SimpleBody to)
    {
        if ( isEditable(from) ) {
            if ( !isEditable(to) ) {
                to.resetAffinePlacement();
            }
            to.setPosition(from.getPosition());
            to.setRotation(from.getRotation());
            to.setScale(from.getScale());
            return;
        }
        Matrix4x4d[] forward = {new Matrix4x4d()};
        Matrix4x4d[] inverse = {new Matrix4x4d()};
        from.queryAffinePlacement(forward, inverse);
        to.setAffinePlacement(forward[0], inverse[0]);
    }
}
