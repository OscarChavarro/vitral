package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomSectorFlatsPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomSectorFlatsRenderer`s (`Jogl4DoomSectorFlatsRenderer`,
`Jogl2DoomSectorFlatsRenderer`, `WebGLDoomSectorFlatsRenderer`, `OpenGL4DoomSectorFlatsRenderer`,
`OpenGL1DoomSectorFlatsRenderer`); Java port of `WebGLDoomSectorFlatsRenderer` (TypeScript).

Draws the flats of a `DoomSector` over a viewport, as a HUD: its ceiling over
its floor, in the upper left corner where `DoomSectorFlatsPainter` places
them, each one with its name, with the images of the renderer of the map
(`Jogl4DoomImageRenderer`) at a tic of their animations, and the picture of
the sky of the map where the flat is the one of the sky. The texels are drawn
as squares, without interpolation. The viewport starts at the lower left
corner of the surface.
*/
public class Jogl4DoomSectorFlatsRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer backgroundRenderer;
    private final Jogl4Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;
    /// The sky drawn last, and its RGB copy
    private DoomPicture skyPicture;
    private RGBImageUncompressed skyImage;

    /**
    @param provider rasterizer of the names of the flats
    */
    public Jogl4DoomSectorFlatsRenderer(LabelImageProvider provider)
    {
        backgroundRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        frameRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
        skyPicture = null;
        skyImage = null;
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param sector the sector whose flats are drawn
    @param sky the sky of the map of the sector
    @param media the media of the map of the sector, with the picture of its sky
    @param images the images of the map of the sector
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomSector sector, DoomSkyBackground sky, DoomMapMedia media,
                     Jogl4DoomImageRenderer images, int tic, int viewportWidth, int viewportHeight)
    {
        updateSky(gl, media);
        list.clear();
        DoomSectorFlatsPainter.paintBackground(list, viewportWidth, viewportHeight);
        backgroundRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
        drawFlats(gl, sector, sky, images, tic, viewportWidth, viewportHeight);
        list.clear();
        DoomSectorFlatsPainter.paintFrame(list, sector, sky, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache());
        frameRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Keeps an RGB copy of the sky of a media, and releases the one of the media before
    */
    private void updateSky(GL4 gl, DoomMapMedia media)
    {
        final DoomPicture picture = media.getSky();
        if ( picture == skyPicture ) {
            return;
        }
        releaseSky(gl);
        skyPicture = picture;
        skyImage = picture.isEmpty() ? null : picture.exportToRgbImage(media.getPalette());
    }

    private void releaseSky(GL4 gl)
    {
        if ( skyImage != null ) {
            Jogl4ImageRenderer.unload(gl, skyImage);
        }
        skyPicture = null;
        skyImage = null;
    }

    private void drawFlats(GL4 gl, DoomSector sector, DoomSkyBackground sky, Jogl4DoomImageRenderer images, int tic,
                           int viewportWidth, int viewportHeight)
    {
        final boolean depthTestWasEnabled = gl.glIsEnabled(GL4.GL_DEPTH_TEST);
        final boolean cullFaceWasEnabled = gl.glIsEnabled(GL4.GL_CULL_FACE);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);
        // Pixels of the viewport (from its upper left corner) to clip space
        final Matrix4x4d toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / viewportWidth)
            .withVal(0, 3, -1.0)
            .withVal(1, 1, -2.0 / viewportHeight)
            .withVal(1, 3, 1.0);
        for ( int flat = DoomSectorFlatsPainter.CEILING; flat <= DoomSectorFlatsPainter.FLOOR; flat++ ) {
            final RGBImageUncompressed image = DoomSectorFlatsPainter.isSky(sector, flat, sky) ? skyImage :
                images.activate(gl,
                    images.frameAt(images.indexOf(DoomSectorFlatsPainter.getFlatName(sector, flat), true), tic));
            final int texture = image == null ? -1 : Jogl4ImageRenderer.activate(gl, image);
            if ( texture <= 0 ) {
                continue;
            }
            final double[] r = DoomSectorFlatsPainter.calculateRectangle(flat, viewportWidth, viewportHeight);
            final double[] t =
                DoomSectorFlatsPainter.calculateTextureCoordinates(image.getXSize(), image.getYSize());
            final float x0 = (float)r[0];
            final float y0 = (float)r[1];
            final float x1 = (float)r[2];
            final float y1 = (float)r[3];
            final float u0 = (float)t[0];
            final float v0 = (float)t[1];
            final float u1 = (float)t[2];
            final float v1 = (float)t[3];
            final float[] positions = {
                x0, y1, 0,  x1, y1, 0,  x1, y0, 0,
                x0, y1, 0,  x1, y0, 0,  x0, y0, 0
            };
            final float[] uvCoordinates = {
                u0, v1,  u1, v1,  u1, v0,
                u0, v1,  u1, v0,  u0, v0
            };
            // The renderers of the map share the texture, and keep their own filter
            final int[] filter = new int[1];
            gl.glGetTexParameteriv(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, filter, 0);
            gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, GL4.GL_NEAREST);
            Jogl4ImageRenderer.drawTexturedQuad(gl, texture, toClip, positions, uvCoordinates, 1.0f, 1.0f, 1.0f);
            Jogl4ImageRenderer.activate(gl, image);
            gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, filter[0]);
            Jogl4ImageRenderer.deactivate(gl, image);
        }
        if ( cullFaceWasEnabled ) {
            gl.glEnable(GL4.GL_CULL_FACE);
        }
        if ( depthTestWasEnabled ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
        }
    }

    /**
    Releases the images of the names and of the sky. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL4 gl)
    {
        releaseSky(gl);
        backgroundRenderer.disposeGlResources(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
