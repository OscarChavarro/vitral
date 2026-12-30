package vsdk.toolkit.render.jogl.volume;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.SpherePolyhedralCache;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
Renders a `Sphere` as a tessellated mesh (see `Jogl4MeshRenderer`). The sphere
is converted into a polyhedral bounded solid by `SpherePolyhedralCache`, shared
with the renderers of the other technologies, and its triangles (with the
attributes of the parametric surface) are uploaded once: a unit sphere per
resolution, scaled by the radius of each sphere drawn, so many spheres can be
drawn per frame.
*/
public class Jogl4SphereRenderer extends Jogl4Renderer {
    /// Divisions around the axis of a sphere drawn with the default tessellation
    public static final int SLICES = 32;
    private static final int DEFAULT_PARALLELS = 16;

    private static final Map<String, Jogl4MeshRenderer.Mesh> MESHES = new HashMap<>();
    /// Sphere of the meshes (and of their bounding volume), scaled by the radius of each sphere drawn
    private static final Sphere UNIT_SPHERE = new Sphere(1.0);

    public static void draw(
        GL4 gl,
        Sphere sphere,
        Camera camera,
        Light light,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap)
    {
        draw(
            gl,
            sphere,
            camera,
            light,
            material,
            quality,
            textureMap,
            normalMap,
            SLICES,
            DEFAULT_PARALLELS);
    }

    public static void draw(
        GL4 gl,
        Sphere sphere,
        Camera camera,
        Light light,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        int meridians,
        int parallels)
    {
        draw(
            gl,
            sphere,
            camera,
            light,
            material,
            quality,
            textureMap,
            normalMap,
            Matrix4x4d.identityMatrix(),
            meridians,
            parallels);
    }

    public static void draw(
        GL4 gl,
        Sphere sphere,
        Camera camera,
        Light light,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d modelViewLocal,
        int meridians,
        int parallels)
    {
        if ( sphere == null || camera == null || material == null || quality == null ) {
            return;
        }

        List<Light> lights = null;

        if ( light != null ) {
            lights = new ArrayList<Light>();
            lights.add(light);
        }
        draw(
            gl,
            sphere,
            camera,
            lights,
            material,
            quality,
            textureMap,
            normalMap,
            modelViewLocal,
            meridians,
            parallels);
    }

    public static void draw(
        GL4 gl,
        Sphere sphere,
        Camera camera,
        List<Light> lights,
        SimpleMaterial material,
        RendererConfiguration quality,
        RGBImageUncompressed textureMap,
        RGBImageUncompressed normalMap,
        Matrix4x4d modelViewLocal,
        int meridians,
        int parallels)
    {
        if ( sphere == null || camera == null || material == null || quality == null ) {
            return;
        }

        Jogl4MeshRenderer.draw(
            gl,
            obtainMesh(meridians, parallels),
            UNIT_SPHERE,
            camera,
            lights,
            material,
            quality,
            textureMap,
            normalMap,
            modelViewLocal.multiply(new Matrix4x4d().scale(sphere.getRadius(),
                sphere.getRadius(), sphere.getRadius())));
    }

    public static void dispose(GL4 gl)
    {
        for ( Jogl4MeshRenderer.Mesh mesh : MESHES.values() ) {
            Jogl4MeshRenderer.release(gl, mesh);
        }
        MESHES.clear();
        Jogl4MeshRenderer.dispose(gl);
    }

    /**
    @return the mesh of a unit sphere for the rasterizer, built once from the
    tessellation shared by every sphere renderer (see
    `SpherePolyhedralCache`), with `meridians` and `parallels` as the
    polyhedral bounded solid
    */
    private static Jogl4MeshRenderer.Mesh obtainMesh(int requestedMeridians, int requestedParallels)
    {
        int meridians = Math.max(12, requestedMeridians);
        int parallels = Math.max(8, requestedParallels);
        String key = meridians + "/" + parallels;
        Jogl4MeshRenderer.Mesh mesh = MESHES.get(key);

        if ( mesh == null ) {
            SpherePolyhedralCache.Entry entry =
                SpherePolyhedralCache.obtain(UNIT_SPHERE, meridians, parallels);

            mesh = new Jogl4MeshRenderer.Mesh(entry.getPositions(),
                entry.getNormals(), entry.getUvs(), entry.getTangents(),
                entry.getBiNormals(), UNIT_SPHERE.getRadius());
            MESHES.put(key, mesh);
        }
        return mesh;
    }
}
