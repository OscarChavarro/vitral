package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;

/**
The images of a map of the Doom engine for the OpenGL 4 renderers of
VITRAL: an RGB copy of each wall texture and then of each flat of its media
(DoomMapMedia), numbered in that order, and their upload as textures that
repeat, as the engine repeats them (VITRAL uploads them clamped to the edge).
The GPU copies are kept by VITRAL (see Jogl4DoomRenderer.dispose).
*/
public class Jogl4DoomImageRenderer
{
    private final DoomMapMedia media;
    // Null for a texture or a flat that the WAD has not
    private final ArrayList<RGBImageUncompressed> images;
    // Whether each image was made to repeat on the GPU
    private final ArrayList<Boolean> repeated;

    /**
    The images of a media
    */
    public Jogl4DoomImageRenderer(DoomMapMedia inMedia)
    {
        media = inMedia;
        images = new ArrayList<RGBImageUncompressed>();
        repeated = new ArrayList<Boolean>();
        for ( int i = 0; i < media.getTextureNames().size(); i++ ) {
            final DoomPicture picture = media.getTexture(media.getTextureNames().get(i));
            images.add(picture.isEmpty() ? null : picture.exportToRgbImage(media.getPalette()));
        }
        for ( int i = 0; i < media.getFlatNames().size(); i++ ) {
            final DoomPicture picture = media.getFlat(media.getFlatNames().get(i));
            images.add(picture.isEmpty() ? null : picture.exportToRgbImage(media.getPalette()));
        }
        for ( int i = 0; i < images.size(); i++ ) {
            repeated.add(false);
        }
    }

    public int getImageCount()
    {
        return images.size();
    }

    /**
    The image of a number, or null
    */
    public RGBImageUncompressed getImage(int image)
    {
        return image < 0 ? null : images.get(image);
    }

    /**
    The number of the image of a surface, or -1 when it has none or the WAD has not it
    */
    public int imageOf(DoomSurface surface)
    {
        final ArrayList<String> textures = media.getTextureNames();
        final ArrayList<String> names = surface.isFlat() ? media.getFlatNames() : textures;
        for ( int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(surface.getImage()) ) {
                final int image = surface.isFlat() ? textures.size() + i : i;
                return images.get(image) == null ? -1 : image;
            }
        }
        return -1;
    }

    /**
    Uploads the image, the first time, and makes it repeat; the image, or null when it cannot be drawn. PRE: an
    OpenGL 4 context is current.
    */
    public RGBImageUncompressed activate(GL4 gl, int image)
    {
        RGBImageUncompressed picture = image < 0 ? null : images.get(image);
        if ( picture == null || repeated.get(image) ) {
            return picture;
        }
        repeated.set(image, true);
        if ( Jogl4ImageRenderer.activate(gl, picture) < 0 ) {
            return picture;
        }
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_WRAP_S, GL4.GL_REPEAT);
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_WRAP_T, GL4.GL_REPEAT);
        Jogl4ImageRenderer.deactivate(gl, picture);
        return picture;
    }
}
