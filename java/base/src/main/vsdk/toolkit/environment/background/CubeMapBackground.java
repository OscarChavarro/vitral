package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Df;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.media.image.ImageOperations;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;

/**
Background defined by the six faces of a cube map, as somebody inside the cube
sees each one: front (+y), right (+x), back (-y), left (-x), down (-z) and up
(+z). The bottom of the up image and the top of the down image are next to the
front one. Images and camera are referenced, not owned.
*/
public class CubeMapBackground extends Background {
    @Serial private static final long serialVersionUID = 20060502L;

    public static final int SIDE_COUNT = 6;
    // Places in the array of images
    public static final int FRONT = 0;
    public static final int RIGHT = 1;
    public static final int BACK = 2;
    public static final int LEFT = 3;
    public static final int DOWN = 4;
    public static final int UP = 5;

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
    public CubeMapBackground(Camera cameraRef,
                             RGBAImageUncompressed frontRef,
                             RGBAImageUncompressed rightRef,
                             RGBAImageUncompressed backRef,
                             RGBAImageUncompressed leftRef,
                             RGBAImageUncompressed downRef,
                             RGBAImageUncompressed upRef) {
        super();

        this.cameraRef = cameraRef;
        imagesRef = new RGBAImageUncompressed[SIDE_COUNT];
        imagesRef[FRONT] = frontRef;
        imagesRef[RIGHT] = rightRef;
        imagesRef[BACK] = backRef;
        imagesRef[LEFT] = leftRef;
        imagesRef[DOWN] = downRef;
        imagesRef[UP] = upRef;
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
            imgRef = imagesRef[UP];
            u = 1 - hit.getV();
            v = hit.getU();
            break;
          case 2: // Down
            imgRef = imagesRef[DOWN];
            u = hit.getV();
            v = 1 - hit.getU();
            break;
          case 3: // Front
            imgRef = imagesRef[FRONT];
            break;
          case 4: // Back
            imgRef = imagesRef[BACK];
            break;
          case 5: // Right
            imgRef = imagesRef[RIGHT];
            break;
          default: // Left
            imgRef = imagesRef[LEFT];
            break;
        }

        if ( imgRef == null ) {
            return new ColorRgb();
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

    /**
    The pixel seen in a direction, with bilinear interpolation between the
    centers of the pixels of its image. It never goes out of that image, while
    `colorInDireccion` mixes each border with the opposite one.
    @param direction not null, of any length
    @return black and transparent if the image is missing
    */
    /// OWN (return): new object; the caller holds it.
    public RGBAPixel sampleInsideImage(Vector3Df direction)
    {
        final float x = direction.x();
        final float y = direction.y();
        final float z = direction.z();
        final float absoluteX = Math.abs(x);
        final float absoluteY = Math.abs(y);
        final float absoluteZ = Math.abs(z);
        int side;
        // Place in the image, right and up from its middle
        float right;
        float up;
        if ( absoluteY >= absoluteZ && absoluteY >= absoluteX ) {
            side = y < 0.0f ? BACK : FRONT;
            right = (y < 0.0f ? -x : x) / absoluteY;
            up = z / absoluteY;
        }
        else if ( absoluteX > absoluteZ ) {
            side = x > 0.0f ? RIGHT : LEFT;
            right = (x > 0.0f ? -y : y) / absoluteX;
            up = z / absoluteX;
        }
        else {
            side = z > 0.0f ? UP : DOWN;
            right = x / absoluteZ;
            up = (z > 0.0f ? -y : y) / absoluteZ;
        }

        /// BORROW: element of `imagesRef`; valid in this method.
        final RGBAImageUncompressed imageRef = imagesRef[side];
        if ( imageRef == null ) {
            return new RGBAPixel((byte)0, (byte)0, (byte)0, (byte)0);
        }
        final int lastColumn = imageRef.getXSize() - 1;
        final int lastRow = imageRef.getYSize() - 1;
        final float column = (right + 1.0f) * 0.5f * (float)lastColumn;
        final float row = (up + 1.0f) * 0.5f * (float)lastRow;
        final float columnPart = column - (float)Math.floor(column);
        final float rowPart = row - (float)Math.floor(row);
        final float[][][] values = new float[2][2][4];
        final RGBAPixel pixel = new RGBAPixel();
        for ( int j = 0; j < 2; j++ ) {
            for ( int i = 0; i < 2; i++ ) {
                int pixelX = (int)Math.floor(column) + i;
                int pixelY = (int)Math.floor(row) + j;
                pixelX = pixelX < 0 ? 0 : (pixelX > lastColumn ? lastColumn : pixelX);
                pixelY = pixelY < 0 ? 0 : (pixelY > lastRow ? lastRow : pixelY);
                // Here rows are counted from the bottom, and in the image from the top
                imageRef.getPixelRgba(pixelX, lastRow - pixelY, pixel);
                values[j][i][0] = (float)(pixel.getR() & 0xFF);
                values[j][i][1] = (float)(pixel.getG() & 0xFF);
                values[j][i][2] = (float)(pixel.getB() & 0xFF);
                values[j][i][3] = (float)(pixel.getA() & 0xFF);
            }
        }
        final byte[] mixed = new byte[4];
        for ( int channel = 0; channel < 4; channel++ ) {
            final float low = values[0][0][channel] * (1.0f - columnPart) + values[0][1][channel] * columnPart;
            final float high = values[1][0][channel] * (1.0f - columnPart) + values[1][1][channel] * columnPart;
            mixed[channel] = (byte)(int)(low * (1.0f - rowPart) + high * rowPart + 0.5f);
        }
        return new RGBAPixel(mixed[0], mixed[1], mixed[2], mixed[3]);
    }

    /**
    An image as a face of the cube maps of the graphics cards (OpenGL, Vulkan
    and Direct3D), which are seen from outside of the cube: the four images
    around are turned half around, and those of up and down stay as they are.
    The axes of those cube maps are the ones of OpenGL, with y up: the programs
    look for the direction (x, z, -y), and the faces +X, -X, +Y, -Y, +Z and -Z
    are `RIGHT`, `LEFT`, `UP`, `DOWN`, `BACK` and `FRONT`.
    @param side `FRONT`, `RIGHT`...
    */
    /// OWN (return): new object, or null if the image is missing; the caller holds it.
    public RGBAImageUncompressed createCubeMapFace(int side)
    {
        if ( imagesRef[side] == null ) {
            return null;
        }
        if ( side == UP || side == DOWN ) {
            try {
                return imagesRef[side].clone();
            }
            catch ( CloneNotSupportedException e ) {
                return null;
            }
        }
        return ImageOperations.flipVertically(ImageOperations.flipHorizontally(imagesRef[side]));
    }

    /**
    @return array of 6 images: front, right, back, left, down and up
    */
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
