package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL2;

import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomPictureAnimation;
import vsdk.toolkit.render.jogl.Jogl2ImageRenderer;

/**
The images of a map of the Doom engine for the fixed pipeline renderers of
VITRAL, the JOGL 2 counterpart of `Jogl4DoomImageRenderer`: an
RGB copy of each wall texture and then of each flat of its media
(DoomMapMedia), numbered in that order, and their upload as textures that
repeat, as the engine repeats them (VITRAL uploads them clamped to the edge).
An image that is a frame of an animation gives way to the other frames with
the tics (frameAt).
The GPU copies are kept by VITRAL until release.
*/
public class Jogl2DoomImageRenderer
{
    private final DoomMapMedia media;
    // Null for a texture or a flat that the WAD has not
    private final ArrayList<RGBImageUncompressed> images;
    // Whether each image was made to repeat on the GPU
    private final ArrayList<Boolean> repeated;
    // The numbers of the images that take turns from each one, itself first; null when it is not animated
    private final ArrayList<ArrayList<Integer>> frames;
    private final ArrayList<Integer> ticsPerFrame;

    /**
    The images of a media
    */
    public Jogl2DoomImageRenderer(DoomMapMedia inMedia)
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
        frames = new ArrayList<ArrayList<Integer>>();
        ticsPerFrame = new ArrayList<Integer>();
        for ( int i = 0; i < images.size(); i++ ) {
            addFrames(i);
        }
    }

    private void addFrames(int image)
    {
        final ArrayList<String> textures = media.getTextureNames();
        final boolean flat = image >= textures.size();
        final String name = flat ? media.getFlatNames().get(image - textures.size()) : textures.get(image);
        final DoomPictureAnimation animation = media.findAnimation(name, flat);
        if ( animation == null ) {
            frames.add(null);
            ticsPerFrame.add(1);
            return;
        }
        final ArrayList<Integer> numbers = new ArrayList<Integer>();
        for ( int i = 0; i < animation.getNames().size(); i++ ) {
            final int frame = indexOf(animation.getNameAt(name, i * animation.getTicsPerFrame()), flat);
            numbers.add(frame < 0 ? image : frame);
        }
        frames.add(numbers);
        ticsPerFrame.add(animation.getTicsPerFrame());
    }

    /**
    The image that the places with an image show at a tic, from 0: the image itself when it is not animated. The frames
    of an animation have the same size, as those of the games
    */
    public int frameAt(int image, int tic)
    {
        final ArrayList<Integer> numbers = image < 0 ? null : frames.get(image);
        return numbers == null ? image : numbers.get(tic / ticsPerFrame.get(image) % numbers.size());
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
        return indexOf(surface.getImage(), surface.isFlat());
    }

    /**
    The number of the image of a flat or of a wall texture, or -1 when the WAD has not it
    */
    public int indexOf(String name, boolean flat)
    {
        final ArrayList<String> textures = media.getTextureNames();
        final ArrayList<String> names = flat ? media.getFlatNames() : textures;
        for ( int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(name) ) {
                final int image = flat ? textures.size() + i : i;
                return images.get(image) == null ? -1 : image;
            }
        }
        return -1;
    }

    /**
    Uploads the image, the first time, and makes it repeat; the image, or null when it cannot be drawn. PRE: an
    OpenGL 2 context is current.
    */
    public RGBImageUncompressed activate(GL2 gl, int image)
    {
        RGBImageUncompressed picture = image < 0 ? null : images.get(image);
        if ( picture == null || repeated.get(image) ) {
            return picture;
        }
        repeated.set(image, true);
        if ( Jogl2ImageRenderer.activate(gl, picture) < 0 ) {
            return picture;
        }
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_REPEAT);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, GL2.GL_REPEAT);
        Jogl2ImageRenderer.deactivate(gl, picture);
        return picture;
    }
    /**
    Makes VITRAL forget the GPU copies of the images. PRE: the OpenGL context that drew them is current.
    */
    public void release(GL2 gl)
    {
        for ( int i = 0; i < images.size(); i++ ) {
            if ( repeated.get(i) ) {
                Jogl2ImageRenderer.unload(gl, images.get(i));
                repeated.set(i, false);
            }
        }
    }
}
