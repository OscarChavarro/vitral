package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomSectorFlatsPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl2DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomSectorFlatsRenderer`s (`Jogl4DoomSectorFlatsRenderer`,
`Jogl2DoomSectorFlatsRenderer`, `WebGLDoomSectorFlatsRenderer`, `OpenGL4DoomSectorFlatsRenderer`,
`OpenGL1DoomSectorFlatsRenderer`); Java port of `WebGLDoomSectorFlatsRenderer` (TypeScript).

Draws the flats of a `DoomSector` over a viewport, as a HUD: its ceiling over
its floor, in the upper left corner where `DoomSectorFlatsPainter` places
them, each one with its name, with the images of the map
(`Jogl2DoomImageRenderer`) at a tic of their animations, and the picture of
the sky of the map where the flat is the one of the sky. The texels are drawn
as squares, without interpolation. The viewport starts at the lower left
corner of the surface.
*/
public class Jogl2DoomSectorFlatsRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer backgroundRenderer;
    private final Jogl2Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;
    /// The sky drawn last, and its RGB copy
    private DoomPicture skyPicture;
    private RGBImageUncompressed skyImage;

    /**
    @param provider rasterizer of the names of the flats
    */
    public Jogl2DoomSectorFlatsRenderer(LabelImageProvider provider)
    {
        backgroundRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        frameRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
        skyPicture = null;
        skyImage = null;
    }

    /**
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param sector the sector whose flats are drawn
    @param sky the sky of the map of the sector
    @param media the media of the map of the sector, with the picture of its sky
    @param images the images of the map of the sector
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomSector sector, DoomSkyBackground sky, DoomMapMedia media,
                     Jogl2DoomImageRenderer images, int tic, int viewportWidth, int viewportHeight)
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
    private void updateSky(GL2 gl, DoomMapMedia media)
    {
        final DoomPicture picture = media.getSky();
        if ( picture == skyPicture ) {
            return;
        }
        releaseSky(gl);
        skyPicture = picture;
        skyImage = picture.isEmpty() ? null : picture.exportToRgbImage(media.getPalette());
    }

    private void releaseSky(GL2 gl)
    {
        if ( skyImage != null ) {
            Jogl2ImageRenderer.unload(gl, skyImage);
        }
        skyPicture = null;
        skyImage = null;
    }

    private void drawFlats(GL2 gl, DoomSector sector, DoomSkyBackground sky, Jogl2DoomImageRenderer images, int tic,
                           int viewportWidth, int viewportHeight)
    {
        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_COLOR_BUFFER_BIT | GL2.GL_CURRENT_BIT | GL2.GL_POLYGON_BIT |
            GL2.GL_TEXTURE_BIT);
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_DEPTH_TEST);
        gl.glDisable(GL.GL_CULL_FACE);
        gl.glDisable(GL.GL_BLEND);
        gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_MODULATE);
        gl.glColor4d(1.0, 1.0, 1.0, 1.0);
        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        // Pixels of the viewport, from its upper left corner
        gl.glOrtho(0, viewportWidth, viewportHeight, 0, -1, 1);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glLoadIdentity();

        for ( int flat = DoomSectorFlatsPainter.CEILING; flat <= DoomSectorFlatsPainter.FLOOR; flat++ ) {
            final RGBImageUncompressed image = DoomSectorFlatsPainter.isSky(sector, flat, sky) ? skyImage :
                images.activate(gl,
                    images.frameAt(images.indexOf(DoomSectorFlatsPainter.getFlatName(sector, flat), true), tic));
            if ( image == null || Jogl2ImageRenderer.activate(gl, image) <= 0 ) {
                continue;
            }
            final double[] r = DoomSectorFlatsPainter.calculateRectangle(flat, viewportWidth, viewportHeight);
            final double[] t =
                DoomSectorFlatsPainter.calculateTextureCoordinates(image.getXSize(), image.getYSize());
            // The renderers of the map share the texture, and keep their own filter
            final int[] filter = new int[1];
            gl.glGetTexParameteriv(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, filter, 0);
            gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_NEAREST);
            gl.glEnable(GL.GL_TEXTURE_2D);
            gl.glBegin(GL2.GL_QUADS);
            gl.glTexCoord2d(t[0], t[3]);
            gl.glVertex2d(r[0], r[3]);
            gl.glTexCoord2d(t[2], t[3]);
            gl.glVertex2d(r[2], r[3]);
            gl.glTexCoord2d(t[2], t[1]);
            gl.glVertex2d(r[2], r[1]);
            gl.glTexCoord2d(t[0], t[1]);
            gl.glVertex2d(r[0], r[1]);
            gl.glEnd();
            gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, filter[0]);
            Jogl2ImageRenderer.deactivate(gl, image);
        }

        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glPopAttrib();
    }

    /**
    Releases the images of the names and of the sky. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        releaseSky(gl);
        backgroundRenderer.disposeGlResources(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
