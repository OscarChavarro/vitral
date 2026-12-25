package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class CubemapBackground extends Background {
    @Serial private static final long serialVersionUID = 20060502L;

    /// BORROW: images of the caller, usually in `SimpleScene.addImage`; must outlive this
    /// background.
    private RGBAImageUncompressed [] imagesRef;
    /// BORROW: camera of the caller; must outlive this background.
    private Camera cameraRef;
    /// OWN: part of this object; released with it.
    private Box boundingCube = null;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `frontRef`, `rightRef`, `backRef`, `leftRef`, `downRef`, `upRef`: image of the
    /// caller, kept in `imagesRef`; must outlive this background.
    public CubemapBackground(Camera cameraRef,
                             RGBAImageUncompressed frontRef,
                             RGBAImageUncompressed rightRef,
                             RGBAImageUncompressed backRef,
                             RGBAImageUncompressed leftRef,
                             RGBAImageUncompressed downRef,
                             RGBAImageUncompressed upRef) {
        super();

        this.cameraRef = cameraRef;
        imagesRef = new RGBAImageUncompressed[6];
        imagesRef[0] = frontRef;
        imagesRef[1] = rightRef;
        imagesRef[2] = backRef;
        imagesRef[3] = leftRef;
        imagesRef[4] = downRef;
        imagesRef[5] = upRef;
        boundingCube = new Box(1, 1, 1);
    }

    /**
    @param d
    @return color as viewed in given direction
    */
    @Override
    public ColorRgb colorInDireccion(Vector3Dd d)
    {
        double u;
        double v;
        /// BORROW: element of `imagesRef`; valid in this method.
        RGBAImageUncompressed imgRef;

        d = d.normalized();
        Ray r = new Ray(new Vector3Dd(0, 0, 0), d);
        RayHit hit = new RayHit();
        if ( !boundingCube.doIntersectionFirstHit(r, hit) ) {
            return new ColorRgb();
        }
        int plane = classifyPlane(hit.getNormal());

        u = 1 - hit.getU();
        v = 1 - hit.getV();
        switch ( plane ) {
          case 1: // Top
            imgRef = imagesRef[5];
            u = 1 - hit.getV();
            v = hit.getU();
            break;
          case 2: // Down
            imgRef = imagesRef[4];
            u = hit.getV();
            v = 1 - hit.getU();
            break;
          case 3: // Front
            imgRef = imagesRef[0];
            break;
          case 4: // Back
            imgRef = imagesRef[2];
            break;
          case 5: // Right
            imgRef = imagesRef[1];
            break;
          default: // Left
            imgRef = imagesRef[3];
            break;
        }

        return imgRef.getColorRgbBiLinear(u, v);
    }

    private int classifyPlane(Vector3Dd normal)
    {
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());

        if ( az >= ax && az >= ay ) {
            return normal.z() >= 0 ? 1 : 2;
        }
        if ( ay >= ax ) {
            return normal.y() >= 0 ? 3 : 4;
        }
        return normal.x() >= 0 ? 5 : 6;
    }

    /// BORROW (return): attribute `imagesRef`.
    public RGBAImageUncompressed [] getImages()
    {
        return imagesRef;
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
