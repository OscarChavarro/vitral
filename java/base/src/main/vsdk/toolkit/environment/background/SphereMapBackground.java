package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Df;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
Background defined by a sphere map: one image of a mirror ball, seen from far
away by somebody who looks to the front (+y), with +x at the right and +z up.
It has every direction: the middle of the ball shows the back (-y), and its
border the front, where the image has few pixels and so the background is
blurred. It is the image of the `GL_SPHERE_MAP` texture coordinates of
OpenGL. Image and camera are referenced, not owned.
*/
public class SphereMapBackground extends Background {
    @Serial private static final long serialVersionUID = 20261228L;

    /// Pixels at the border of the ball that are not used, as they are mixed with what is out of it
    private static final double BORDER_PIXELS = 1.5;

    /// BORROW: image of the caller, usually in `SimpleScene.addImage`; must outlive this
    /// background.
    private RGBAImageUncompressed imageRef;
    /// BORROW: camera of the caller; must outlive this background.
    private Camera cameraRef;
    /// OWN: part of this object; released with it.
    private Sphere boundingSphere;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner).
    public SphereMapBackground(Camera cameraRef, RGBAImageUncompressed imageRef)
    {
        super();

        this.imageRef = imageRef;
        this.cameraRef = cameraRef;
        boundingSphere = new Sphere(1);
    }

    /**
    The ray from the center of a sphere around the scene hits it at a point,
    whose texture coordinates are those of the pixel of the ball that reflects
    that point.
    @param d viewing direction
    @return color as viewed in given direction; black without an image or a
    direction
    */
    @Override
    public ColorRgb colorInDireccion(Vector3Dd d)
    {
        Ray ray = new Ray(new Vector3Dd(0, 0, 0), d.normalized());
        RayHit hit = new RayHit();
        if ( imageRef == null || !boundingSphere.doIntersectionFirstHit(ray, hit) ) {
            return new ColorRgb();
        }
        final int width = imageRef.getXSize();
        final int height = imageRef.getYSize();
        if ( width <= 0 || height <= 0 ) {
            return new ColorRgb();
        }

        // The normal of the ball that reflects the point to the eye, which is towards -y,
        // is halfway between both: (x, z)/sqrt(2*(1 - y)), at sqrt((1 + y)/2) from the middle
        final Vector3Dd point = hit.getPoint();
        final double side = Math.sqrt(point.x()*point.x() + point.z()*point.z());
        double radius = point.y() > 0 ? Math.sqrt(0.5*(1 + point.y())) : side / Math.sqrt(2*(1 - point.y()));
        // The interpolation does not reach the pixels out of the ball
        final double limit = 1 - 2*BORDER_PIXELS / (width < height ? width : height);
        radius = radius > limit ? (limit > 0 ? limit : 0) : radius;
        // At the front, which is all the border of the ball, any place of it
        final double right = side > 0 ? radius*point.x() / side : 0;
        final double up = side > 0 ? radius*point.z() / side : (point.y() > 0 ? radius : 0);

        // Sampling gives the pixels themselves at their corners, not at their centers
        return imageRef.getColorRgbBiLinear(0.5*(1 + right) - 0.5/width, 0.5*(1 - up) - 0.5/height);
    }

    /**
    The ball that reflects the surroundings of a cube map.
    @param size width and height of the image
    @return the ball, which touches the borders of the image, over black
    */
    /// BORROW: `surroundingsRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed createImage(CubeMapBackground surroundingsRef, int size)
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.initNoFill(size, size);
        final float half = (float)size / 2.0f;
        // As the programs of NVIDIA for the first cube maps do it: a quarter of a pixel, not half
        final float offset = 0.25f / half;
        // Rows from the bottom, where the direction goes down
        for ( int j = 0; j < size; j++ ) {
            final int row = size - 1 - j;
            for ( int i = 0; i < size; i++ ) {
                final float x = (float)i / half - 1.0f + offset;
                final float z = (float)j / half - 1.0f + offset;
                final float squaredY = 1.0f - x * x - z * z;
                if ( squaredY < 0.0f ) {
                    image.putPixel(i, row, (byte)0, (byte)0, (byte)0, (byte)255);
                    continue;
                }
                final float y = (float)Math.sqrt(squaredY);
                image.putPixel(i, row, surroundingsRef.sampleInsideImage(
                    new Vector3Df(x * 2.0f * y, -(y * 2.0f * y - 1.0f), z * 2.0f * y)));
            }
        }
        return image;
    }

    /// BORROW (return): attribute `imageRef`.
    public RGBAImageUncompressed getImage()
    {
        return imageRef;
    }

    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner).
    public void setImage(RGBAImageUncompressed imageRef)
    {
        this.imageRef = imageRef;
    }

    /// BORROW (return): attribute `cameraRef`.
    public Camera getCamera()
    {
        return cameraRef;
    }

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    public void setCamera(Camera cameraRef)
    {
        this.cameraRef = cameraRef;
    }
}
