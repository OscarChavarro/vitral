package vsdk.toolkit.media.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

/**
The six faces of a cube map (as CubeMapBackground of VITRAL takes them:
front +y, right +x, back -y, left -x, down -z and up +z, each one seen from
the center of the cube) that show the sky texture of a map as the engine
draws it (R_DrawPlanes): around the horizon, 1024 columns of the texture
in a turn, counterclockwise from +x, repeating it as it is narrower; up and
down, the row 100 at the horizon and 160 rows for each unit of the tangent
of the angle down, as on a screen of 320 x 200 with a field of view of 90
degrees, and the first or the last row beyond the texture.
*/
public class DoomSkyFaces
{
    public static final int FRONT = 0;
    public static final int RIGHT = 1;
    public static final int BACK = 2;
    public static final int LEFT = 3;
    public static final int DOWN = 4;
    public static final int UP = 5;
    public static final int FACES = 6;
    public static final int COLUMNS_IN_A_TURN = 1024;
    public static final int HORIZON_ROW = 100;
    public static final int FOCAL_LENGTH = 160;

    /// OWN: each face released with this object.
    private final RGBAImageUncompressed[] faces;

    /**
    Faces of size x size texels; an empty sky gives black faces
    */
    public DoomSkyFaces(DoomPicture sky, RGBColorPalette palette, int size)
    {
        faces = new RGBAImageUncompressed[FACES];
        /// OWN: used only in this method; released at its end.
        RGBImageUncompressed image = sky.isEmpty() ? null : sky.exportToRgbImage(palette);
        final double pi = Math.acos(-1.0);
        for ( int face = 0; face < FACES; face++ ) {
            faces[face] = new RGBAImageUncompressed();
            faces[face].init(size, size);
            for ( int y = 0; y < size; y++ ) {
                for ( int x = 0; x < size; x++ ) {
                    if ( image == null ) {
                        faces[face].putPixel(x, y, (byte)0, (byte)0, (byte)0, (byte)255);
                        continue;
                    }
                    final Vector3Dd d = directionOf(face, (x + 0.5) / size, (y + 0.5) / size);
                    final double turn = Math.atan2(d.y(), d.x()) / (2.0 * pi);
                    int column = (int)Math.floor(turn * COLUMNS_IN_A_TURN);
                    column = ((column % sky.getWidth()) + sky.getWidth()) % sky.getWidth();
                    final double horizontal = Math.sqrt(d.x() * d.x() + d.y() * d.y());
                    final double row = horizontal > 0.0 ? HORIZON_ROW - FOCAL_LENGTH * d.z() / horizontal :
                        (d.z() > 0.0 ? 0.0 : sky.getHeight() - 1.0);
                    int r = (int)Math.floor(row);
                    r = r < 0 ? 0 : (r >= sky.getHeight() ? sky.getHeight() - 1 : r);
                    RGBPixel texel = new RGBPixel();
                    image.getPixelRgb(column, r, texel);
                    faces[face].putPixel(x, y, texel.getR(), texel.getG(), texel.getB(), (byte)255);
                }
            }
        }
    }

    /**
    The direction from the center of the cube to the texel (u, v) of a face, u
    to the right and v down in [0, 1], as CubeMapBackground.colorInDireccion
    reads the faces
    */
    private static Vector3Dd directionOf(int face, double u, double v)
    {
        switch ( face ) {
            case DoomSkyFaces.FRONT:
                return new Vector3Dd(u - 0.5, 0.5, 0.5 - v);
            case DoomSkyFaces.RIGHT:
                return new Vector3Dd(0.5, 0.5 - u, 0.5 - v);
            case DoomSkyFaces.BACK:
                return new Vector3Dd(0.5 - u, -0.5, 0.5 - v);
            case DoomSkyFaces.LEFT:
                return new Vector3Dd(-0.5, u - 0.5, 0.5 - v);
            case DoomSkyFaces.DOWN:
                return new Vector3Dd(u - 0.5, 0.5 - v, -0.5);
            default:
                return new Vector3Dd(u - 0.5, v - 0.5, 0.5);
        }
    }

    /**
    The face, owned by this object
    */
    /// BORROW (return): face owned by this object; valid while it lives.
    public RGBAImageUncompressed getFace(int face)
    {
        return faces[face];
    }
}
