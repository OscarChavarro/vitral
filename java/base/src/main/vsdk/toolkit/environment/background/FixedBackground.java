package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class FixedBackground extends Background {
    @Serial private static final long serialVersionUID = 20060502L;

    /// BORROW: image of the caller; must outlive this background.
    private RGBAImageUncompressed imageRef;
    /// BORROW: camera of the caller; must outlive this background.
    private Camera cameraRef;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner).
    public FixedBackground(Camera cameraRef, RGBAImageUncompressed imageRef) {
        super();

        this.cameraRef = cameraRef;
        this.imageRef = imageRef;
    }

    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner).
    public void setImage(RGBAImageUncompressed imageRef)
    {
        this.imageRef = imageRef;
    }

    /// BORROW (return): attribute `imageRef`.
    public RGBAImageUncompressed getImage()
    {
        return imageRef;
    }

    /**
    The image covers the viewport of the camera: the projector ray of the pixel
    (x, y) gives the texel at the same relative position of the image.

    PRE: updateVectors() must be called on the camera after changing it.
    @param d
    @return color as viewed in given direction from the camera, black if that
    direction does not cross the viewport. All the projectors of an orthogonal
    camera have the same direction, which gives the center of the image.
    */
    @Override
    public ColorRgb colorInDireccion(Vector3Dd d)
    {
        Vector3Dd right = cameraRef.getRightWithScale();
        Vector3Dd up = cameraRef.getUpWithScale();
        double depth = d.dotProduct(cameraRef.getFront());

        if ( depth < VSDK.EPSILON*d.length() ) {
            return new ColorRgb();
        }

        // Inverse of CameraRaySampler.generateRay, (u, v) in the range [-0.5, 0.5]
        double u = d.dotProduct(right) / (2*depth*right.dotProduct(right));
        double v = d.dotProduct(up) / (2*depth*up.dotProduct(up));

        if ( Math.abs(u) > 0.5 + VSDK.EPSILON || Math.abs(v) > 0.5 + VSDK.EPSILON ) {
            return new ColorRgb();
        }
        return imageRef.getColorRgbBiLinear(
            toTexel(u + 0.5, imageRef.getXSize()),
            toTexel(0.5 - v - 1.0/cameraRef.getViewportYSize(), imageRef.getYSize()));
    }

    /**
    Image sampling is periodic, so the position is kept between the first and
    the last texel: one border does not bleed in to the opposite one.
    */
    private static double toTexel(double position, int size)
    {
        return Math.max(0.0, Math.min(((double)(size - 1))/size, position));
    }

    /// BORROW (return): attribute `cameraRef`.
    public Camera getCamera()
    {
        return cameraRef;
    }
}
