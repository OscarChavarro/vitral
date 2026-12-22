package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class FixedBackground extends Background {
    @Serial private static final long serialVersionUID = 20060502L;

    private RGBAImageUncompressed image;
    private Camera camera;

    public FixedBackground(Camera camera, RGBAImageUncompressed image) {
        super();

        this.camera = camera;
        this.image = image;
    }

    public void setImage(RGBAImageUncompressed image)
    {
        this.image = image;
    }

    public RGBAImageUncompressed getImage()
    {
        return image;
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
        Vector3Dd right = camera.getRightWithScale();
        Vector3Dd up = camera.getUpWithScale();
        double depth = d.dotProduct(camera.getFront());

        if ( depth < VSDK.EPSILON*d.length() ) {
            return new ColorRgb();
        }

        // Inverse of CameraRaySampler.generateRay, (u, v) in the range [-0.5, 0.5]
        double u = d.dotProduct(right) / (2*depth*right.dotProduct(right));
        double v = d.dotProduct(up) / (2*depth*up.dotProduct(up));

        if ( Math.abs(u) > 0.5 + VSDK.EPSILON || Math.abs(v) > 0.5 + VSDK.EPSILON ) {
            return new ColorRgb();
        }
        return image.getColorRgbBiLinear(
            toTexel(u + 0.5, image.getXSize()),
            toTexel(0.5 - v - 1.0/camera.getViewportYSize(), image.getYSize()));
    }

    /**
    Image sampling is periodic, so the position is kept between the first and
    the last texel: one border does not bleed in to the opposite one.
    */
    private static double toTexel(double position, int size)
    {
        return Math.max(0.0, Math.min(((double)(size - 1))/size, position));
    }

    public Camera getCamera()
    {
        return camera;
    }
}
