package vsdk.toolkit.render.jogl;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.CubeMapBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

/**
Draws a CubeMapBackground of VITRAL with the OpenGL 4 renderers: its six
faces, textured without light, on a cube around the camera (inside its near
and far planes), and then clears the depth buffer, so that what is drawn
next covers it. Each face is shown as CubeMapBackground.colorInDireccion
reads it. It is the first link of a chain of renderers
(Jogl4ChainedRenderer): the next links draw the scene in front of it.

The mesh renderer of VITRAL takes RGB textures: the constructor makes RGB
copies of the RGBA faces, that do not follow later changes of them. Their GPU
copies are kept by VITRAL (see Jogl4DoomRenderer.dispose).
*/
public class Jogl4CubeMapBackgroundRenderer extends Jogl4ChainedRenderer
{
    private static final int FACES = 6;

    private final ArrayList<RGBImageUncompressed> faces;
    private final ArrayList<TriangleMesh> meshes;
    private final Jogl4ImageUploader.Mipmaps mipmaps;

    /**
    The renderer of a background, followed by a next link (or null)
    */
    public Jogl4CubeMapBackgroundRenderer(CubeMapBackground background, Jogl4ChainedRenderer inNext)
    {
        this(background, inNext, Jogl4ImageUploader.Mipmaps.HARDWARE);
    }

    /**
    The renderer of a background, followed by a next link (or null)
    @param mipmaps where the smaller levels of the faces come from
    */
    public Jogl4CubeMapBackgroundRenderer(CubeMapBackground background, Jogl4ChainedRenderer inNext,
        Jogl4ImageUploader.Mipmaps mipmaps)
    {
        super(inNext);
        this.mipmaps = mipmaps;
        faces = new ArrayList<RGBImageUncompressed>();
        meshes = new ArrayList<TriangleMesh>();
        for ( int face = 0; face < FACES; face++ ) {
            faces.add(rgbOf(background.getImages()[face]));
            meshes.add(quadOf(face));
        }
    }

    /**
    The point of the cube of side 2 where the texel (u, v) of a face is, u to
    the right and v down in [0, 1], in the order of the faces of
    CubeMapBackground: front +y, right +x, back -y, left -x, down -z and up +z
    */
    private static Vector3Dd pointOf(int face, double u, double v)
    {
        switch ( face ) {
          case 0:
            return new Vector3Dd(2.0 * u - 1.0, 1.0, 1.0 - 2.0 * v);
          case 1:
            return new Vector3Dd(1.0, 1.0 - 2.0 * u, 1.0 - 2.0 * v);
          case 2:
            return new Vector3Dd(1.0 - 2.0 * u, -1.0, 1.0 - 2.0 * v);
          case 3:
            return new Vector3Dd(-1.0, 2.0 * u - 1.0, 1.0 - 2.0 * v);
          case 4:
            return new Vector3Dd(2.0 * u - 1.0, 1.0 - 2.0 * v, -1.0);
          default:
            return new Vector3Dd(2.0 * u - 1.0, 2.0 * v - 1.0, 1.0);
        }
    }

    /**
    The face as a quad facing the center of the cube
    */
    private static TriangleMesh quadOf(int face)
    {
        final double[][] corners = { { 0.0, 1.0 }, { 1.0, 1.0 }, { 1.0, 0.0 }, { 0.0, 0.0 } };
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(4);
        mesh.initVertexUvsArray();
        double[] positions = mesh.getVertexPositions();
        double[] uvs = mesh.getVertexUvs();
        for ( int i = 0; i < 4; i++ ) {
            final Vector3Dd point = pointOf(face, corners[i][0], corners[i][1]);
            positions[3 * i] = point.x();
            positions[3 * i + 1] = point.y();
            positions[3 * i + 2] = point.z();
            uvs[2 * i] = corners[i][0];
            // The rows of the images of VITRAL go up from t = 0
            uvs[2 * i + 1] = 1.0 - corners[i][1];
        }
        mesh.initTriangleArrays(2);
        int[] triangles = mesh.getTriangleIndexes();
        final int[] indexes = { 0, 1, 2, 0, 2, 3 };
        for ( int i = 0; i < 6; i++ ) {
            triangles[i] = indexes[i];
        }
        mesh.calculateNormals();
        return mesh;
    }

    /**
    An RGB copy of the image, or null
    */
    private static RGBImageUncompressed rgbOf(RGBAImageUncompressed image)
    {
        if ( image == null ) {
            return null;
        }
        RGBImageUncompressed copy = new RGBImageUncompressed();
        copy.init(image.getXSize(), image.getYSize());
        for ( int y = 0; y < image.getYSize(); y++ ) {
            for ( int x = 0; x < image.getXSize(); x++ ) {
                RGBPixel pixel = new RGBPixel();
                image.getPixelRgb(x, y, pixel);
                copy.putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB());
            }
        }
        return copy;
    }

    /**
    Draws the faces when the textures of the configuration are on; nothing otherwise
    */
    @Override
    protected void drawElements(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        if ( camera == null || quality == null || !quality.isTextureSet() ) {
            return;
        }
        RendererConfiguration plain = new RendererConfiguration();
        plain.setSurfaces(true);
        plain.setWires(false);
        plain.setPoints(false);
        plain.setTexture(true);
        plain.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
        final SimpleMaterial white = new SimpleMaterial("background", new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(1.0, 1.0, 1.0), new ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
        // Inside the near plane and the far plane, from the center to a corner
        final double half = 2.0 * camera.getNearPlaneDistance();
        final Vector3Dd center = camera.getPosition();
        final Matrix4x4d place =
            new Matrix4x4d().translation(center).multiply(new Matrix4x4d().scale(half, half, half));
        for ( int face = 0; face < FACES; face++ ) {
            if ( faces.get(face) != null ) {
                // The first time, it makes the texture that the renderer of the mesh finds
                Jogl4RGBImageUncompressedRenderer.activate(gl, faces.get(face), 0, mipmaps);
                Jogl4GeometryRenderer.draw(gl, meshes.get(face), camera, (Light)null, white, plain,
                    faces.get(face), null, place);
            }
        }
        gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
    }

    /**
    The GPU copies of the faces and of their meshes are kept by VITRAL
    */
    @Override
    protected void releaseElements(GL4 gl)
    {
    }
}
