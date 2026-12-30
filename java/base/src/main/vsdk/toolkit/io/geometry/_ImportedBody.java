package vsdk.toolkit.io.geometry;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;

/**
The bodies that geometry readers add to a scene, with the material they
give to geometry that brings none.
*/
public final class _ImportedBody
{
    private _ImportedBody()
    {
    }

    /** Light green, with white highlights. */
    /// OWN (return): new object; the caller holds it.
    public static SimpleMaterial defaultMaterial(boolean doubleSided)
    {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.2, 0.2, 0.2))
            .withDiffuse(new ColorRgb(0.5, 0.9, 0.5))
            .withSpecular(new ColorRgb(1, 1, 1))
            .withDoubleSided(doubleSided);
    }

    /** A body with the geometry at the origin, without rotation. */
    /// OWN: `geometry`, `material`: ownership passes to the new body.
    /// OWN (return): new object; the caller holds it.
    public static SimpleBody create(Geometry geometry, SimpleMaterial material)
    {
        return create(geometry, new Matrix4x4d(), material);
    }

    /**
    A body with the geometry placed by the transformation, which has a
    translation and a rotation.
    */
    /// OWN: `geometry`: ownership passes to `setGeometry`.
    /// OWN: `material`: ownership passes to `setMaterial`.
    /// OWN (return): new object; the caller holds it.
    public static SimpleBody create(Geometry geometry, Matrix4x4d placement,
        SimpleMaterial material)
    {
        /// OWN: returned to the caller.
        SimpleBody body = new SimpleBody();
        Matrix4x4d rotation = placement.withoutTranslation();

        body.setGeometry(geometry);
        body.setPosition(placement.extractTranslation());
        body.setRotation(rotation);
        body.setRotationInverse(rotation.inverse());
        body.setMaterial(material);
        return body;
    }
}
