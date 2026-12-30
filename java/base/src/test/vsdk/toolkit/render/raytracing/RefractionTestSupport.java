package vsdk.toolkit.render.raytracing;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;

/**
Bodies and materials shared by the refraction tests.
*/
public final class RefractionTestSupport
{
    private RefractionTestSupport()
    {
    }

    public static SimpleBody createSphere(Vector3Dd position, SimpleMaterial material)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Sphere(1.0));
        body.setPosition(position);
        body.setRotation(new Matrix4x4d());
        body.setRotationInverse(new Matrix4x4d());
        body.setMaterial(new SimpleMaterial(material));
        return body;
    }

    public static SimpleMaterial glass(double kt)
    {
        SimpleMaterial m = new SimpleMaterial();
        return m.withRefractionCoefficient(kt).withIndexOfRefraction(1.5);
    }
}
